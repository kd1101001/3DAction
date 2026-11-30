#pragma once

class GameFont : public KdGameObject
{
public:
	GameFont() {}
	~GameFont() {}

	void Init()			override;
	void Update()		override;
	void DrawSprite()	override;

	// 攻撃ボタンの案内を出すか(リザルトでは消す)
	void SetAttackGuideVisible(bool isVisible) { m_isAttackGuideVisible = isVisible; }

	void SetKnockOutNum(int knockOutNum, bool isAct) { m_knockOutNum = knockOutNum;m_isAct = isAct; }

	// 連続ヒット数(増えた瞬間に、数字を大きくしてから戻す)
	void SetHitCount(int hitCount);

	// 攻撃ボタンの案内(index: 0=弱 1=強 2=必殺)
	//   canInput … 今押すと、次の技へつながるか(つながるボタンだけ明るく出す)
	//   isDown   … 今そのボタンを押しているか(押した瞬間に、少し大きくする)
	void SetAttackGuide(int index, bool canInput, bool isDown);

	// クールタイムの残り(index: 0=弱 1=強 2=必殺)。1=使った直後 0=使える。暗い部分が上から減っていく
	void SetAttackCoolRate(int index, float rate);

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

	// 攻撃ボタンの案内
	static constexpr int kButtonNum = 3;
	bool  m_isAttackGuideVisible = true;
	bool  m_isButtonEnable[kButtonNum] = {};
	bool  m_isButtonDown[kButtonNum] = {};
	float m_buttonCoolRate[kButtonNum] = {};	// クールタイムの残りの割合(0〜1)
	float m_buttonSize[kButtonNum] = { 1.0f, 1.0f, 1.0f };
	static constexpr float kButtonSizeBase = 1.0f;	// 通常の大きさ(倍率)
	static constexpr float kButtonSizePop = 1.2f;	// 押した瞬間の大きさ(倍率)
	static constexpr float kButtonSizeDecay = 0.03f;	// 1フレームで戻る量
	// ボタン画像の表示倍率(画像の元のサイズに掛ける)
	static constexpr float kButtonScale = 1.0f;
	// 3つのボタンの中心の位置(画面中央が原点)。左から 弱・強・必殺を横に並べる。画面の右下
	static constexpr float kButtonPosX[kButtonNum] = { 400.0f, 480.0f, 560.0f };
	static constexpr float kButtonPosY = -300.0f;
	// HIT数の位置(画面右の真ん中あたり)
	static constexpr float kHitPosX = 550.0f;
	static constexpr float kHitPosY = 0.0f;
	// 入力表示(マウス・Fキー)の位置。アイコン中心からのずれ(右下)
	static constexpr float kBadgeOffsetX = 22.0f;
	static constexpr float kBadgeOffsetY = -22.0f;
	// 押せないときのアイコンの色(暗くする)
	static constexpr float kIconDimRate = 0.35f;

	// アイコン画像(斬撃の絵)。読み込めなかったときは文字で出す
	std::shared_ptr<KdTexture> m_spButtonIconTex[kButtonNum] = {};
	// クールタイム中にかぶせる黒い画像(アイコンと同じ大きさ)。無いボタンは nullptr
	std::shared_ptr<KdTexture> m_spButtonCoolTex[kButtonNum] = {};
	// 入力表示の画像(0=押せる 1=押せない)
	std::shared_ptr<KdTexture> m_spButtonBadgeTex[kButtonNum][2] = {};

	// パッドのボタン画像(0=弱=X 1=強=Y 2=必殺=A)。パッドには押せる/押せないの2枚が無いので、押せないときは色で暗くする
	std::shared_ptr<KdTexture> m_spPadBadgeTex[kButtonNum] = {};

	std::shared_ptr<KdTexture> m_spWidthFrame = nullptr;
	Math::Vector2 m_widthSize = {};
};