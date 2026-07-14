#include "GameScene.h"
#include"../SceneManager.h"

#include "../../GameObject/Camera/FPSCamera/FPSCamera.h"

#include "../../GameObject/Character/Player/Player.h"

void GameScene::Event()
{
	
}

void GameScene::Init()
{
	auto camera = std::make_shared<FPSCamera>();
	camera->Init();
	camera->SetPos(Math::Vector3(0, 5, -10));
	m_objList.push_back(camera);

	auto player = std::make_shared<Player>();
	player->Init();
	m_objList.push_back(player);
}
