#pragma once

class ComboUI
{
public:

	enum class ConditionType
	{
		eReady,		// 準備完了
		eCoolTime,	// クールタイム
	};

	enum class UIGroup
	{
		eAttack,		// 通常攻撃
		eSkill,			// スキル
		eFlurry,		// 乱撃
		eSpecial1,		// 必殺技１
		eSpecial2,		// 必殺技２
		eCount,
	};

	enum UIType
	{
		eNone,			// 設定しない
		eIcon,			// アイコン
		eLabel,			// 攻撃ラベル
		eKey,			// キー
	};

	enum GuideType
	{
		ePlateGuide,
		ePipGuide,
		eArrowGuide,
		eKeyGuide,
		eGuideCount
	};

	struct UIData
	{
		std::vector<std::weak_ptr<KdTexture>>	wpTex			= {};
		Math::Vector2							pos				= Math::Vector2::Zero;
		ConditionType							conditionType	= ConditionType::eReady;
		UINT									uiType			= eNone;
		UINT									texNum			= 0;
		UINT									slotNum			= 0;   // 同じ種類の中の番号(Pipの何個目か、キーの何個目か)
		float									coolRatio		= 0.0f;		// クールタイムの残り割合(1.0 = 使った直後)
	};

	ComboUI() {}
	~ComboUI() {}

	void Init();
	void Update();
	void DrawSprite();

	void SetCoolRatio(UIGroup group, float ratio);

	void SetComboGuide(bool isActive, int maxCnt, int doneCnt, int nextKey0, int nextKey1);

private:

	void CreateComboUI(UIGroup group);
	void CreateComboList(UIGroup group);

	std::array<std::vector<UIData>, static_cast<size_t>(UIGroup::eCount)> m_uiGroups;
	std::array<std::vector<UIData>, static_cast<size_t>(UIGroup::eCount)> m_uiGuides;

	std::vector<UIData>& GetGroup(UIGroup group)
	{
		return m_uiGroups[static_cast<size_t>(group)];
	}

	std::vector<UIData>& GetGuide(UIGroup group)
	{
		return m_uiGuides[static_cast<size_t>(group)];
	}

	nlohmann::json m_uiJson = {};

	// コンボガイド
	bool  m_isGuideActive = false;
	float m_guideAlpha = 0.0f;
	int   m_guideMax = 0;
	int   m_guideDone = 0;
	int   m_guideNextKey[2] = { -1, -1 };

	void DrawGuideTex(const std::weak_ptr<KdTexture>& wpTex, const Math::Vector2& pos, float alpha);
};