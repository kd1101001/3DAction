#include "EnemyManager.h"

#include "../Ashigaru/Ashigaru.h"
#include "../Shogun/Shogun.h"
#include "../Gatekeeper/Gatekeeper.h"

#include "../Formation/FormationGenerator.h"

#include "../../Player/Player.h"

#include "../../../../Scene/SceneManager.h"

#include "../../../Weapon/Sword/Sword.h"

#include "../../../../Editor/MapEditor/MapEditor.h"

#include "../../../../GameSystem/FrustumCuller/FrustumCuller.h"

#include "../../../../main.h"

namespace
{
	// 敵の刀の大きさ(雑魚 / ボス)
	constexpr float kSwordScale = 1.5f;
	constexpr float kBossSwordScale = 2.0f;
	// 刀を手に持たせるときの回転(度)とずらし
	constexpr float kSwordRotX = 270.0f;
	constexpr float kSwordRotY = 270.0f;
	const Math::Vector3 kSwordOffset = Math::Vector3(-0.05f, 0.05f, -0.05f);
	// ボスの刀の先端(攻撃の軌跡用)
	const Math::Vector3 kBossSwordTipPos = Math::Vector3(0.0f, 0.0f, 0.7f);
	// 刀を持たせる手の骨と、刀のモデル
	constexpr const char* kSwordAssetName = "Wakizashi";
	constexpr const char* kSwordBoneName = "ik_hand_gun";

	// リムライト(縁の光)。色は 雑魚=赤 ボス=黒
	const Math::Vector3 kEnemyRimColor = Math::Vector3(1.0f, 0.0f, 0.0f);
	const Math::Vector3 kBossRimColor = Math::Vector3(0.0f, 0.0f, 0.0f);
	constexpr float kRimPower = 2.0f;
	constexpr float kRimIntensity = 0.4f;

	// デバッグ用: 押している間、全員にダメージを与える
	constexpr int kDebugDamageKey = 'Y';
	constexpr int kDebugDamage = 30;

	// カメラとプレイヤーの間の敵を透けさせる計算で、体の中心として見る高さ
	constexpr float kFadeTargetHeight = 1.0f;
	// これより短いカメラ→プレイヤーの距離は、計算しない
	constexpr float kMinFadeLength = 0.001f;

	// 高精細モデル(ボスと、近くの門番が使う)
	constexpr const char* kFullMeshAssetName = "Enemy";
	// 最も高精細(近い)メッシュLODの段階
	constexpr int kNearestMeshLod = 0;

	// 敵(ボス・雑魚共通)の刀のオフセット
	Math::Matrix CreateEnemySwordOffset(float scale = kSwordScale)
	{
		return Math::Matrix::CreateScale(scale) *
			Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(kSwordRotX)) *
			Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(kSwordRotY)) *
			Math::Matrix::CreateTranslation(kSwordOffset);
	}

	// 刀を描く敵のメッシュLODの上限（０～２。LOD4の板ポリには刀を描かない）
	constexpr int kSwordMaxLod = 2;

	// 板ポリ(ビルボード)のモデル(敵の画像を貼った、立てた平面)
	constexpr const char* kBillboardAssetName = "EnemyBillboard";
	// このメッシュLOD以上の敵は、板ポリで描く(3 = LOD4)
	constexpr int kBillboardMinLod = 3;

	// カリング用の球の余裕(影が画面外から伸びてくる分も含めて大きめに取る)
	constexpr float kCullMargin = 2.0f;
	// 刀は小さいので、さらに大きめに取る
	constexpr float kSwordCullMargin = 2.5f;

	static_assert(EnemyManager::eDrawTypeCount <= KdStandardShader::kMaxInstancedBatch,
		"DrawTypeの数がバッチ上限を超えています");
}

