#pragma once

class ResultUI : public KdGameObject
{
public:

	enum class ResultType
	{
		eVictory,	// 勝利
		eDefeat,	// 敗北
	};

	void Init()			override;
	void Update()		override;
	void DrawSprite()	override;

	void SetResultType(ResultType type) { m_resultType = type; }

	// 画面が暗くなり切って、少し経ったか(ボタンを出してよい)
	bool IsClear() const { return m_isClear; }

private:

	// 今のアニメーションで表示する画像の番号
	int GetAnimIndex() const;

	ResultType m_resultType = ResultType::eVictory;

	// 背景
	std::shared_ptr<KdTexture>	m_spBackTex = nullptr;
	Math::Color					m_backCol = {};
	float						m_alpha = 0.0f;

	bool  m_isClear = false;
	float m_clearFrame = 0.0f;

	// 勝敗のアニメーション
	std::vector<std::shared_ptr<KdTexture>> m_spAnimTexList = {};
	float									m_animFrame = 0.0f;
};
