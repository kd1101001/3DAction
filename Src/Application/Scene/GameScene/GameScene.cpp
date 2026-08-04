#include "GameScene.h"
#include"../SceneManager.h"

#include "AssetManager.h"

#include "../../GameObject/Camera/FPSCamera/FPSCamera.h"
#include "../../GameObject/Camera/TPSCamera/TPSCamera.h"

#include "../../GameObject/Character/Player/Player.h"
#include "../../GameObject/Character/Enemy/EvilSpirit/EvilSpiri.h"

#include "../../GameObject/Weapon/Sword/Sword.h"

#include "../../Editor/MapEditor/MapEditor.h"

#include "../../GameObject/Environment/Sky/Sky.h"

void GameScene::Event()
{
	
}

void GameScene::Init()
{
	// =================================================
	// モデルの描画
	// =================================================
	

	// =================================================
	// カメラ（エディタ用）
	// =================================================
	auto camera = std::make_shared<FPSCamera>();
	camera->Init();
	m_objList.push_back(camera);

	// =================================================
	// カメラ（ゲーム：プレイヤー追尾）
	// =================================================
	auto tpsCamera = std::make_shared<TPSCamera>();
	tpsCamera->Init();
	m_objList.push_back(tpsCamera);

	// =================================================
	// プレイヤー
	// =================================================
	auto player = std::make_shared<Player>();
	player->Init();
	m_objList.push_back(player);

	// =================================================
	// 敵：悪霊
	// =================================================
	//for (int i = 0;i < 3;++i)
	//{
	//	Math::Vector3 pos = { (float)i,0,0 };

	//	auto enemyModel = std::make_shared<KdModelWork>();
	//	//enemyModel->SetModelData(ASSET_MGR.GetFilePath("DanceTagaku"));
	//	enemyModel->SetModelData(ASSET_MGR.GetFilePath("Player"));

	//	auto evilSpirit = std::make_shared<EvilSpirit>();
	//	evilSpirit->SetModel(enemyModel);
	//	evilSpirit->Init();
	//	evilSpirit->SetPos(pos);
	//	evilSpirit->SetTarget(player);
	//	m_objList.push_back(evilSpirit);
	//}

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
	// 「ターゲット情報」をセットする
	// =================================================
	player->SetCamera(tpsCamera);
	player->SetSword(sword);
	sword->SetPlayer(player);
	tpsCamera->SetTarget(player);
}
