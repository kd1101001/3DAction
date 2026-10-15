#pragma once

class GameFont : public KdGameObject
{
public:
	GameFont() {}
	~GameFont() {}

	void Init()			override;
	void Update()		override;
	void DrawSprite()	override;

	void SetKnockOutNum(const int _knockOutNum) { m_knockOutNum = _knockOutNum; }

private:

	Math::Vector2 m_koPos = {};
	float m_koMoveY = 0.0f;
	int m_knockOutNum = 0;
	int m_koCnt = 0;
	int m_prevKoCnt = 0;
	bool m_isAnimation = false;

	std::shared_ptr<KdTexture> m_spWidthFrame = nullptr;
	Math::Vector2 m_widthSize = {};
};