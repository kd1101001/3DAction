#include "TitleScene.h"
#include "../SceneManager.h"

#include "../../GameObject/Camera/FPSCamera/FPSCamera.h"

#include "../../GameObject/Character/Player/Player.h"

#include "../../GameObject/Environment/Sky/Sky.h"

#include "../../GameSystem/UI/TitleUI/TitleUI.h"

void TitleScene::Event()
{

}

void TitleScene::Init()
{
	// =================================================
	// 空
	// =================================================
	auto sky = std::make_shared<Sky>();
	sky->Init();
	m_objList.push_back(sky);

	// =================================================
	// カメラ（エディタ用）
	// =================================================
	auto camera = std::make_shared<FPSCamera>();
	camera->Init();
	camera->SetPos(Math::Vector3(28, 1, -17));
	camera->SetAngle(Math::Vector3(-20, 30, 0));
	camera->CreateMatrix();
	m_objList.push_back(camera);

	// =================================================
	// プレイヤー
	// =================================================
	auto player = std::make_shared<Player>();
	player->Init();
	player->SetParam(Math::Vector3(28, 0, -14), Math::Vector3(0, 0, 0));
	m_objList.push_back(player);
}

void TitleScene::Enter()
{
	// =================================================
	// タイトルUI
	// =================================================
	m_spTitleUI = std::make_shared<TitleUI>();
	m_spTitleUI->Init();
	m_objList.push_back(m_spTitleUI);
}

void TitleScene::Exit()
{
	m_spTitleUI->SetExpired(true);
}