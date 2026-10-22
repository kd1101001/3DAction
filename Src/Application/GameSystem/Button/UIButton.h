#pragma once

class UIButton
{
public:
	UIButton() {}
	~UIButton() {}

	void Init(const Math::Vector2& pos, const std::string& buttonName, UINT type);
	void Update();
	void DrawSprite();

	void SetType(UINT type) { m_type = type; }
	UINT GetType()const { return m_type; }

	bool IsProcess()const { return m_isProcess; }

private:

	bool IsHover(const Math::Vector2& mousePos, const Math::Vector2& buttonPos);

	// ボタンサイズ
	static constexpr Math::Vector2 kHoverSize = { 420,120 };
	static constexpr Math::Vector2 kButtonSize = { 360,100 };

	Math::Vector2 m_buttonSize = kButtonSize;

	// 座標
	Math::Vector2				m_pos	= Math::Vector2::Zero;

	// 画像ポインタ変数
	std::shared_ptr<KdTexture>	m_spTex = nullptr;

	// サウンドのデータを保持
	std::weak_ptr<KdSoundInstance> m_wpButtonSE = {};

	// ボタンの名前
	std::string m_buttonName = "";

	// ボタンの種類
	UINT m_type = 0;

	// 文字のサイズ
	float m_fontSize = 1.0f;
	static constexpr float kDefaultFontSize = 1.0f;
	static constexpr float kMaxFontSize = 1.25f;

	// 
	bool m_isProcess = false;

	bool m_isKey = false;

	bool m_isHover = false;

	bool m_isHoverSound = false;
};