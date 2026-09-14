#pragma once

class BaseUI;

class ResultUI : public KdGameObject
{
public:

	void Init()			override;
	void PreUpdate()	override;
	void Update()		override;
	void DrawSprite()	override;
	void SetExpired(bool isExpired) { m_isExpired = isExpired; }

	bool IsClear()const { return m_isClear; }

private:

	// UI管理用のリスト
	std::list<std::shared_ptr<BaseUI>> m_uiList = {};

	std::shared_ptr<KdTexture> m_spBackTex = nullptr;

	Math::Color m_backCol = {};
	float m_alpha = 0.0f;
	static constexpr float kMaxAlpha = 0.5f;
	bool m_isClear = false;
	float m_clearFrame = 0;
};