#pragma once

class UIButton;
class GameScene;

enum ButtonID
{
	None,
	Start,
	Exit,
	ToTitle,
	Retry,
	Option,
};

class UIButtonManager : public KdGameObject
{
public:
	UIButtonManager() {}
	~UIButtonManager() {}

	void Init()			override;
	void Update()		override;
	void DrawSprite()	override;

	void OnClick(const std::shared_ptr<UIButton>& button);

	void AddButton(const Math::Vector2& pos, const std::string& buttonName, UINT type);

	// 開始ボタンが押されたか
	bool IsStartRequested() const { return m_isStartRequested; }

private:

	// ボタンのリスト
	std::list<std::shared_ptr<UIButton>> m_buttonList;

	bool m_isStartRequested = false;

	// パッドで操作しているときのヒント(画面右下に「Aボタンの画像 + 決定」)
	void DrawPadHint();

	static constexpr float kHintIconSize = 64.0f;		// Aボタン画像の大きさ(縦横)
	static constexpr float kHintIconX = 480.0f;			// 画像の中心X(画面中央が原点)
	static constexpr float kHintTextX = 570.0f;			// 「決定」の中心X
	static constexpr float kHintY = -304.0f;			// 画像と文字のY(画面の下の端から少し上)
	static constexpr float kHintFontSize = 0.6f;		// 「決定」の文字の大きさ
	static constexpr const char* kHintText = "決定";

	std::shared_ptr<KdTexture> m_spPadATex = nullptr;

};