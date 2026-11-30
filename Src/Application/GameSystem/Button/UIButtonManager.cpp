#include "UIButtonManager.h"

#include "UIButton.h"

#include "../../Scene/SceneManager.h"

#include "../../../Framework/Input/Controller/Controller.h"

#include "../../main.h"

void UIButtonManager::Init()
{
	m_spPadATex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("PadATex"));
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

	DrawPadHint();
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

void UIButtonManager::DrawPadHint()
{
	// パッドで操作しているときだけ出す
	if (m_buttonList.empty() || !m_spPadATex) return;
	if (!Controller::Instance().IsPadActive()) return;

	KdShaderManager::Instance().m_spriteShader.DrawTex(
		m_spPadATex, static_cast<int>(kHintIconX), static_cast<int>(kHintY),
		static_cast<int>(kHintIconSize), static_cast<int>(kHintIconSize));

	const Math::Vector2 _textPos = { kHintTextX, kHintY };
	KdShaderManager::Instance().m_spriteShader.DrawFont(_textPos, &kWhiteColor, kHintFontSize, "%s", kHintText);
}
