#include "GameScene.h"
#include"../SceneManager.h"

#include "AssetManager.h"

#include "../../GameObject/Camera/FPSCamera/FPSCamera.h"
#include "../../GameObject/Camera/TPSCamera/TPSCamera.h"

#include "../../GameObject/Character/Player/Player.h"
#include "../../GameObject/Character/Enemy/EvilSpirit/EvilSpiri.h"
#include "../../GameObject/Character/Enemy/Boss/Boss.h"
#include "../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

#include "../../GameObject/Weapon/Sword/Sword.h"

#include "../../Editor/MapEditor/MapEditor.h"

#include "../../GameObject/Environment/Sky/Sky.h"

#include "../../GameSystem/UI/GameUI/GameUI.h"

void GameScene::Event()
{
	if (m_spEnemyManager)
	{
		if (m_spEnemyManager->GetEnemyList().empty() && m_spEnemyManager->GetWave() == m_spEnemyManager->waveClear)
		{
			SceneManager::Instance().SetNextScene(SceneManager::SceneType::Title);
		}
	}
}

void GameScene::Init()
{
	// =================================================
	// カメラ（エディタ用）
	// =================================================
	auto camera = std::make_shared<FPSCamera>();
	camera->Init();
	m_objList.push_back(camera);

	// =================================================
	// カメラ（ゲーム：プレイヤー追尾）
	// =================================================
	m_spTPSCamera = std::make_shared<TPSCamera>();
	m_spTPSCamera->Init();
	m_objList.push_back(m_spTPSCamera);

	// =================================================
	// プレイヤー
	// =================================================
	m_spPlayer = std::make_shared<Player>();
	m_spPlayer->Init();
	m_objList.push_back(m_spPlayer);

	// =================================================
	// 刀
	// =================================================
	auto sword = std::make_shared<Sword>();
	sword->Init();
	m_objList.push_back(sword);

	// =================================================
	// 空
	// =================================================
	auto sky = std::make_shared<Sky>();
	sky->Init();
	m_objList.push_back(sky);

	// =================================================
	// ゲームシーンUI
	// =================================================
	m_spGameUI = std::make_shared<GameUI>();
	m_spGameUI->Init();
	m_objList.push_back(m_spGameUI);

	// =================================================
	// エフェクシアのカメラの設定
	// =================================================
	KdEffekseerManager::GetInstance().SetCamera(m_spTPSCamera->GetCamera());

	// =================================================
	// 「ターゲット情報」をセットする
	// =================================================
	m_spPlayer->SetCamera(m_spTPSCamera);
	m_spPlayer->SetSword(sword);
	sword->SetPlayer(m_spPlayer);
	m_spTPSCamera->SetTarget(m_spPlayer);
	for (auto& mapObj : MapEditor::Instance().GetMapObject())
	{
		m_spTPSCamera->RegistHitObject(mapObj);
	}
}

void GameScene::Enter()
{
	if (m_spPlayer)
	{
		m_spPlayer->Init();
	}

	if (m_spTPSCamera)
	{
		m_spTPSCamera->Init();
	}

	// =================================================
	// 敵：悪霊
	// =================================================
	m_spEnemyManager = std::make_shared<EnemyManager>();
	m_spEnemyManager->SetPlayer(m_spPlayer);
	m_spEnemyManager->Init();
	m_objList.push_back(m_spEnemyManager);

	for (auto& enemy : m_spEnemyManager->GetEnemyList())
	{
		m_objList.push_back(enemy);
	}

	// =================================================
	// 「ターゲット情報」をセットする
	// =================================================
	m_spGameUI->SetEnemyManager(m_spEnemyManager);
}

void GameScene::Exit()
{

}
