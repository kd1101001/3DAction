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

	// 連続ヒット数(増えた瞬間に、数字を大きくしてから戻す)
	void SetHitCount(int hitCount);

private:

	Math::Vector2 m_koPos = {};
	float m_koMoveY = 0.0f;

	float m_size = 0.0f;
	float m_sizeAdd = 0.01f;
	static constexpr float kSizeAdd = 0.1f;
	bool m_isAct = false;

	int m_knockOutNum = 0;
	bool m_isAnimation = false;

	// ヒット数
	int   m_hitCount = 0;
	float m_hitSize = 1.5f;
	static constexpr float kHitSizeBase = 1.5f;		// 通常の数字の大きさ
	static constexpr float kHitSizePop = 2.2f;		// 増えた瞬間の大きさ
	static constexpr float kHitSizeDecay = 0.05f;	// 1フレームで戻る量

	std::shared_ptr<KdTexture> m_spWidthFrame = nullptr;
	Math::Vector2 m_widthSize = {};
};