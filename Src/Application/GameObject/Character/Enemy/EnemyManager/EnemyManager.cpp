#include "EnemyManager.h"

#include <execution>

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

	Math::Vector3 pos = { -20,0,60 };
	//SpawnEnemy(pos, 1);
	SpawnBoss(pos);

	m_knockOutNum = 0;

	m_isBossSpawn = false;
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
			SpawnEnemy(pos, 1);
		}
		else if (m_waveCnt == wave2)
		{
			m_waveCnt = wave3;
			Math::Vector3 pos = { 35, 0, 0 };
			SpawnEnemy(pos, 2);
		}
		
		if (m_isBossSpawn)
		{

		}
	}

	// =================================================================
	// 
	// マルチスレッド化
	// -----------------------------------------------------------------
	// 
	// 各敵のボーン計算(重い処理)を複数スレッドで分担して同時に行う
	//  各敵は自分専用のKdModelWork(データが別々)を持っているので、
	//  同時に書き換えても他の敵のデータと衝突しない
	// 
	// =================================================================
	//std::for_each(std::execution::par, m_enemyList.begin(), m_enemyList.end(),
	//	[](std::shared_ptr<EvilSpirit>& enemy)
	//	{
	//		enemy->UpdateSkeleton();
	//	});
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

void EnemyManager::SpawnEnemy(const Math::Vector3& _pos, const int _hinCnt)
{
	// １スクワッドあたりの人数（リーダーを含む）
	constexpr int SquadSize = 7;
	std::shared_ptr<EvilSpirit> spCurrentLeader = nullptr;
	int m_indexInSquad = 0;

	for (int i = 0;i < 10;++i)
	{
		for (int k = 0;k < 20;k++)
		{
			Math::Vector3 pos = { _pos.x + (float)i,_pos.y,_pos.z - (float)k };

			m_spModel = std::make_shared<KdModelWork>();
			m_spModel->SetModelData(ASSET_MGR.GetFilePath("Enemy"));

			auto evilSpirit = std::make_shared<EvilSpirit>();
			evilSpirit->SetModel(m_spModel);
			evilSpirit->SetJsonData(m_attackJson, m_json);
			evilSpirit->Init();
			evilSpirit->SetPos(pos);
			evilSpirit->SetHitCnt(_hinCnt);

			if (!m_wpPlayer.expired())
			{
				evilSpirit->SetTarget(m_wpPlayer.lock());
			}

			// スクワッド編成
			if (m_indexInSquad == 0)
			{
				spCurrentLeader = evilSpirit;
				evilSpirit->SetIsLeader(true);
			}
			else
			{
				evilSpirit->SetIsLeader(false);
				evilSpirit->SetLeader(spCurrentLeader);

				// リーダーを中心に散らばる位置を割り当てる
				float angle = (360.0f / (SquadSize - 1)) * (m_indexInSquad - 1);
				float radius = 3.5f;
				Math::Vector3 offset =
				{
					cosf(DirectX::XMConvertToRadians(angle)) * radius,
					0.0f,
					sinf(DirectX::XMConvertToRadians(angle)) * radius
				};
			}

			m_indexInSquad = (m_indexInSquad + 1) % SquadSize;

			m_enemyList.push_back(evilSpirit);

			if (m_waveCnt != wave1)
			{
				SceneManager::Instance().AddObject(evilSpirit);
			}
		}
	}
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

	if (m_waveCnt != wave1)
	{
		SceneManager::Instance().AddObject(m_spBoss);
	}

	Math::Matrix mSwordOffsetWorld =
		Math::Matrix::CreateScale(2.0f) *
		Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(270)) *
		Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(270)) *
		Math::Matrix::CreateTranslation(Math::Vector3(-0.05f, 0.05f, -0.05f));

	auto sword = std::make_shared<Sword>();
	sword->Init();
	sword->SetOwner(m_spBoss);
	sword->SetParam("Wakizashi", "ik_hand_gun", mSwordOffsetWorld);
	SceneManager::Instance().AddObject(sword);

	m_isBossSpawn = true;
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