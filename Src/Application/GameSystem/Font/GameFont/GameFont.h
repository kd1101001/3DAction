#pragma once

class GameFont : public KdGameObject
{
public:
	GameFont() {}
	~GameFont() {}

	void Init()			override;
	void Update()		override;
	void DrawSprite()	override;

	void SetKnockOutNum(int knockOutNum, bool isAct) { m_knockOutNum = knockOutNum;m_isAct = isAct; }

private:

	Math::Vector2 m_koPos = {};
	float m_koMoveY = 0.0f;

	float m_size = 0.0f;
	float m_sizeAdd = 0.01f;
	static constexpr float kSizeAdd = 0.1f;
	bool m_isAct = false;

	int m_knockOutNum = 0;
	bool m_isAnimation = false;

	std::shared_ptr<KdTexture> m_spWidthFrame = nullptr;
	Math::Vector2 m_widthSize = {};
};