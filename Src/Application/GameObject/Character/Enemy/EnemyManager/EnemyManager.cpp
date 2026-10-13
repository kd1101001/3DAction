#include "EnemyManager.h"

#include "../EvilSpirit/EvilSpiri.h"
#include "../Boss/Boss.h"

#include "../../Player/Player.h"

#include "../../../../Scene/SceneManager.h"

#include "../../../Weapon/Sword/Sword.h"

#include "AssetManager.h"

#include "../../../../GameSystem/FrustumCuller/FrustumCuller.h"

namespace
{
	// カリング用の球の余裕(アニメーションで手足が伸びても消えないようにする)
	constexpr float kCullMargin = 1.3f;
}

void EnemyManager::Init()
{
	ASSET_MGR.LoadJson("AttackAnimation", m_attackJson);
	ASSET_MGR.LoadJson("EnemyData", m_json);

	// LODごとのモデルデータを読み込む(添字0が近距離)
	m_lodModelDatas.clear();
	for (const char* _name : { "EnemyLOD1", "EnemyLOD2", "EnemyLOD3" })
	{
		m_lodModelDatas.push_back(KdAssets::Instance().m_modeldatas.GetData(ASSET_MGR.GetFilePath(_name)));
	}

	m_waveCnt = wave1;

	SpawnEnemy(SpawnData(EnemyType::eEnemy));

	m_knockOutNum = 0;
}

void EnemyManager::PreUpdate()
{
	auto it = m_enemyList.begin();

	while (it != m_enemyList.end())
	{
		if ((*it)->IsExpired())	// IsExpired() ・・・ 無効ならtrue
		{
			if ((*it) == m_spBoss)
			{
				m_waveCnt = waveClear;
			}

			// 無効なオブジェクトをリストから削除
			it = m_enemyList.erase(it);
			++m_knockOutNum;
		}
		else
		{
			++it;	// 次の要素へイテレータを進める
		}
	}

	if (m_wpPlayer.expired()) return;

	Math::Vector3 playerPos = m_wpPlayer.lock()->GetPos();

	// フレームカウンタ(Mid/Farランクの間引き周期の判定に使う。ここで1回だけ進める)
	static int s_frameCount = 0;
	++s_frameCount;

	for (auto& enemy : m_enemyList)
	{
		float distSq = (enemy->GetPos() - playerPos).LengthSquared();
		enemy->UpdateLod(distSq, s_frameCount);
	}

	if (m_enemyList.empty())
	{
		if (m_waveCnt == wave1)
		{
			m_waveCnt = wave2;
			SpawnEnemy(SpawnData(EnemyType::eEnemy));
		}
		else if (m_waveCnt == wave2)
		{
			m_waveCnt = wave3;
			SpawnEnemy(SpawnData(EnemyType::eEnemy));
			SpawnBoss();
		}
	}
}

void EnemyManager::DrawLitInstanced()
{
	if (m_enemyList.empty()) return;

	BatchMap _batches;
	BuildInstanceBatches(_batches, CullMode::Camera);

	for (auto& _pair : _batches)
	{
		InstanceBatch& _batch = _pair.second;

		// リムライトの有効化
		KdShaderManager::Instance().m_StandardShader.SetRimLightEnable(true);
		// リムライトの設定
		KdShaderManager::Instance().m_StandardShader.SetRimLight(Math::Vector3(1.0f, 0.0f, 0.0f), 2.0f, 0.4f);

		KdShaderManager::Instance().m_StandardShader.DrawModelInstanced(
			_batch.m_spMeshData, _batch.m_models, _batch.m_worlds);
	}

	// リムライトを無効化
	KdShaderManager::Instance().m_StandardShader.SetRimLightEnable(false);
}

void EnemyManager::GenerateDepthMapFromLightInstanced()
{
	if (m_enemyList.empty()) return;

	BatchMap _batches;
	BuildInstanceBatches(_batches, CullMode::Shadow);

	for (auto& _pair : _batches)
	{
		InstanceBatch& _batch = _pair.second;

		KdShaderManager::Instance().m_StandardShader.DrawModelInstanced(
			_batch.m_spMeshData, _batch.m_models, _batch.m_worlds);
	}
}

bool EnemyManager::IsStopGameBGM() const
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
	return m_spBoss ? m_spBoss->GetDegAngY() + 30 : 0;
}

int EnemyManager::GetBossHP() const
{
	if (!m_spBoss) return m_json["Boss"]["HP"];

	return m_spBoss->GetHP();
}

WaveSpawnData EnemyManager::SpawnData(EnemyType type)
{
	// ウェーブカウントの下限・上限の設定
	m_waveCnt = std::clamp(m_waveCnt, (int)wave1, (int)wave3);

	WaveSpawnData data;

	// 座標の設定
	data.pos =
	{
		m_json["Enemy"]["Pos"]["X"][m_waveCnt],
		m_json["Enemy"]["Pos"]["Y"][m_waveCnt],
		m_json["Enemy"]["Pos"]["Z"][m_waveCnt]
	};

	// 召喚数の設定
	data.spawnNum	= m_json["Enemy"]["SpawnNum"][m_waveCnt];
	// HPの設定
	data.hp			= m_json["Enemy"]["HP"];

	// データを取得
	return data;
}

