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

	struct UIData
	{
		std::vector<std::weak_ptr<KdTexture>>	wpTex			= {};
		Math::Vector2							pos				= Math::Vector2::Zero;
		ConditionType							conditionType	= ConditionType::eReady;
		UIType									uiType			= eNone;
		UINT									texNum			= 0;
		float									coolRatio		= 0.0f;		// クールタイムの残り割合(1.0 = 使った直後)
	};

	ComboUI() {}
	~ComboUI() {}

	void Init();
	void Update();
	void DrawSprite();

	void SetCoolRatio(UIGroup group, float ratio);

private:

	void CreateComboUI(UIGroup group);

	std::array<std::vector<UIData>, static_cast<size_t>(UIGroup::eCount)> m_uiGroups;

	std::vector<UIData>& GetGroup(UIGroup group)
	{
		return m_uiGroups[static_cast<size_t>(group)];
	}

	nlohmann::json m_uiJson = {};

};