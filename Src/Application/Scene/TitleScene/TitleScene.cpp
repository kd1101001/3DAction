#include "TitleScene.h"
#include "../SceneManager.h"

#include "../../GameObject/Camera/FPSCamera/FPSCamera.h"

void TitleScene::Event()
{
	if (GetAsyncKeyState(VK_RETURN) & 0x8000)
	{
		SceneManager::Instance().SetNextScene
		(
			SceneManager::SceneType::Game
		);
	}
}

void TitleScene::Init()
{
	// =================================================
	// カメラ（エディタ用）
	// =================================================
	auto camera = std::make_shared<FPSCamera>();
	camera->Init();
	m_objList.push_back(camera);
}

void TitleScene::Enter()
{

}

void TitleScene::Exit()
{

}