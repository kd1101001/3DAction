#include "TitleUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../Button/UIButtonManager.h"

void TitleUI::Init()
{
	// ===============================
	// タイトルロゴ
	// ===============================
	auto titleLogo = std::make_shared<BaseUI>();
	titleLogo->SetAsset("TitleTex");
	titleLogo->SetPos(Math::Vector2(140, 180));
	//titleLogo->SetSize({ 900,600 });
	m_uiList.push_back(titleLogo);

	// ===============================
	// タイトルロゴ
	// ===============================
	m_spButtonManager = std::make_shared<UIButtonManager>();
	m_spButtonManager->Init();
	m_spButtonManager->AddButton({ 180,-100 }, "開始", ButtonID::Start);
	m_spButtonManager->AddButton({ 180,-250 }, "終了", ButtonID::Exit);
}

void TitleUI::PreUpdate()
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

void TitleUI::Update()
{
	for (auto& ui : m_uiList)
	{
		ui->Update();
	}

	if (m_spButtonManager)
	{
		m_spButtonManager->Update();
	}
}

void TitleUI::DrawSprite()
{
	for (auto& ui : m_uiList)
	{
		ui->DrawSprite();
	}

	if (m_spButtonManager)
	{
		m_spButtonManager->DrawSprite();
	}
}

bool TitleUI::IsStartRequested() const
{
	return m_spButtonManager && m_spButtonManager->IsStartRequested();
}
