#include "UIButton.h"

#include "AssetManager.h"

#include "../../main.h"

void UIButton::Init(const Math::Vector2& pos, const std::string& buttonName, UINT type)
{
	m_pos			= pos;
	m_buttonName	= buttonName;
	m_type			= type;

	if (!m_spTex)
	{
		m_spTex = std::make_shared<KdTexture>();
		m_spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("ButtonFrameTex"));
	}

	m_fontSize = 1.0f;
}

void UIButton::Update()
{
	float dt = Application::Instance().GetDeltaTime() * 60;

	Math::Vector2 mousePos =
	{
		KdInputManager::GetMousePos().x - 640,
		360 - KdInputManager::GetMousePos().y,
	};

	m_isHover = IsHover(mousePos, m_pos);

	if (m_isHover)
	{
		m_buttonSize *= 1.05f;
		m_fontSize *= 1.05f;

		if (!m_isHoverSound)
		{
			m_wpButtonSE = KdAudioManager::Instance().Play("Asset/Sound/SE/UI/Button/@ButtonHover.wav");
			if (auto se = m_wpButtonSE.lock()) { se->SetVolume(0.12); }
			m_isHoverSound = true;
		}
	}
	else
	{
		m_buttonSize *= 0.95f;
		m_fontSize *= 0.95f;

		m_isHoverSound = false;
	}

	if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
	{
		m_isProcess = false;
		if (m_isHover)
		{
			if (!m_isKey)
			{
				m_isProcess = true;
				m_wpButtonSE = KdAudioManager::Instance().Play("Asset/Sound/SE/UI/Button/@ButtonDecide.wav");
				if (auto se = m_wpButtonSE.lock()) { se->SetVolume(0.12); }
			}
		}
		m_isKey = true;
	}
	else
	{
		m_isKey = false;
	}

	m_buttonSize.x = std::clamp(m_buttonSize.x, kButtonSize.x, kHoverSize.x);
	m_buttonSize.y = std::clamp(m_buttonSize.y, kButtonSize.y, kHoverSize.y);
	m_fontSize = std::clamp(m_fontSize, kDefaultFontSize, kMaxFontSize);
}

void UIButton::DrawSprite()
{
	if (!m_spTex) return;

	// ボタンの名前をDrawFontの引数用に変換する
	const char* buttonName = m_buttonName.c_str();

	// ボタン、文字の描画
	KdShaderManager::Instance().m_spriteShader.DrawTex(m_spTex, m_pos.x, m_pos.y, m_buttonSize.x, m_buttonSize.y);
	KdShaderManager::Instance().m_spriteShader.DrawFont(m_pos, &kWhiteColor, m_fontSize, buttonName);
}

bool UIButton::IsHover(const Math::Vector2& mousePos, const Math::Vector2& buttonPos)
{
	// ボタンの範囲
	const float kButtonLeftPos	= buttonPos.x - kButtonSize.x / 2.0f;
	const float kButtonRightPos = buttonPos.x + kButtonSize.x / 2.0f;
	const float kButtonUpPos	= buttonPos.y + kButtonSize.y / 2.0f;
	const float kButtonDownPos	= buttonPos.y - kButtonSize.y / 2.0f;

	if (mousePos.x > kButtonLeftPos && mousePos.x < kButtonRightPos &&
		mousePos.y > kButtonDownPos && mousePos.y < kButtonUpPos)
	{
		return true;
	}

	return false;
}
