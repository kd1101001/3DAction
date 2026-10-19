#include "ResultUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../../main.h"

#include "AssetManager.h"

void ResultUI::Init()
{
	// マウスを非表示
	Application::Instance().SetCursorVisible(true);

	m_spBackTex = std::make_shared<KdTexture>();
	m_spBackTex->Load(ASSET_MGR.GetFilePath("TransitionTex"));

	m_backCol = { 1,1,1,0 };
	m_alpha = 0.0f;
	m_isClear = false;
	m_clearFrame = 0;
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
	// 背景色を付ける
	{
		if (m_alpha >= kMaxAlpha)
		{
			m_alpha = kMaxAlpha;
			m_clearFrame += Application::Instance().GetDeltaTime() * 60;
		}
		else
		{
			m_alpha += 0.01f * Application::Instance().GetDeltaTime() * 60;
		}

		if (m_clearFrame > 30)
		{
			m_isClear = true;
		}

		m_backCol = { 1,1,1,m_alpha };
	}

	for (auto& ui : m_uiList)
	{
		ui->Update();
	}
}

void ResultUI::DrawSprite()
{
	KdShaderManager::Instance().m_spriteShader.DrawTex(m_spBackTex, 0, 0, 1280, 720, nullptr, &m_backCol);

	for (auto& ui : m_uiList)
	{
		ui->DrawSprite();
	}

	if (m_alpha == kMaxAlpha)
	{
		if (m_resultType == ResultType::eVictory)
		{
			KdShaderManager::Instance().m_spriteShader.DrawFont(Math::Vector2::Zero, &kYellowColor, 2.0f, "勝利");
		}
		else
		{
			KdShaderManager::Instance().m_spriteShader.DrawFont(Math::Vector2::Zero, &kDefeatColor, 2.0f, "敗北");
		}
	}
}
