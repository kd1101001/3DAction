#include "EnemyManager.h"

#include "../EvilSpirit/EvilSpiri.h"

#include "../../Player/Player.h"

#include "AssetManager.h"

void EnemyManager::Init()
{
	for (int i = 0;i < 100;++i)
	{
		Math::Vector3 pos = { (float)i,0,0 };

		m_spModel = std::make_shared<KdModelWork>();
		m_spModel->SetModelData(ASSET_MGR.GetFilePath("Player"));

		auto evilSpirit = std::make_shared<EvilSpirit>();
		evilSpirit->SetModel(m_spModel);
		evilSpirit->Init();
		evilSpirit->SetPos(pos);

		if (!m_wpPlayer.expired())
		{
			evilSpirit->SetTarget(m_wpPlayer.lock());
		}


		m_enemyList.push_back(evilSpirit);
	}
}

void EnemyManager::DrawLitInstanced()
{
	if (m_enemyList.empty()) { return; }

	// ------------------------------------------------------------
	// モデルの種類ごとにグループ分けする
	// (同じモデルデータを使っている敵だけを1回のDrawModelInstancedにまとめられるため)
	// ------------------------------------------------------------
	std::unordered_map<KdModelData*, std::vector<std::shared_ptr<KdModelWork>>>	batchModels;
	std::unordered_map<KdModelData*, std::vector<Math::Matrix>>	batchWorlds;

	for (auto& enemy : m_enemyList)
	{
		std::shared_ptr<KdModelWork> modelWork = enemy->GetModelWork(); // ★仮のインターフェース

		KdModelData* pKey = modelWork->GetData().get();
		if (!pKey) { continue; }

		batchModels[pKey].push_back(modelWork);
		batchWorlds[pKey].push_back(enemy->GetMatrix()); // KdGameObject標準のワールド行列
	}
	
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
