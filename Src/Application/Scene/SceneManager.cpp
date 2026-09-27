#include "SceneManager.h"

#include "BaseScene/BaseScene.h"
#include "TitleScene/TitleScene.h"
#include "GameScene/GameScene.h"

#include "../GameSystem/Transition/Transition.h"

void SceneManager::Init()
{
	//シーンの登録
	m_sceneMap = {
		{SceneType::Title,std::make_shared<TitleScene>()},
		{SceneType::Game,std::make_shared<GameScene>()}
	};

	// 開始シーンに切り替え
	ChangeScene();
}

void SceneManager::PreUpdate()
{
	if (m_spTransition)
	{
		if (m_spTransition->IsSceneChange())
		{
			if (m_isRetryPending)
			{
				// リトライ
				m_currentScene->Exit();
				m_currentScene->Enter();
				m_isRetryPending = false;
			}
			else if (m_currentSceneType != m_nextSceneType)
			{
				ChangeScene();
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

void SceneManager::RetryGameScene()
{
	if (m_currentSceneType != SceneType::Game) return;
	if (m_spTransition) return;		// 既に遷移演出中なら二重に開始しない

	m_spTransition = std::make_shared<Transition>();
	m_spTransition->Init();
	m_isRetryPending = true;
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

void SceneManager::ChangeScene()
{
	//次のシーンを作成し、現在のシーンにする
	//現在のシーンの後始末
	if (m_currentScene)m_currentScene->Exit();

	//シーンの変更＆初期化
	m_currentScene = m_sceneMap[m_nextSceneType];
	m_currentScene->Enter();

	m_currentSceneType = m_nextSceneType;
}
