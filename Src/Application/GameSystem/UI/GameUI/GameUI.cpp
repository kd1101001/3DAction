#include "GameUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

void GameUI::Init()
{
	m_knockOutNum = 0;
}

void GameUI::PreUpdate()
{
	auto it = m_uiList.begin();

	// 期限切れのUIはリストから削する
	while (it != m_uiList.end())
	{
		if ((*it)->IsExpired())
		{
			m_uiList.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void GameUI::Update()
{
	for (auto& ui : m_uiList)
	{
		ui->Update();
	}

	if (!m_wpEnemyManager.expired())
	{
		m_knockOutNum = m_wpEnemyManager.lock()->GetKnockOutNum();
	}
}

void GameUI::DrawSprite()
{
	for (auto& ui : m_uiList)
	{
		ui->DrawSprite();
	}

	//KdShaderManager::Instance().m_spriteShader.DrawFont(Math::Vector2(0, 0), &kWhiteColor, "敵の殲滅");
	
	KdShaderManager::Instance().m_spriteShader.DrawFont(Math::Vector2(0, -330), &kWhiteColor, " %d K.O.", m_knockOutNum);
}

void GameUI::SetEnemyManager(const std::shared_ptr<EnemyManager>& _enemyManager)
{
	m_wpEnemyManager = _enemyManager;
}