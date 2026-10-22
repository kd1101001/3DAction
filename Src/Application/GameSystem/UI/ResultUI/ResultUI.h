#pragma once

class BaseUI;

class ResultUI : public KdGameObject
{
public:

	enum class ResultType
	{
		eVictory,	// 勝利
		eDefeat,	// 敗北
	};

	void Init()			override;
	void PreUpdate()	override;
	void Update()		override;
	void DrawSprite()	override;

	void SetResultType(ResultType type) { m_resultType = type; }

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

	ResultType m_resultType = ResultType::eVictory;

	static constexpr Math::Color kDefeatColor = { 0.85f, 0.1f, 0.1f, 1.0f };

	// 勝敗のアニメーション
	static constexpr int   kAnimFrameNum = 16;		// 画像の枚数(00～15)
	static constexpr float kAnimFps = 15.0f;	// 1秒に進める枚数
	static constexpr int   kAnimLoopStart = 11;		// 往復する範囲の下限(上限は最後の画像)

	std::vector<std::shared_ptr<KdTexture>> m_spAnimTexList = {};
	float m_animFrame = 0.0f;

	// 今のアニメーションで表示する画像の番号
	int GetAnimIndex() const;
};