void EnemyManager::Init()
{
	m_isAllKnockDown = false;
	m_spBoss = nullptr;	// 前回のボス(HP0)を見て、すぐ発動するのを防ぐ

	nlohmann::json _formationDataJson;

	ASSET_MGR.LoadJson("EnemyData", m_json);
	ASSET_MGR.LoadJson("FormationData", _formationDataJson);

	// 攻撃権の数と、ジャンプ攻撃の間隔
	m_attackTokenMax = m_json["Attack"]["AttackTokenMax"].get<int>();
	m_gatekeeperAttackTokenMax = m_json["Attack"]["GatekeeperAttackTokenMax"].get<int>();
	m_jumpTokenMax = m_json["Attack"]["JumpTokenMax"].get<size_t>();
	m_jumpCooldownFrame = m_json["Attack"]["JumpCooldownFrame"].get<float>();

	m_batches.clear();
	m_placements.clear();
	m_wpGatekeepers.clear();
	m_isFinalWaveDormant = false;
	m_dormantEnemies.clear();
	if (_formationDataJson.contains("Placements"))
	{
		m_placements = _formationDataJson["Placements"].get<std::vector<FormationPlacement>>();
	}

	// LODごとのモデルデータを読み込む(添字0が近距離)
	m_lodModelDatas.clear();
	for (const char* _name : { "EnemyLOD1", "EnemyLOD2", "EnemyLOD3" })
	{
		m_lodModelDatas.push_back(KdAssets::Instance().m_modeldatas.GetData(ASSET_MGR.GetFilePath(_name)));
	}

	m_waveCnt = wave1;

	if (m_placements.empty())
	{
		assert(0 && "m_placements is empty");
	}

	m_spFullMeshData = KdAssets::Instance().m_modeldatas.GetData(ASSET_MGR.GetFilePath(kFullMeshAssetName));

	SpawnWave(m_waveCnt);

	m_knockOutNum = 0;

	m_spEnemySwordData = KdAssets::Instance().m_modeldatas.GetData(ASSET_MGR.GetFilePath(kSwordAssetName));

	// 板ポリのモデル(読み込めなければ、LOD3も通常のモデルで描く)
	m_spBillboardData = KdAssets::Instance().m_modeldatas.GetData(ASSET_MGR.GetFilePath(kBillboardAssetName));
	m_billboards.clear();

	m_pAttackerVec.clear();
	m_pGatekeeperAttackerVec.clear();
	m_pJumpAttackerVec.clear();
	m_jumpCooldown = 0.0f;
}

void EnemyManager::PreUpdate()
{
	auto it = m_enemyList.begin();

	while (it != m_enemyList.end())
	{
		if ((*it)->IsExpired() && (*it) != m_spBoss)	// IsExpired() ・・・ 無効ならtrue
		{
			// 無効なオブジェクトをリストから削除
			it = m_enemyList.erase(it);
		}
		else
		{
			++it;	// 次の要素へイテレータを進める
		}
	}

	// ボスの死亡演出が終わったらクリア(従来の「ボスが消えたらクリア」と同じタイミング)
	if (m_waveCnt != waveClear && m_spBoss && m_spBoss->IsDeadFinished())
	{
		m_waveCnt = waveClear;
	}

	// ボスのHPが0になったら、全員をノックダウンさせる(一度だけ)
	if (!m_isAllKnockDown && m_spBoss && m_spBoss->GetHP() <= 0)
	{
		m_isAllKnockDown = true;

		for (auto& _enemy : m_enemyList)
		{
			// すでに死亡演出中の雑魚は対象外(ボスはHP0でも対象)
			if (_enemy != m_spBoss && !_enemy->IsAlive()) continue;

			_enemy->StartForcedKnockDown();
		}
	}

	// 攻撃者が生存してなければベクターから削除(足軽用・門番用の両方)
	for (auto* pAttackers : { &m_pAttackerVec, &m_pGatekeeperAttackerVec, &m_pJumpAttackerVec })
	{
		std::erase_if(*pAttackers, [](const EnemyBase* enemy) { return !enemy || !enemy->IsAlive(); });
	}

	// ジャンプ攻撃を次に出せるまでの時間を進める
	m_jumpCooldown = std::max(m_jumpCooldown - Application::Instance().GetDeltaFrame(), 0.0f);

	Math::Vector3 _playerPos = Math::Vector3::Zero;
	if (auto _spPlayer = m_wpPlayer.lock())
	{
		_playerPos = _spPlayer->GetPos();

		// フレームカウンタ(Mid/Farランクの間引き周期の判定に使う。ここで1回だけ進める)
		++m_frameCount;
	}

	for (auto& enemy : m_enemyList)
	{
		const float _distSq = (enemy->GetPos() - _playerPos).LengthSquared();
		enemy->UpdateLod(_distSq, m_frameCount);
	}

	if (m_enemyList.empty())
	{
		if (m_waveCnt == wave1)
		{
			m_waveCnt = wave2;
			SpawnWave(m_waveCnt);
		}
		else if (m_waveCnt == wave2)
		{
			SpawnFinalWave();
		}
	}
}

