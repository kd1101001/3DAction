#include "ResultUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../Font/GameFont/GameFont.h"

#include "../../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

void ResultUI::Init()
{
	m_knockOutNum = 0;

	m_spGameFont = std::make_shared<GameFont>();
	m_spGameFont->Init();
}

void ResultUI::PreUpdate()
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

void ResultUI::Update()
{
	for (auto& ui : m_uiList)
	{
		ui->Update();
	}

	if (!m_wpEnemyManager.expired())
	{
		m_knockOutNum = m_wpEnemyManager.lock()->GetKnockOutNum();
	}

	if (m_spGameFont)
	{
		m_spGameFont->SetKnockOutNum(m_knockOutNum);
		m_spGameFont->Update();
	}
}

void ResultUI::DrawSprite()
{
	for (auto& ui : m_uiList)
	{
		ui->DrawSprite();
	}

	if (m_spGameFont)
	{
		m_spGameFont->DrawSprite();
	}
}

void ResultUI::SetEnemyManager(const std::shared_ptr<EnemyManager>& _enemyManager)
{
	m_wpEnemyManager = _enemyManager;
}