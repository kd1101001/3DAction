#include "EnemyManager.h"

#include <execution>

#include "../EvilSpirit/EvilSpiri.h"

#include "../../Player/Player.h"

#include "AssetManager.h"

void EnemyManager::Init()
{
	// １スクワッドあたりの人数（リーダーを含む）
	constexpr int SquadSize = 7;
	std::shared_ptr<EvilSpirit> spCurrentLeader = nullptr;
	int m_indexInSquad = 0;

	for (int i = 0;i < 10;++i)
	{
		for (int k = 0;k < 20;k++)
		{
			Math::Vector3 pos = { 20 + (float)i,0,60 - (float)k };

			m_spModel = std::make_shared<KdModelWork>();
			m_spModel->SetModelData(ASSET_MGR.GetFilePath("Enemy"));

			auto evilSpirit = std::make_shared<EvilSpirit>();
			evilSpirit->SetModel(m_spModel);
			evilSpirit->Init();
			evilSpirit->SetPos(pos);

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
		}
	}
}

void EnemyManager::PreUpdate()
{
	auto it = m_enemyList.begin();

	while (it != m_enemyList.end())
	{
		if ((*it)->IsExpired())	// IsExpired() ・・・ 無効ならtrue
		{
			// 無効なオブジェクトをリストから削除
			it = m_enemyList.erase(it);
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
	std::for_each(std::execution::par, m_enemyList.begin(), m_enemyList.end(),
		[](std::shared_ptr<EvilSpirit>& enemy)
		{
			enemy->UpdateSkeleton();
		});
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

	//for (auto& enemy : m_enemyList)
	//{
	//	std::shared_ptr<KdModelWork> modelWork = enemy->GetModelWork(); // ★仮のインターフェース

	//	KdModelData* pKey = modelWork->GetData().get();
	//	if (!pKey) continue;

	//	batchModels[pKey].push_back(modelWork);
	//	batchWorlds[pKey].push_back(enemy->GetMatrix()); // KdGameObject標準のワールド行列
	//}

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

void EnemyManager::DrawGenerateDepthMapFromLightInstanced()
{
	if (m_enemyList.empty()) return;

	// ------------------------------------------------------------
	// モデルの種類ごとにグループ分けする
	// (同じモデルデータを使っている敵だけを1回のDrawModelInstancedにまとめられるため)
	// ------------------------------------------------------------
	std::unordered_map<KdModelData*, std::vector<std::shared_ptr<KdModelWork>>>	batchModels;
	std::unordered_map<KdModelData*, std::vector<Math::Matrix>>	batchWorlds;

	//for (auto& enemy : m_enemyList)
	//{
	//	std::shared_ptr<KdModelWork> modelWork = enemy->GetModelWork(); // ★仮のインターフェース

	//	KdModelData* pKey = modelWork->GetData().get();
	//	if (!pKey) continue;

	//	batchModels[pKey].push_back(modelWork);
	//	batchWorlds[pKey].push_back(enemy->GetMatrix()); // KdGameObject標準のワールド行列
	//}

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