void EnemyManager::Update()
{
	for (auto& _enemy : m_enemyList)
	{
		if (!_enemy->IsAlive() && _enemy->IsKnockOutCntFlg())
		{
			_enemy->SetKnockOutCntFlg(false);
			++m_knockOutNum;
		}
	}
}

void EnemyManager::PreDraw()
{
	// 情報をクリア
	m_swordWorlds.clear();
	m_swordDitherRates.clear();
	m_billboards.clear();
	for (auto& _batch : m_batches)
	{
		_batch.second.Clear();
	}

	// マップエディター中は、本物の敵を描かない(配置のプレビューと重なるため)
	if (!MapEditor::Instance().IsExpired()) return;

	// 敵、刀のデータを集める
	BuildInstanceBatches();	// 先に(近い順の候補を作る)
	BuildSwordWorlds();		// その候補から刀を集める

	for (auto& _pair : m_batches)
	{
		InstanceBatch& _batch = _pair.second;
		if (_batch.m_models.empty()) continue;   // 描画側と同じ条件

		KdShaderManager::Instance().m_StandardShader.PrepareInstancedBones(
			_batch.m_spMeshData, _batch.m_models, _batch.m_batchIndex);
	}
}

void EnemyManager::DrawLitInstanced()
{
	// KdShaderManager の m_StandardShader 変数を取得
	auto& _shader = KdShaderManager::Instance().m_StandardShader;

	for (auto& _pair : m_batches)
	{
		InstanceBatch& _batch = _pair.second;

		if (_batch.m_models.empty()) continue;

		const Math::Vector3& _rimColor = _batch.m_isBoss ? kBossRimColor : kEnemyRimColor;

		// リムライトの有効化
		_shader.SetRimLightEnable(true);
		// リムライトの設定
		_shader.SetRimLight(_rimColor, kRimPower, kRimIntensity);

		_shader.DrawSkinModelInstanced(
			_batch.m_spMeshData, _batch.m_models, _batch.m_worlds,
			_batch.m_batchIndex, kWhiteColor, Math::Vector3::Zero, &_batch.m_ditherRates);
	}

	// リムライトを無効化
	_shader.SetRimLightEnable(false);
}

void EnemyManager::GenerateDepthMapFromLightInstanced()
{
	for (auto& _pair : m_batches)
	{
		InstanceBatch& _batch = _pair.second;
		if (_batch.m_models.empty() || _batch.m_shadowCount <= 0) continue;

		KdShaderManager::Instance().m_StandardShader.DrawSkinModelInstanced(
			_batch.m_spMeshData, _batch.m_models, _batch.m_worlds,
			_batch.m_batchIndex, kWhiteColor, Math::Vector3::Zero, &_batch.m_ditherRates,
			(UINT)_batch.m_shadowCount);
	}
}

void EnemyManager::DrawLitMDInstanced()
{
	// 遠い敵(板ポリ)
	DrawBillboards();

	//===================================================
	// 
	// 刀の描画
	// 
	//===================================================
	if (m_swordWorlds.empty()) return;

	KdShaderManager::Instance().m_StandardShader.DrawStaticModelInstanced(m_spEnemySwordData, m_swordWorlds, kWhiteColor, Math::Vector3::Zero, &m_swordDitherRates, kSwordDrawMax);
}

