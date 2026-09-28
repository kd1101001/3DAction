#include "GameUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../Font/GameFont/GameFont.h"

#include "../../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

#include "AssetManager.h"

void GameUI::Init()
{
	m_knockOutNum = 0;

	m_spGameFont = std::make_shared<GameFont>();
	m_spGameFont->Init();

	ASSET_MGR.LoadJson("EnemyData", m_enemyJson);
	m_bossHP = m_enemyJson["Boss"]["HP"];

	auto playerHPFrame = std::make_shared<BaseUI>();
	playerHPFrame->Init();
	playerHPFrame->SetAsset("PlayerHitPointFrameTex");
	playerHPFrame->SetPos(Math::Vector2(-460, -300));
	Math::Vector2 size = playerHPFrame->GetSize() * 0.8f;
	playerHPFrame->SetSize(size);
	m_uiList.push_back(playerHPFrame);

	m_spPlayerHP = std::make_shared<BaseUI>();
	m_spPlayerHP->Init();
	m_spPlayerHP->SetAsset("PlayerHitPointTex");
	size = m_spPlayerHP->GetSize() * 0.8f;
	m_spPlayerHP->SetSize(size);
	m_spPlayerHP->SetPivot(Math::Vector2(0.0f, 0.5f));
	m_spPlayerHP->SetPos(Math::Vector2(-460 - size.x / 2.0f, -300));
	m_uiList.push_back(m_spPlayerHP);

	m_isCreateBossUI = false;
	CreateBossHP();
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

	if (m_isFindBoss)
	{
		if (!m_isCreateBossUI)
		{
			CreateBossHP();
		}

		if (m_spBossHP)
		{
			float width = m_bossHPSize.x * ((float)m_bossHP / m_enemyJson["Boss"]["HP"]);
			m_spBossHP->SetSize(Math::Vector2(width, m_bossHPSize.y));
		}
	}

	// ボスのHPが０以下なら
	if (m_bossHP <= 0)
	{
		if (m_spBossHP)
		{
			m_spBossHP->SetExpired(true);
			m_spBossHP = nullptr;
		}
		if (m_spBossHPFrame)
		{
			m_spBossHPFrame->SetExpired(true);
			m_spBossHPFrame = nullptr;
		}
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

void GameUI::CreateBossHP()
{
	m_spBossHPFrame = std::make_shared<BaseUI>();
	m_spBossHPFrame->Init();
	m_spBossHPFrame->SetAsset("BossHitPointFrameTex");
	m_spBossHPFrame->SetPos(Math::Vector2(0, 330));
	Math::Vector2 size = m_spBossHPFrame->GetSize() * 0.8f;
	m_spBossHPFrame->SetSize(size);
	m_uiList.push_back(m_spBossHPFrame);

	m_spBossHP = std::make_shared<BaseUI>();
	m_spBossHP->Init();
	m_spBossHP->SetAsset("BossHitPointTex");
	m_bossHPSize = m_spBossHP->GetSize() * 0.8f;
	m_spBossHP->SetSize(m_bossHPSize);
	m_spBossHP->SetPivot(Math::Vector2(0.0f, 0.5f));
	m_spBossHP->SetPos(Math::Vector2(-m_bossHPSize.x / 2.0f, 330));
	m_uiList.push_back(m_spBossHP);

	m_isCreateBossUI = true;
}
