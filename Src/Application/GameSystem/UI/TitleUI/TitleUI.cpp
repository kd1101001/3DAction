#include "TitleUI.h"

#include "../BaseUI/BaseUI.h"

void TitleUI::Init()
{
	// ===============================
	// タイトルロゴ
	// ===============================
	auto titleLogo = std::make_shared<BaseUI>();
	titleLogo->SetAsset("TitleTex");
	titleLogo->SetPos(Math::Vector2(30, -15));
	m_uiList.push_back(titleLogo);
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
}

void TitleUI::DrawSprite()
{
	for (auto& ui : m_uiList)
	{
		ui->DrawSprite();
	}
}