void EnemyManager::GenerateDepthMapFromLightMDInstanced()
{
	//===================================================
	// 
	// 刀の描画
	// 
	//===================================================
	if (m_swordWorlds.empty()) return;

	KdShaderManager::Instance().m_StandardShader.DrawStaticModelInstanced(m_spEnemySwordData, m_swordWorlds, kWhiteColor, Math::Vector3::Zero, &m_swordDitherRates, kSwordShadowMax);
}

void EnemyManager::DrawBillboards()
{
	if (!m_spBillboardData || m_billboards.empty()) return;

	const Math::Vector3 _camPos = KdShaderManager::Instance().GetCameraCB().CamPos;

	m_billboardWorlds.clear();
	m_billboardDitherRates.clear();

	for (const auto& billboard : m_billboards)
	{
		// 立ったまま(Y軸だけ回して)、カメラの方を向ける
		const Math::Vector3 _toCamera = _camPos - billboard.m_pos;
		// 板の表は、読み込み(Z軸ミラー)のあと -Z 側を向くので、半回転させてカメラへ向ける
		const float _yaw = atan2f(_toCamera.x, _toCamera.z) + DirectX::XM_PI;

		// 敵本体の向きも、板ポリと同じ角度にする(LOD3に戻ったとき、向きが急に変わって見えないように)
		if (billboard.m_pEnemy)
		{
			billboard.m_pEnemy->SetRotY(DirectX::XMConvertToDegrees(_yaw));
		}

		m_billboardWorlds.push_back(
			Math::Matrix::CreateScale(billboard.m_scale) *
			Math::Matrix::CreateRotationY(_yaw) *
			Math::Matrix::CreateTranslation(billboard.m_pos));

		m_billboardDitherRates.push_back(billboard.m_ditherRate);
	}

	KdShaderManager::Instance().m_StandardShader.DrawStaticModelInstanced(
		m_spBillboardData, m_billboardWorlds, kWhiteColor, Math::Vector3::Zero, &m_billboardDitherRates);
}

bool EnemyManager::IsBossFindPlayer() const
{
	if (m_spBoss)
	{
		// プレイヤーを見つけたか？
		return m_spBoss->IsFindPlayer();
	}
	else
	{
		return false;
	}
}

const Math::Vector3& EnemyManager::GetBossPos() const
{
	return m_spBoss ? m_spBoss->GetLogicPos() : Math::Vector3::Zero;
}

float EnemyManager::GetBossDegAngY() const
{
	return m_spBoss ? m_spBoss->GetDegAngY() : 0;
}

int EnemyManager::GetBossHP() const
{
	if (!m_spBoss) return m_json["Boss"]["HP"];

	return m_spBoss->GetHP();
}

bool EnemyManager::IsGatekeeperDefeated() const
{
	// まだ出ていないなら、倒したことにはしない
	if (m_wpGatekeepers.empty()) return false;

	for (const auto& _wpGatekeeper : m_wpGatekeepers)
	{
		// 完全に消えるまで(死亡演出が終わって Expired になるまで)は未達成
		const auto _spGatekeeper = _wpGatekeeper.lock();
		if (_spGatekeeper && !_spGatekeeper->IsExpired()) return false;
	}

	return true;
}

bool EnemyManager::IsGatekeeper(EnemyBase* enemy) const
{
	return dynamic_cast<Gatekeeper*>(enemy) != nullptr;
}

bool EnemyManager::HasAttackToken(EnemyBase* enemy)
{
	// ヌルポインタ、ボスはfalseを返す
	if (!enemy || enemy == m_spBoss.get()) return false;

	// 攻撃権を所持しているか確認する(足軽用・門番用で枠が違う)
	const auto& _attackerVec = IsGatekeeper(enemy) ? m_pGatekeeperAttackerVec : m_pAttackerVec;
	for (auto _enemy : _attackerVec)
	{
		if (_enemy == enemy)
		{
			return true;
		}
	}

	return false;
}

