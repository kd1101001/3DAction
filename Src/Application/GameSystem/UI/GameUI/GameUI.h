#pragma once

class BaseUI;
class GameFont;
class EnemyManager;

class GameUI : public KdGameObject
{
public:

	GameUI() {}
	~GameUI() override { Release(); }

	void Init()			override;
	void PreUpdate()	override;
	void Update()		override;
	void DrawSprite()	override;

	void SetEnemyManager(const std::shared_ptr<EnemyManager>& spEnemyManager);

	// ボスが出現しているか(HPゲージを出す)
	void SetFindBossFlg(bool isFindBoss) { m_isFindBoss = isFindBoss; }

	void SetBossHP(int hp) { m_bossHP = hp; }
	void SetPlayerHP(int hp) { m_playerHP = hp; }

	// 攻撃ボタンの案内を出すか
	void SetAttackGuideVisible(bool isVisible);

	// 連続ヒット数
	void SetHitCount(int hitCount);

	// 攻撃ボタンの案内(index: 0=弱 1=強 2=必殺)
	void SetAttackGuide(int index, bool canInput, bool isDown);

	// 攻撃ボタンのクールタイムの残り(1=使った直後 0=使える)
	void SetAttackCoolRate(int index, float rate);

	// ボスの顔アップ演出(isGo: カメラが寄っている最中か)
	void SetBossMovie(bool isMovie, bool isGo) { m_isBossMovie = isMovie; m_isGo = isGo; }
	void SetMovieHold(bool isHold) { m_isHold = isHold; }

	// 何かしらのムービーが再生されているか(再生中は通常のUIを隠す)
	void SetMovie(bool isPlayMovie) { m_isPlayMovie = isPlayMovie; }

private:

	// HPゲージ(枠 + 中身)
	struct Gauge
	{
		std::shared_ptr<BaseUI> spFrame = nullptr;
		std::shared_ptr<BaseUI> spBar = nullptr;
		Math::Vector2 barSize = {};		// 満タンのときの、中身のサイズ
	};

	void Release();

	// ゲージ
	void CreateGauge(Gauge& gauge, const std::string& frameTexName, const std::string& barTexName, const Math::Vector2& centerPos);
	void CreateBossGauge();
	void UpdateGauge(const Gauge& gauge, float ratio);
	void ExpireGauge(Gauge& gauge);
	bool IsBossGaugeCreated() const { return m_bossGauge.spBar != nullptr; }

	// 更新
	void UpdateKnockOut();
	void UpdateLetterBox();
	void UpdateGauges();

	// 描画
	void DrawLetterBox();
	void DrawBossMovieName();

	// UI管理用のリスト
	std::list<std::shared_ptr<BaseUI>> m_uiList = {};

	std::shared_ptr<GameFont> m_spGameFont = nullptr;

	std::weak_ptr<EnemyManager> m_wpEnemyManager = {};

	// --- HP ---
	Gauge m_playerGauge = {};
	Gauge m_bossGauge = {};

	int m_playerHP = 0;
	int m_playerHPMax = 0;
	int m_bossHP = 0;
	int m_bossHPMax = 0;

	bool m_isFindBoss = false;		// ボスが出現しているか

	// --- 撃破数 ---
	int  m_knockOutNum = 0;
	int  m_prevKnockOutNum = 0;
	bool m_isChangeKnockOut = false;

	// --- ボスの名前 ---
	std::weak_ptr<KdTexture> m_wpBossNameTex = {};			// ゲージの下
	std::weak_ptr<KdTexture> m_wpBossMovieNameTex = {};		// ムービー用
	float m_bossMovieNameAlpha = 0.0f;

	// --- ボス登場ムービー ---
	std::weak_ptr<KdTexture> m_wpLetterBoxTop = {};
	std::weak_ptr<KdTexture> m_wpLetterBoxBottom = {};
	float m_letterAlpha = 0.0f;
	bool m_isBossMovie = false;		// ボス登場ムービー中か
	bool m_isGo = false;			// カメラが寄っている最中か
	bool m_isHold = false;			// カメラが止まっているか

	bool m_isPlayMovie = false;		// 何かしらのムービーが再生されているか
};