void EnemyManager::SpawnEnemy(const WaveSpawnData& data)
{
	constexpr int SquadSize = 7;
	constexpr float kSpacing = 2.0f;	// 敵同士の間隔、および段と段の間隔

	std::shared_ptr<EvilSpirit> spCurrentLeader = nullptr;
	int indexInSquad = 0;

	int remaining = data.spawnNum;
	int ring = 0;

	while (remaining > 0)
	{
		float radius = kSpacing * (ring + 1);

		// この段(リング)に入る体数を、円周÷間隔で求める
		int countInRing = (int)(2.0f * DirectX::XM_PI * radius / kSpacing);
		if (countInRing < 1) countInRing = 1;

		// 残り体数がそれより少なければ、残りの数だけで打ち切る
		countInRing = std::min(countInRing, remaining);

		for (int n = 0; n < countInRing; ++n)
		{
			float angle = (360.0f / countInRing) * n;

			Math::Vector3 pos = data.pos;
			pos.x += cosf(DirectX::XMConvertToRadians(angle)) * radius;
			pos.z += sinf(DirectX::XMConvertToRadians(angle)) * radius;

			m_spModel = std::make_shared<KdModelWork>();
			m_spModel->SetModelData(ASSET_MGR.GetFilePath("EnemyLOD1"));

			auto spEvilSpirit = std::make_shared<EvilSpirit>();
			spEvilSpirit->SetModel(m_spModel);
			spEvilSpirit->SetJsonData(m_attackJson, m_json);
			spEvilSpirit->Init();
			spEvilSpirit->SetPos(pos);
			spEvilSpirit->SetHitPoint(data.hp);

			if (!m_wpPlayer.expired())
			{
				spEvilSpirit->SetTarget(m_wpPlayer.lock());
			}

			if (indexInSquad == 0)
			{
				spCurrentLeader = spEvilSpirit;
				spEvilSpirit->SetIsLeader(true);
			}
			else
			{
				spEvilSpirit->SetIsLeader(false);
				spEvilSpirit->SetLeader(spCurrentLeader);
			}

			indexInSquad = (indexInSquad + 1) % SquadSize;

			m_enemyList.push_back(spEvilSpirit);
			SceneManager::Instance().AddObject(spEvilSpirit);
		}

		remaining -= countInRing;
		++ring;
	}
}

void EnemyManager::SpawnBoss()
{
	m_spModel = std::make_shared<KdModelWork>();
	m_spModel->SetModelData(ASSET_MGR.GetFilePath("Enemy"));

	m_spBoss = std::make_shared<Boss>();
	m_spBoss->SetModel(m_spModel);
	m_spBoss->SetJsonData(m_attackJson, m_json);
	m_spBoss->Init();

	Math::Vector3 pos =
	{
		m_json["Boss"]["Pos"]["X"],
		m_json["Boss"]["Pos"]["Y"],
		m_json["Boss"]["Pos"]["Z"]
	};

	m_spBoss->SetPos(pos);
	m_spBoss->SetHitPoint(m_json["Boss"]["HP"]);

	if (!m_wpPlayer.expired())
	{
		m_spBoss->SetTarget(m_wpPlayer.lock());
	}

	m_enemyList.push_back(m_spBoss);

	SceneManager::Instance().AddObject(m_spBoss);

	Math::Matrix mSwordOffsetWorld =
		Math::Matrix::CreateScale(2.0f) *
		Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(270)) *
		Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(270)) *
		Math::Matrix::CreateTranslation(Math::Vector3(-0.05f, 0.05f, -0.05f));

	m_spSword = std::make_shared<Sword>();
	m_spSword->Init();
	m_spSword->SetOwner(m_spBoss);
	m_spSword->SetTipPos(Math::Vector3(0, 0, 0.7f));
	m_spSword->SetParam("Wakizashi", "ik_hand_gun", mSwordOffsetWorld);
	SceneManager::Instance().AddObject(m_spSword);

	m_spBoss->SetSword(m_spSword);

	m_isBossSpawn = true;
}

void EnemyManager::BuildInstanceBatches(BatchMap& outBatches, CullMode cullMode)
{
	FrustumCuller& _culler = FrustumCuller::Instance();

	for (auto& _enemy : m_enemyList)
	{
		auto _spModelWork = _enemy->GetModelWork();
		if (!_spModelWork) continue;

		// カリングには、敵自身のモデルデータの大きさを使う(LODで判定が揺れないように)
		auto _spOwnData = _spModelWork->GetData();
		if (!_spOwnData) continue;

		// 範囲に全くかかっていない敵は、描画リストに入れない
		if (cullMode == CullMode::Camera && !_culler.IsModelVisible(_spOwnData, _enemy->GetMatrix(), kCullMargin)) continue;
		if (cullMode == CullMode::Shadow && !_culler.IsModelShadowVisible(_spOwnData, _enemy->GetMatrix(), kCullMargin)) continue;

		// 描画に使うモデルデータ：ボスは自分のモデル(高ポリ)、それ以外はLODの段階で選ぶ
		std::shared_ptr<KdModelData> _spMeshData = _spOwnData;

		const size_t _lod = (size_t)_enemy->GetMeshLod();
		if (_enemy != m_spBoss && _lod < m_lodModelDatas.size() && m_lodModelDatas[_lod])
		{
			_spMeshData = m_lodModelDatas[_lod];
		}

		InstanceBatch& _batch = outBatches[_spMeshData.get()];
		_batch.m_spMeshData = _spMeshData;
		_batch.m_models.push_back(_spModelWork);
		_batch.m_worlds.push_back(_enemy->GetMatrix());
	}
}