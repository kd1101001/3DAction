#include "EnemyManager.h"

#include "../EvilSpirit/EvilSpiri.h"
#include "../Boss/Boss.h"

#include "../Formation/FormationGenerator.h"

#include "../../Player/Player.h"

#include "../../../../Scene/SceneManager.h"

#include "../../../Weapon/Sword/Sword.h"

#include "AssetManager.h"

#include "../../../../Editor/MapEditor/MapEditor.h"

#include "../../../../GameSystem/FrustumCuller/FrustumCuller.h"

#include "../../../../main.h"

namespace
{
	// 敵(ボス・雑魚共通)の刀のオフセット
	Math::Matrix CreateEnemySwordOffset(float scale = 1.5f)
	{
		return Math::Matrix::CreateScale(scale) *
			Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(270)) *
			Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(270)) *
			Math::Matrix::CreateTranslation(Math::Vector3(-0.05f, 0.05f, -0.05f));
	}

	// 刀を描く敵のメッシュLODの上限（０～２）
	constexpr int kSwordMaxLod = 2;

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

	m_batches.clear();
	m_placements.clear();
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

	SpawnWave(m_waveCnt);

	m_knockOutNum = 0;

	m_spEnemySwordData = KdAssets::Instance().m_modeldatas.GetData(ASSET_MGR.GetFilePath("Wakizashi"));

	m_pAttackerVec.clear();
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

	// 攻撃者が生存してなければベクターから削除
	auto _it = m_pAttackerVec.begin();

	while (_it != m_pAttackerVec.end())
	{
		if ((*_it) == nullptr)
		{
			_it = m_pAttackerVec.erase(_it);
			continue;
		}

		if (!(*_it)->IsAlive())
		{
			// 生存していなければ攻撃権を削除
			_it = m_pAttackerVec.erase(_it);
		}
		else
		{
			++_it;
		}
	}

	static Math::Vector3 playerPos = Math::Vector3::Zero;
	if (auto spPlayer = m_wpPlayer.lock())
	{
		playerPos = spPlayer->GetPos();

		// フレームカウンタ(Mid/Farランクの間引き周期の判定に使う。ここで1回だけ進める)
		++m_frameCount;
	}

	for (auto& enemy : m_enemyList)
	{
		float distSq = (enemy->GetPos() - playerPos).LengthSquared();
		enemy->UpdateLod(distSq, m_frameCount);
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
			m_waveCnt = wave3;
			SpawnWave(m_waveCnt);
			SpawnBoss();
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

	if (GetAsyncKeyState('Y') & 0x8000)
	{
		for (auto& _enemy : m_enemyList)
		{
			_enemy->OnHit(Math::Vector3::Zero, false, 0, 20);
		}
	}
}

void EnemyManager::PreDraw()
{
	// 情報をクリア
	m_swordWorlds.clear();
	m_swordDitherRates.clear();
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

		const Math::Vector3 _rimColor = _batch.m_isBoss
			? Math::Vector3(0.0f, 0.0f, 0.0f)	// ボス: 黒
			: Math::Vector3(1.0f, 0.0f, 0.0f);	// 雑魚: 赤

		// リムライトの有効化
		_shader.SetRimLightEnable(true);
		// リムライトの設定
		_shader.SetRimLight(_rimColor, 2.0f, 0.4f);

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
	//===================================================
	// 
	// 刀の描画
	// 
	//===================================================
	if (m_swordWorlds.empty()) return;

	KdShaderManager::Instance().m_StandardShader.DrawStaticModelInstanced(m_spEnemySwordData, m_swordWorlds, kWhiteColor, Math::Vector3::Zero, &m_swordDitherRates, (UINT)kSwordDrawMax);
}