bool EnemyManager::TryAcquireAttackToken(EnemyBase* enemy)
{
	// ヌルポインタ、ボスはfalseを返す
	if (!enemy || enemy == m_spBoss.get()) return false;

	// すでに権利を持っていれば追加処理をしない
	if (HasAttackToken(enemy)) return true;

	// 攻撃者が上限値より小さいなら追加(足軽用・門番用で枠が違う)
	const bool _isGatekeeper = IsGatekeeper(enemy);
	auto& _attackerVec = _isGatekeeper ? m_pGatekeeperAttackerVec : m_pAttackerVec;
	const size_t _tokenMax = static_cast<size_t>(_isGatekeeper ? m_gatekeeperAttackTokenMax : m_attackTokenMax);

	if (_attackerVec.size() < _tokenMax)
	{
		_attackerVec.push_back(enemy);
		return true;
	}
	else
	{
		return false;
	}
}

void EnemyManager::SetEventHold(bool isHold)
{
	m_isEventHold = isHold;

	for (auto& spEnemy : m_enemyList)
	{
		// 最後のエリアの敵は、登場演出が始まるまで、ムービー中でなくても動かさない
		const bool _isDormant = m_isFinalWaveDormant && m_dormantEnemies.contains(spEnemy.get());
		spEnemy->SetEventHold(isHold || _isDormant);
	}
}

void EnemyManager::SpawnFinalWave()
{
	// すでに出している(または、クリア後)なら何もしない
	if (m_waveCnt >= wave3) return;

	m_waveCnt = wave3;

	const size_t _firstIndex = m_enemyList.size();
	SpawnWave(m_waveCnt);

	// 出した敵とボスを、登場演出が始まるまで動かさない
	m_isFinalWaveDormant = true;
	for (size_t n = _firstIndex; n < m_enemyList.size(); ++n)
	{
		m_enemyList[n]->SetEventHold(true);
		m_dormantEnemies.insert(m_enemyList[n].get());
	}
}

void EnemyManager::WakeFinalWave()
{
	// 実際に動くのは、次の SetEventHold() から(演出中は、ムービーの待機が続く)
	m_isFinalWaveDormant = false;
	m_dormantEnemies.clear();
}

void EnemyManager::RemoveEnemiesOutside(const Math::Vector3& center, const Math::Vector3& extents)
{
	for (auto& spEnemy : m_enemyList)
	{
		if (spEnemy == m_spBoss) continue;

		const Math::Vector3 _pos = spEnemy->GetPos();
		const bool _isInside =
			std::abs(_pos.x - center.x) <= extents.x &&
			std::abs(_pos.z - center.z) <= extents.z;
		if (_isInside) continue;

		// 攻撃権を返し、倒した数に数えないようにしてから消す
		AttackTokenRelease(spEnemy.get());
		spEnemy->SetKnockOutCntFlg(false);
		spEnemy->SetExpired(true);
	}
}

void EnemyManager::AttackTokenRelease(EnemyBase* enemy)
{
	if (!enemy) return;

	// 指定した攻撃者を削除
	std::erase(m_pAttackerVec, enemy);
	std::erase(m_pGatekeeperAttackerVec, enemy);

	// ジャンプ攻撃の権利を返したら、次に出せるまで少し待つ
	if (std::erase(m_pJumpAttackerVec, enemy) > 0)
	{
		m_jumpCooldown = m_jumpCooldownFrame;
	}
}

bool EnemyManager::TryAcquireJumpToken(EnemyBase* enemy)
{
	// ヌルポインタ、ボスは取れない。通常の攻撃権を持っていない敵も取れない
	if (!enemy || enemy == m_spBoss.get()) return false;
	if (!HasAttackToken(enemy)) return false;

	// すでに持っていれば、そのまま
	if (std::find(m_pJumpAttackerVec.begin(), m_pJumpAttackerVec.end(), enemy) != m_pJumpAttackerVec.end()) return true;

	// 前の人が終わってから、しばらくは出せない
	if (m_jumpCooldown > 0.0f) return false;

	if (m_pJumpAttackerVec.size() >= m_jumpTokenMax) return false;

	m_pJumpAttackerVec.push_back(enemy);
	return true;
}

