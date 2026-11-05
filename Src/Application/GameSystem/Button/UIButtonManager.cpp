#include "UIButtonManager.h"

#include "UIButton.h"

#include "../../Scene/SceneManager.h"

#include "../../main.h"

void UIButtonManager::Init()
{

}

void UIButtonManager::Update()
{
	for (auto& button : m_buttonList)
	{
		button->Update();

		if (button->IsProcess())
		{
			OnClick(button);
		}
	}
}

void UIButtonManager::DrawSprite()
{
	for (auto& button : m_buttonList)
	{
		button->DrawSprite();
	}
}

void UIButtonManager::OnClick(const std::shared_ptr<UIButton>& button)
{
	switch (button->GetType())
	{
	case ButtonID::None:
		/* 何もしない */
		break;

	case ButtonID::Start:
		/* ゲームスタート */
		m_isStartRequested = true;
		// マウスを非表示
		Application::Instance().SetCursorVisible(false);
		break;

	case ButtonID::Exit:
		/* ゲームループ終了 */
		Application::Instance().End();
		break;

	case ButtonID::ToTitle:
		/* メニューへ戻る */
		SceneManager::Instance().RetryGameScene(true);
		break;

	case ButtonID::Retry:
		/* ゲームシーンへ */
		SceneManager::Instance().RetryGameScene();
		// マウスを非表示
		Application::Instance().SetCursorVisible(false);
		break;
	}
}

void UIButtonManager::AddButton(const Math::Vector2& pos, const std::string& buttonName, UINT type)
{
	auto button = std::make_shared<UIButton>();
	button->Init(pos, buttonName, type);
	m_buttonList.push_back(button);
}