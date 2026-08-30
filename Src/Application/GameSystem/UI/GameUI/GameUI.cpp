#include "GameUI.h"

#include "../BaseUI/BaseUI.h"

void GameUI::Init()
{}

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
}

void GameUI::DrawSprite()
{
	for (auto& ui : m_uiList)
	{
		ui->DrawSprite();
	}

	//KdShaderManager::Instance().m_spriteShader.DrawFont(Math::Vector2(0, 0), &kWhiteColor, "敵の殲滅");
	KdShaderManager::Instance().m_spriteShader.DrawFont(Math::Vector2(0, -320), &kWhiteColor, "000 K.O.");
}