void EnemyManager::SpawnEnemy(const FormationPlacement& placement)
{
	// 配置のベクターを取得
	const auto _posVec = FormationGenerator::CreatePositions(placement);

	// 敵の向き
	const float _angY = FormationGenerator::GetEnemyAngY(placement);

	for (const auto& offset : _posVec)
	{
		switch (placement.enemyType)
		{
		case EnemyType::Ashigaru:	SpawnAshigaru(offset, _angY);	break;
		case EnemyType::Gatekeeper:	SpawnGatekeeper(offset, _angY);	break;
		case EnemyType::Shogun:		SpawnShogun(offset, _angY);		break;
		}
	}
}

void EnemyManager::SpawnWave(int wave)
{
	for (const auto& placement : m_placements)
	{
		// 指定されたウェーブの配置データだけを使って敵を生成
		if (placement.wave == wave) { SpawnEnemy(placement); }
	}
}

void EnemyManager::RegisterEnemy(const std::shared_ptr<EnemyBase>& spEnemy, const std::string& assetName,
	const Math::Vector3& pos, float angY, int hp)
{
	auto spModel = std::make_shared<KdModelWork>();
	spModel->SetModelData(ASSET_MGR.GetFilePath(assetName));

	spEnemy->SetModel(spModel);
	spEnemy->SetJsonData(m_json);
	spEnemy->Init();
	spEnemy->SetPos(pos);
	spEnemy->SetRotY(angY);
	spEnemy->SetHitPoint(hp);

	if (auto spPlayer = m_wpPlayer.lock())
	{
		spEnemy->SetTarget(spPlayer);
	}

	// this(EnemyManager)ポインタを渡す
	spEnemy->SetEnemyManager(this);
	spEnemy->SetEventHold(m_isEventHold);

	m_enemyList.push_back(spEnemy);
	SceneManager::Instance().AddObject(spEnemy);
}

void EnemyManager::SpawnAshigaru(const Math::Vector3& pos, float angY)
{
	auto spEnemy = std::make_shared<Ashigaru>();
	spEnemy->SetEnemyJsonData(m_json);	// Init() より前に渡す(Init が攻撃間隔を使うため)
	RegisterEnemy(spEnemy, "EnemyLOD1", pos, angY, m_json["Enemy"]["HP"].get<int>());

	EquipSword(spEnemy);
}

void EnemyManager::SpawnGatekeeper(const Math::Vector3& pos, float angY)
{
	// 足軽と同じモデルと刀を使う(体の大きさは Gatekeeper が決める)
	auto spEnemy = std::make_shared<Gatekeeper>();
	spEnemy->SetEnemyJsonData(m_json);	// Init() より前に渡す(Init が攻撃間隔を使うため)
	RegisterEnemy(spEnemy, "EnemyLOD1", pos, angY, m_json["Gatekeeper"]["HP"].get<int>());

	// 近くで使う高精細メッシュは、ノード数が同じモデルワークでないと描けない
	assert(m_spFullMeshData && spEnemy->GetModelWork()->GetNodes().size() == m_spFullMeshData->GetOriginalNodes().size()
		&& "門番のモデルワークと、高精細メッシュのノード数が一致しません");

	m_wpGatekeepers.push_back(spEnemy);

	EquipSword(spEnemy);
}

void EnemyManager::SpawnShogun(const Math::Vector3& pos, float angY)
{
	m_spBoss = std::make_shared<Shogun>();
	RegisterEnemy(m_spBoss, kFullMeshAssetName, pos, angY, m_json["Boss"]["HP"].get<int>());

	// 将軍の刀は、インスタンシングせず単独で描く
	m_spSword = std::make_shared<Sword>();
	m_spSword->Init();
	m_spSword->SetOwner(m_spBoss);
	m_spSword->SetTipPos(kBossSwordTipPos);
	m_spSword->SetParam(kSwordAssetName, kSwordBoneName, CreateEnemySwordOffset(kBossSwordScale));
	SceneManager::Instance().AddObject(m_spSword);

	m_spBoss->SetSword(m_spSword);

	m_isBossSpawn = true;
}

