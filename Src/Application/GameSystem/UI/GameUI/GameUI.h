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

	void SetEnemyManager(const std::shared_ptr<EnemyManager>& enemyManager);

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

	void SetBossMovie(bool isMovie, bool isGo) { m_isBossMovie = isMovie;m_isGo = isGo; }
	void SetMovieHold(bool isHold) { m_isHold = isHold; }

	void SetMovie(bool isPlayMovie) { m_isPlayMovie = isPlayMovie; }

private:

	void Release();

	void CreateBossHP();

	// UI管理用のリスト
	std::list<std::shared_ptr<BaseUI>> m_uiList = {};

	std::shared_ptr<GameFont>m_spGameFont = nullptr;

	std::shared_ptr<BaseUI> m_spBossHP = nullptr;
	std::shared_ptr<BaseUI> m_spBossHPFrame = nullptr;
	std::shared_ptr<BaseUI> m_spPlayerHP = nullptr;

	std::weak_ptr<KdTexture> m_wpBossNameTex = {};

	std::weak_ptr<EnemyManager> m_wpEnemyManager = {};

	std::weak_ptr<KdTexture> m_wpLetterBox[2] = {};
	float m_letterAlpha = 0.0f;
	bool m_isBossMovie = false;
	bool m_isGo = false;

	std::weak_ptr<KdTexture> m_wpBossMovieNameTex = {};
	float m_bossMovieNameAlpha = 0.0f;
	bool m_isHold = false;

	nlohmann::json m_enemyJson;

	int m_knockOutNum = 0;
	int m_prevKnockOutNum = 0;
	bool m_isChangeKnockOut = false;

	// ボスが出現しているか
	bool m_isFindBoss = false;

	bool m_isCreateBossUI = false;

	int m_bossHP = 0;

	Math::Vector2 m_bossHPSize = {};

	int m_playerHP = 0;
	int m_playerHPMax = 0;
	Math::Vector2 m_playerHPSize = {};

	// 何かしらのムービーが再生されているか
	bool m_isPlayMovie = false;

	// ボスのゲージ下の名前
	bool m_isBossName = false;
};