void EnemyManager::GenerateDepthMapFromLightMDInstanced()
{
	//===================================================
	// 
	// 刀の描画
	// 
	//===================================================
	if (m_swordWorlds.empty()) return;

	KdShaderManager::Instance().m_StandardShader.DrawStaticModelInstanced(m_spEnemySwordData, m_swordWorlds, kWhiteColor, Math::Vector3::Zero, &m_swordDitherRates, (UINT)kSwordShadowMax);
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

bool EnemyManager::HasAttackToken(EnemyBase* enemy)
{
	// ヌルポインタ、ボスはfalseを返す
	if (!enemy || enemy == m_spBoss.get()) return false;

	// 攻撃権を所持しているか確認する
	for (auto _enemy : m_pAttackerVec)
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

	// 攻撃者が上限値より小さいなら追加
	if (m_pAttackerVec.size() < kAttackTokenMax)
	{
		m_pAttackerVec.push_back(enemy);
		return true;
	}
	else
	{
		return false;
	}
}

void EnemyManager::AttackTokenRelease(EnemyBase* enemy)
{
	if (!enemy) return;

	// 指定した攻撃者を削除
	std::erase(m_pAttackerVec, enemy);
}

void EnemyManager::SpawnEnemy(const FormationPlacement& placement)
{
	// モデルのパスを取得
	const auto& _modelPath = ASSET_MGR.GetFilePath("EnemyLOD1");

	// 配置のベクターを取得
	const auto _posVec = FormationGenerator::CreatePositions(placement);

	// HPの設定
	const int _hp = m_json["Enemy"]["HP"];

	for (const auto& offset : _posVec)
	{
		auto _spModel = std::make_shared<KdModelWork>();
		_spModel->SetModelData(_modelPath);

		auto _enemy = std::make_shared<EvilSpirit>();
		_enemy->SetModel(_spModel);
		_enemy->SetJsonData(m_json);
		_enemy->Init();
		_enemy->SetPos(offset);
		_enemy->SetRotY(FormationGenerator::GetEnemyAngY(placement));
		_enemy->SetHitPoint(_hp);

		if (auto spPlayer = m_wpPlayer.lock())
		{
			_enemy->SetTarget(spPlayer);
		}

		// this(EnemyManager)ポインタを渡す
		_enemy->SetEnemyManager(this);

		m_enemyList.push_back(_enemy);
		SceneManager::Instance().AddObject(_enemy);

		// 刀の生成
		auto spEnemySword = std::make_shared<Sword>();
		spEnemySword->SetTrailEnable(false);
		spEnemySword->SetInstancedDraw(true);	// 描画はEnemyManagerがまとめて行う
		spEnemySword->Init();
		spEnemySword->SetOwner(_enemy);
		spEnemySword->SetParam("Wakizashi", "ik_hand_gun", CreateEnemySwordOffset());
		SceneManager::Instance().AddObject(spEnemySword);

		_enemy->SetWeapon(spEnemySword);
	}
}

void EnemyManager::SpawnWave(int wave)
{
	for (const auto& placement : m_placements)
	{
		// 指定されたウェーブの配置データだけを使って敵を生成
		if (placement.wave == wave)
		{
			SpawnEnemy(placement);
		}
	}
}

void EnemyManager::SpawnBoss()
{
	auto _spModel = std::make_shared<KdModelWork>();
	_spModel->SetModelData(ASSET_MGR.GetFilePath("Enemy"));

	m_spBoss = std::make_shared<Boss>();
	m_spBoss->SetModel(_spModel);
	m_spBoss->SetJsonData(m_json);
	m_spBoss->Init();

	Math::Vector3 pos =
	{
		m_json["Boss"]["Pos"]["X"],
		m_json["Boss"]["Pos"]["Y"],
		m_json["Boss"]["Pos"]["Z"]
	};

	m_spBoss->SetPos(pos);
	m_spBoss->SetHitPoint(m_json["Boss"]["HP"]);
	m_spBoss->SetRotY(m_json["Boss"]["AngY"]);

	if (auto spPlayer = m_wpPlayer.lock())
	{
		m_spBoss->SetTarget(spPlayer);
	}

	m_enemyList.push_back(m_spBoss);

	SceneManager::Instance().AddObject(m_spBoss);

	//Math::Matrix mSwordOffsetWorld =
	//	Math::Matrix::CreateScale(2.0f) *
	//	Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(270)) *
	//	Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(270)) *
	//	Math::Matrix::CreateTranslation(Math::Vector3(-0.05f, 0.05f, -0.05f));

	m_spSword = std::make_shared<Sword>();
	m_spSword->Init();
	m_spSword->SetOwner(m_spBoss);
	m_spSword->SetTipPos(Math::Vector3(0, 0, 0.7f));
	m_spSword->SetParam("Wakizashi", "ik_hand_gun", CreateEnemySwordOffset(2.0f));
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

		Math::Vector3 _toPlayer = _playerPos + Math::Vector3(0.0f, 1.0f, 0.0f) - _camPos;
		const float _length = _toPlayer.Length();
		const bool _isValid = _isFade && _length > 0.001f;
		if (_isValid) { _toPlayer /= _length; }

		const float _step = kFadeMax / kFadeTime * Application::Instance().GetDeltaTime();

		for (auto& _enemy : m_enemyList)
		{
			float _target = 0.0f;

			if (_isValid)
			{
				const Math::Vector3 _v = _enemy->GetPos() + Math::Vector3(0.0f, 1.0f, 0.0f) - _camPos;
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
		else
		{
			const size_t _lodIndex = std::min<size_t>(_enemy->GetMeshLod(), m_lodModelDatas.size() - 1);
			_spMeshData = m_lodModelDatas[_lodIndex];
			_batchIndex = (UINT)_lodIndex;
			_isBoss = false;
		}

		if (!_spMeshData) continue;

		InstanceBatch& _batch = m_batches[_spMeshData.get()];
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
		if ((int)m_swordWorlds.size() >= kSwordDrawMax) break;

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

void EnemyManager::InstanceBatch::Clear()
{
	m_models.clear();
	m_worlds.clear();
	m_ditherRates.clear();
	m_shadowCount = 0;
}
