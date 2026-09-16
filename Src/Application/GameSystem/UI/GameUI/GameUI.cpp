#include "GameUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../Font/GameFont/GameFont.h"

#include "../../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

void GameUI::Init()
{
	m_knockOutNum = 0;

	m_spGameFont = std::make_shared<GameFont>();
	m_spGameFont->Init();

	auto frame = std::make_shared<BaseUI>();
	frame->SetAsset("GaugeFrame");
	frame->SetSize({ 350,150 });
	frame->SetPos({ -450,-280 });
	m_uiList.push_back(frame);

	auto hitPoint = std::make_shared<BaseUI>();
	hitPoint->SetAsset("GaugeHitPoint");
	hitPoint->SetSize({ 350,150 });
	hitPoint->SetPos({ -450,-280 });
	m_uiList.push_back(hitPoint);

	auto skill = std::make_shared<BaseUI>();
	skill->SetAsset("GaugeSkill");
	skill->SetSize({ 350,150 });
	skill->SetPos({ -450,-280 });
	m_uiList.push_back(skill);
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

	if (m_spGameFont)
	{
		m_spGameFont->SetKnockOutNum(m_knockOutNum);
		m_spGameFont->Update();
	}
}

void GameUI::DrawSprite()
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

void GameUI::SetEnemyManager(const std::shared_ptr<EnemyManager>& _enemyManager)
{
	m_wpEnemyManager = _enemyManager;
}