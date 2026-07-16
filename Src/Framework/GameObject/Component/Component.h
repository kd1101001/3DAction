#pragma once

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// KdGameObjectに後付けできる、機能単位の部品の基底クラス
// ----- ----- ----- ----- ----- ----- ----- ----- ----- -----
// 継承先で必要なライフサイクル関数だけをオーバーライドして使う
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
class Component
{
public:
	Component() {}
	virtual ~Component() {}

	// 有効/無効
	bool IsExpired() const { return m_isExpired; }
	void SetExpired(bool _isExpired) { m_isExpired = _isExpired; }

	//====================================================
	// ライフサイクル(必要なものだけオーバーライドする)
	//====================================================
	virtual void Init() {}

	virtual void PreUpdate() {}
	virtual void Update() {}
	virtual void PostUpdate() {}

	virtual void PreDraw() {}
	virtual void DrawLit() {}
	virtual void DrawUnLit() {}
	virtual void DrawEffect() {}
	virtual void DrawBright() {}
	virtual void DrawSprite() {}
	virtual void DrawDebug() {}

protected:

	bool m_isExpired = false;
};