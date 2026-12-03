#include "TitleUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../Button/UIButtonManager.h"

namespace
{
	// タイトルロゴ
	constexpr const char* kTitleLogoTex = "TitleTex";
	const Math::Vector2 kTitleLogoPos = Math::Vector2(140.0f, 180.0f);

	// ボタン(画面中央が原点)
	constexpr int kButtonX = 180;
	constexpr int kStartButtonY = -100;
	constexpr int kExitButtonY = -250;
	constexpr const char* kStartLabel = "開始";
	constexpr const char* kExitLabel = "終了";
}

void TitleUI::Init()
{
	// タイトルロゴ
	auto _spTitleLogo = std::make_shared<BaseUI>();
	_spTitleLogo->Init();
	_spTitleLogo->SetAsset(kTitleLogoTex);
	_spTitleLogo->SetPos(kTitleLogoPos);
	m_uiList.push_back(_spTitleLogo);

	// ボタン
	m_spButtonManager = std::make_shared<UIButtonManager>();
	m_spButtonManager->Init();
	m_spButtonManager->AddButton({ kButtonX, kStartButtonY }, kStartLabel, ButtonID::Start);
	m_spButtonManager->AddButton({ kButtonX, kExitButtonY }, kExitLabel, ButtonID::Exit);
}

void TitleUI::PreUpdate()
{
	// 期限切れのUIはリストから削除する
	m_uiList.remove_if([](const std::shared_ptr<BaseUI>& spUI) { return spUI->IsExpired(); });
}

void TitleUI::Update()
{
	for (auto& _spUI : m_uiList)
	{
		_spUI->Update();
	}

	if (m_spButtonManager)
	{
		m_spButtonManager->Update();
	}
}

void TitleUI::DrawSprite()
{
	for (auto& _spUI : m_uiList)
	{
		_spUI->DrawSprite();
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