void EnemyManager::BuildInstanceBatches()
{
	FrustumCuller& _culler = FrustumCuller::Instance();

	auto  spPlayer = m_wpPlayer.lock();
	const Math::Vector3 _playerPos = !spPlayer ? Math::Vector3::Zero : spPlayer->GetPos();

	// ====================================================
	// カメラとプレイヤーの間にいる敵を、少し透けさせる(技でカメラが固定されている間だけ)
	// ====================================================
	{
		constexpr float kFadeMax = 0.75f;			// 透けさせる最大の割合(1.0で完全に消える)
		constexpr float kFadeTime = 0.25f;			// 透け切るまでの秒数
		constexpr float kFadeRadius = 4.0f;			// カメラ→プレイヤーの線から、この距離以内の敵を透けさせる
		constexpr float kFadeNearPlayer = 0.3f;		// プレイヤーの手前この距離までを対象にする(隣の敵は透けさせない)

		const bool _isFade = spPlayer && spPlayer->IsEnemyFade();
		const Math::Vector3 _camPos = KdShaderManager::Instance().GetCameraCB().CamPos;

		const Math::Vector3 _targetOffset = Math::Vector3(0.0f, kFadeTargetHeight, 0.0f);

		Math::Vector3 _toPlayer = _playerPos + _targetOffset - _camPos;
		const float _length = _toPlayer.Length();
		const bool _isValid = _isFade && _length > kMinFadeLength;
		if (_isValid) { _toPlayer /= _length; }

		const float _step = kFadeMax / kFadeTime * Application::Instance().GetDeltaTime();

		for (auto& _enemy : m_enemyList)
		{
			float _target = 0.0f;

			if (_isValid)
			{
				const Math::Vector3 _v = _enemy->GetPos() + _targetOffset - _camPos;
				const float _along = _v.Dot(_toPlayer);	// カメラからプレイヤー方向への距離

				if (_along > 0.0f && _along < _length - kFadeNearPlayer)
				{
					const float _side = (_v - _toPlayer * _along).Length();	// 線からの距離
					if (_side < kFadeRadius) { _target = kFadeMax; }
				}
			}

			float _now = _enemy->GetCameraFadeRate();
			_now += std::clamp(_target - _now, -_step, _step);
			_enemy->SetCameraFadeRate(_now);
		}
	}

	m_candidates.clear();
	for (auto& _enemy : m_enemyList)
	{
		// 透明になりきった敵は描かない(アルファ0でも深度は書き込まれ、後ろの物が隠れるため)
		if (_enemy->GetDitherRate() >= 1.0f) continue;

		const auto& _spModelWork = _enemy->GetModelWork();
		if (!_spModelWork) continue;

		// カリングには、敵自身のモデルデータの大きさを使う(LODで判定が揺れないように)
		const auto& _spOwnData = _spModelWork->GetData();
		if (!_spOwnData) continue;

		// カメラに映らない敵は、モデルも影も描かない
		if (!_culler.IsModelVisible(_spOwnData, _enemy->GetMatrix(), kCullMargin)) continue;

		m_candidates.push_back({ (_enemy->GetPos() - _playerPos).LengthSquared(), _enemy });
	}

	std::sort(m_candidates.begin(), m_candidates.end(),
		[](const DrawCandidate& lhs, const DrawCandidate& rhs) { return lhs.m_distSq < rhs.m_distSq; });

	int _shadowRank = 0;	// ボスを除いた、近い順の順位
	for (const auto& candidate : m_candidates)
	{
		const auto& _enemy = candidate.m_spEnemy;

		const auto& _spModelWork = _enemy->GetModelWork();
		if (!_spModelWork) continue;

		// カリングには、敵自身のモデルデータの大きさを使う(LODで判定が揺れないように)
		const auto& _spOwnData = _spModelWork->GetData();
		if (!_spOwnData) continue;

		std::shared_ptr<KdModelData>	_spMeshData = nullptr;
		UINT							_batchIndex = 0;
		bool							_isBoss = false;

		if (_enemy == m_spBoss)
		{
			_spMeshData = _spOwnData;
			_batchIndex = eBoss;
			_isBoss = true;
		}
		else if (_enemy->IsUseFullMeshNear() && _enemy->GetMeshLod() == kNearestMeshLod && m_spFullMeshData)
		{
			// 門番: 近いときは、LODモデルではなく高精細モデルで描く(リムライトは雑魚と同じ赤)
			_spMeshData = m_spFullMeshData;
			_batchIndex = eGatekeeper;
			_isBoss = false;
		}
		else if (m_spBillboardData && _enemy->GetMeshLod() >= kBillboardMinLod)
		{
			// 一番遠い敵(LOD4)は、板ポリで描く(ボーン計算も影も不要。影の順位にも数えない)
			const Math::Matrix& _mWorld = _enemy->GetMatrix();

			BillboardInstance _billboard;
			_billboard.m_pEnemy = _enemy.get();
			_billboard.m_pos = _mWorld.Translation();
			_billboard.m_scale = _mWorld.Right().Length();
			_billboard.m_ditherRate = _enemy->GetDitherRate();
			m_billboards.push_back(_billboard);
			continue;
		}
		else
		{
			const size_t _lodIndex = std::min<size_t>(_enemy->GetMeshLod(), m_lodModelDatas.size() - 1);
			_spMeshData = m_lodModelDatas[_lodIndex];
			_batchIndex = (UINT)_lodIndex;
			_isBoss = false;
		}

		if (!_spMeshData) continue;

		InstanceBatch& _batch = m_batches[_batchIndex];
		if (!_batch.m_spMeshData)   // 初回だけ
		{
			_batch.m_spMeshData = _spMeshData;
			_batch.m_isBoss = _isBoss;
			_batch.m_batchIndex = _batchIndex;
		}
		_batch.m_models.push_back(_spModelWork);
		_batch.m_worlds.push_back(_enemy->GetMatrix());
		_batch.m_ditherRates.push_back(_enemy->GetDitherRate());

		// 影を描く敵か(ボスは必ず描く)
		if (_isBoss || _shadowRank < kEnemyShadowMax) { ++_batch.m_shadowCount; }
		if (!_isBoss) { ++_shadowRank; }
	}
}

