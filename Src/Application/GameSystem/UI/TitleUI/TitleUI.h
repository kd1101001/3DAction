#pragma once

class BaseUI;
class UIButtonManager;

class TitleUI : public KdGameObject
{
public:

	void Init()			override;
	void PreUpdate()	override;
	void Update()		override;
	void DrawSprite()	override;

	// 「開始」ボタンが押されたか
	bool IsStartRequested() const;

private:

	// UI管理用のリスト
	std::list<std::shared_ptr<BaseUI>> m_uiList = {};

	std::shared_ptr<UIButtonManager> m_spButtonManager = nullptr;
};
