#include "SceneManager.h"

#include "BaseScene/BaseScene.h"
#include "TitleScene/TitleScene.h"
#include "GameScene/GameScene.h"

void SceneManager::PreUpdate()
{
	// シーン切替
	if (m_currentSceneType != m_nextSceneType)
	{
		ChangeScene(m_nextSceneType);
	}

	m_currentScene->PreUpdate();
}

void SceneManager::Update()
{
	m_currentScene->Update();
}

void SceneManager::PostUpdate()
{
	m_currentScene->PostUpdate();
}

void SceneManager::PreDraw()
{
	m_currentScene->PreDraw();
}

void SceneManager::Draw()
{
	m_currentScene->Draw();
}

void SceneManager::DrawSprite()
{
	m_currentScene->DrawSprite();
}

void SceneManager::DrawDebug()
{
	m_currentScene->DrawDebug();
}

const std::list<std::shared_ptr<KdGameObject>>& SceneManager::GetObjList()
{
	return m_currentScene->GetObjList();
}

void SceneManager::AddObject(const std::shared_ptr<KdGameObject>& _obj)
{
	m_currentScene->AddObject(_obj);
}

const std::vector<std::shared_ptr<KdGameObject>>& SceneManager::GetGroundObjList()
{
	return m_currentScene->GetGroundObjList();
}

const std::vector<std::shared_ptr<KdGameObject>>& SceneManager::GetBumpObjList()
{
	return m_currentScene->GetBumpObjList();
}

const std::vector<std::shared_ptr<KdGameObject>>& SceneManager::GetDamageObjList()
{
	return m_currentScene->GetDamageObjList();
}

void SceneManager::GetNearbyBumpObjList(const Math::Vector3& pos, std::vector<std::weak_ptr<KdGameObject>>& outList)
{
	m_currentScene->GetNearbyBumpObjList(pos, outList);
}

void SceneManager::ChangeScene(SceneType _sceneType)
{
	// 次のシーンを作成し、現在のシーンにする
	switch (_sceneType)
	{
	case SceneType::Title:
		m_currentScene = std::make_shared<TitleScene>();
		break;
	case SceneType::Game:
		m_currentScene = std::make_shared<GameScene>();
		break;
	}

	// 現在のシーン情報を更新
	m_currentSceneType = _sceneType;
}