void EnemyManager::BuildSwordWorlds()
{
	if (!m_spEnemySwordData) return;

	FrustumCuller& _culler = FrustumCuller::Instance();

	for (const auto& candidate : m_candidates)
	{
		if (static_cast<int>(m_swordWorlds.size()) >= kSwordDrawMax) break;

		const auto& _enemy = candidate.m_spEnemy;

		// 透明になりきった敵の刀は描かない(本体と同じ)
		const float _ditherRate = _enemy->GetDitherRate();
		if (_ditherRate >= 1.0f) continue;

		// 遠い敵の刀は描かない(体が低ポリになる距離)
		if (_enemy->GetMeshLod() > kSwordMaxLod) continue;

		auto _spSword = _enemy->GetWeapon();
		if (!_spSword || !_spSword->IsReady()) continue;

		const Math::Matrix& _mWorld = _spSword->GetMatrix();

		// カメラに映らない刀は、モデルも影も描かない
		if (!_culler.IsModelVisible(m_spEnemySwordData, _mWorld, kSwordCullMargin)) continue;

		m_swordWorlds.push_back(_mWorld);
		m_swordDitherRates.push_back(_ditherRate);
	}
}

void EnemyManager::EquipSword(const std::shared_ptr<EnemyBase>& spEnemy)
{
	auto spSword = std::make_shared<Sword>();
	spSword->SetTrailEnable(false);
	spSword->SetInstancedDraw(true);	// 通常は、描画はEnemyManagerがまとめて行う
	spSword->Init();
	spSword->SetOwner(spEnemy);
	spSword->SetParam(kSwordAssetName, kSwordBoneName, CreateEnemySwordOffset());
	SceneManager::Instance().AddObject(spSword);

	spEnemy->SetWeapon(spSword);
}

void EnemyManager::InstanceBatch::Clear()
{
	m_models.clear();
	m_worlds.clear();
	m_ditherRates.clear();
	m_shadowCount = 0;
}
