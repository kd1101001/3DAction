#include "EnemyManager.h"

#include "../EvilSpirit/EvilSpiri.h"
#include "../Boss/Boss.h"

#include "../../Player/Player.h"

#include "../../../../Scene/SceneManager.h"

#include "../../../Weapon/Sword/Sword.h"

#include "AssetManager.h"

void EnemyManager::Init()
{
	ASSET_MGR.LoadJson("AttackAnimation", m_attackJson);
	ASSET_MGR.LoadJson("EnemyData", m_json);

	m_enemyList.clear();

	m_waveCnt = wave1;

	SpawnEnemy(kWaveTable[wave1]);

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
			Math::Vector3 pos = { -65, 0, 10 };
			SpawnEnemy(kWaveTable[wave2]);
		}
		else if (m_waveCnt == wave2)
		{
			m_waveCnt = wave3;
			Math::Vector3 pos = { 35, 0, 0 };
			SpawnEnemy(kWaveTable[wave3]);
			SpawnBoss(pos);
		}
	}
}

void EnemyManager::DrawLitInstanced()
{
	if (m_enemyList.empty()) return;

	// ------------------------------------------------------------
	// モデルの種類ごとにグループ分けする
	// (同じモデルデータを使っている敵だけを1回のDrawModelInstancedにまとめられるため)
	// ------------------------------------------------------------
	std::unordered_map<KdModelData*, std::vector<std::shared_ptr<KdModelWork>>>	batchModels;
	std::unordered_map<KdModelData*, std::vector<Math::Matrix>>	batchWorlds;

	BuildInstanceBatches(batchModels, batchWorlds);
	
	// ------------------------------------------------------------
	// モデル種類ごとに1回ずつインスタンシング描画
	// ------------------------------------------------------------

	// リムライトの有効化
	KdShaderManager::Instance().m_StandardShader.SetRimLightEnable(true);

	for (auto& [pModelData, models] : batchModels)
	{
		// リムライトの設定
		KdShaderManager::Instance().m_StandardShader.SetRimLight(Math::Vector3(1.0f, 0.0f, 0.0f), 2.0f, 0.4f);

		KdShaderManager::Instance().m_StandardShader.DrawModelInstanced(
			models,
			batchWorlds[pModelData]);
	}

	// リムライトを無効化
	KdShaderManager::Instance().m_StandardShader.SetRimLightEnable(false);
}

void EnemyManager::GenerateDepthMapFromLightInstanced()
{
	if (m_enemyList.empty()) return;

	// ------------------------------------------------------------
	// モデルの種類ごとにグループ分けする
	// (同じモデルデータを使っている敵だけを1回のDrawModelInstancedにまとめられるため)
	// ------------------------------------------------------------
	std::unordered_map<KdModelData*, std::vector<std::shared_ptr<KdModelWork>>>	batchModels;
	std::unordered_map<KdModelData*, std::vector<Math::Matrix>>	batchWorlds;

	BuildInstanceBatches(batchModels, batchWorlds);

	// ------------------------------------------------------------
	// モデル種類ごとに1回ずつインスタンシング描画
	// ------------------------------------------------------------
	for (auto& [pModelData, models] : batchModels)
	{
		KdShaderManager::Instance().m_StandardShader.DrawModelInstanced(
			models,
			batchWorlds[pModelData]);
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
			m_spModel->SetModelData(ASSET_MGR.GetFilePath("Enemy"));

			auto spEvilSpirit = std::make_shared<EvilSpirit>();
			spEvilSpirit->SetModel(m_spModel);
			spEvilSpirit->SetJsonData(m_attackJson, m_json);
			spEvilSpirit->Init();
			spEvilSpirit->SetPos(pos);
			spEvilSpirit->SetHitCnt(data.hp);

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
	//// １スクワッドあたりの人数（リーダーを含む）
	//constexpr int SquadSize = 7;
	//std::shared_ptr<EvilSpirit> spCurrentLeader = nullptr;
	//int m_indexInSquad = 0;

	//for (int i = 0;i < data.spawnNum;++i)
	//{
	//	Math::Vector3 pos = { data.pos.x + (float)i, data.pos.y, data.pos.z - (float)k };

	//	m_spModel = std::make_shared<KdModelWork>();
	//	m_spModel->SetModelData(ASSET_MGR.GetFilePath("Enemy"));

	//	auto evilSpirit = std::make_shared<EvilSpirit>();
	//	evilSpirit->SetModel(m_spModel);
	//	evilSpirit->SetJsonData(m_attackJson, m_json);
	//	evilSpirit->Init();
	//	evilSpirit->SetPos(pos);
	//	evilSpirit->SetHitCnt(data.hp);

	//	if (!m_wpPlayer.expired())
	//	{
	//		evilSpirit->SetTarget(m_wpPlayer.lock());
	//	}

	//	// スクワッド編成
	//	if (m_indexInSquad == 0)
	//	{
	//		spCurrentLeader = evilSpirit;
	//		evilSpirit->SetIsLeader(true);
	//	}
	//	else
	//	{
	//		evilSpirit->SetIsLeader(false);
	//		evilSpirit->SetLeader(spCurrentLeader);

	//		// リーダーを中心に散らばる位置を割り当てる
	//		float angle = (360.0f / (SquadSize - 1)) * (m_indexInSquad - 1);
	//		float radius = 3.5f;
	//		Math::Vector3 offset =
	//		{
	//			cosf(DirectX::XMConvertToRadians(angle)) * radius,
	//			0.0f,
	//			sinf(DirectX::XMConvertToRadians(angle)) * radius
	//		};
	//	}

	//	m_indexInSquad = (m_indexInSquad + 1) % SquadSize;

	//	m_enemyList.push_back(evilSpirit);

	//	SceneManager::Instance().AddObject(evilSpirit);
	//}
}

void EnemyManager::SpawnBoss(const Math::Vector3& _pos)
{
	m_spModel = std::make_shared<KdModelWork>();
	m_spModel->SetModelData(ASSET_MGR.GetFilePath("Enemy"));

	m_spBoss = std::make_shared<Boss>();
	m_spBoss->SetModel(m_spModel);
	m_spBoss->SetJsonData(m_attackJson, m_json);
	m_spBoss->Init();
	m_spBoss->SetPos(_pos);
	m_spBoss->SetHitCnt(5);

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
}

void EnemyManager::BuildInstanceBatches(
	std::unordered_map<KdModelData*, std::vector<std::shared_ptr<KdModelWork>>>& outModels,
	std::unordered_map<KdModelData*, std::vector<Math::Matrix>>& outWorlds)
{
	for (auto& enemy : m_enemyList)
	{
		auto modelWork = enemy->GetModelWork();
		KdModelData* pKey = modelWork->GetData().get();
		if (!pKey) continue;

		outModels[pKey].push_back(modelWork);
		outWorlds[pKey].push_back(enemy->GetMatrix());
	}
}