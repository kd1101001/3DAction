#include "SceneManager.h"

#include "BaseScene/BaseScene.h"
#include "GameScene/GameScene.h"

#include "../GameSystem/Transition/Transition.h"

void SceneManager::Init()
{
	//シーンの登録
	m_sceneMap = {
		{SceneType::Game,std::make_shared<GameScene>()}
	};

	// 現在のシーンを設定(Enter は Start で行う)
	m_currentScene = m_sceneMap[m_currentSceneType];
}

void SceneManager::PreUpdate()
{
	if (m_spTransition)
	{
		if (m_spTransition->IsSceneChange())
		{
			if (m_isRetryPending)
			{
				m_currentScene->Exit();
				std::static_pointer_cast<GameScene>(m_currentScene)->SetSkipMenu(!m_isRetryToMenu);
				m_currentScene->Enter();
				m_isRetryPending = false;
			}
		}

		if (m_spTransition->IsExpired())
		{
			m_spTransition = nullptr;
		}
	}

	// シーン切替
	if (m_currentSceneType != m_nextSceneType)
	{
		if (!m_spTransition)
		{
			m_spTransition = std::make_shared<Transition>();
			m_spTransition->Init();
		}
	}

	m_currentScene->PreUpdate();
}

void SceneManager::Update()
{
	m_currentScene->Update();

	if (m_spTransition)
	{
		m_spTransition->Update();
	}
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

	if (m_spTransition)
	{
		m_spTransition->DrawSprite();
	}
}

void SceneManager::DrawDebug()
{
	m_currentScene->DrawDebug();
}

void SceneManager::RetryGameScene(bool toMenu)
{
	if (m_currentSceneType != SceneType::Game) return;
	if (m_spTransition) return;

	m_isRetryToMenu = toMenu;
	m_spTransition = std::make_shared<Transition>();
	m_spTransition->Init();
	m_isRetryPending = true;
}

void SceneManager::Start()
{
	m_currentScene->Enter();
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
