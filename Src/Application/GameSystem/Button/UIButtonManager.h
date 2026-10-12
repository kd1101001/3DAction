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

};