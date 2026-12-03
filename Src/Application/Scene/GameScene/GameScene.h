#pragma once

#include"../BaseScene/BaseScene.h"
#include"../../GameObject/Camera/CameraMovie/CameraMovie.h"

class EnemyManager;
class Player;
class TitleUI;
class GameUI;
class ResultUI;
class TPSCamera;
class UIButtonManager;
class Sword;
class TriggerBox;
class MapObject;
class Transition;
class TorchManager;

class GameScene : public BaseScene
{
public:

	GameScene() { Init(); }
	~GameScene() {}

	void Enter() override;
	void Exit()	 override;

	// 次の Enter でメニューを飛ばすか
	void SetSkipMenu(bool isSkip) { m_isSkipMenu = isSkip; }

private:

	void Event() override;
	void Init()  override;

	// =================================================
	// Enter の部品(生成の順番は変えない)
	// =================================================
	void ResetState();
	void ResetMapEvent();
	void SetupCamera();
	void CreatePlayer(bool isMenu);
	void CreateSword();
	void CreateBossTrigger();
	void CreateTorchManager();
	void CreateEnemyManager();
	void LinkObjects();

	// =================================================
	// メニュー / 開始演出
	// =================================================
	void EnterMenu();
	void UpdateMenu();
	void StartGame();

	void StartOpeningMovie();
	void UpdateOpeningMovie();
	void PlayGameBGM();

	// =================================================
	// ボス登場: 暗転 → ボスマップへ移動 → 歩き → 顔アップ
	// =================================================
	bool IsBossIntroTrigger();
	void StartBossIntro();
	void UpdateBossIntro();
	void SetBossWalkCamera();

	void StartBossMovie();
	void UpdateBossMovie();

	// =================================================
	// マップイベント(扉など)
	// =================================================
	void UpdateMapEvent();
	bool IsMapEventTrigger() const;
	void StartMapEventMovie();
	void UpdateMapEventMovie();
	bool MoveMapEventObjects();
	std::vector<std::shared_ptr<MapObject>> GetCurrentEventObjects() const;

	// =================================================
	// Event の部品(呼ぶ順番は Event() に書いてある)
	// =================================================
	void UpdateCherryBlossom();
	bool IsPlayingMovie() const;
	void NotifyMovieState(bool isPlayMovie);
	bool UpdateMovies();	// ムービー中なら更新して true を返す

	void UpdateResultUI();
	void ShowResultUI(bool isDefeat);
	void UpdateResultButtons();
	void UpdateBossFlags();
	void UpdateGameUI();
	void LockControlForResult();

	// =================================================
	// 共通の小さな処理
	// =================================================
	void LockControlForMovie();		// ムービー中: プレイヤー操作とマウスカメラを止める
	void ReturnControlAfterMovie();	// ムービー後: カメラを戻して操作を返す
	void SetBossGateWallHit(bool isHit);

	// =================================================
	// メンバ
	// =================================================
	std::shared_ptr<EnemyManager>	m_spEnemyManager = nullptr;
	std::shared_ptr<Player>			m_spPlayer = nullptr;
	std::shared_ptr<TitleUI>		m_spTitleUI = nullptr;
	std::shared_ptr<GameUI>			m_spGameUI = nullptr;
	std::shared_ptr<ResultUI>		m_spResultUI = nullptr;
	std::shared_ptr<TPSCamera>		m_spTPSCamera = nullptr;
	std::shared_ptr<UIButtonManager>m_spButtonManager = nullptr;
	std::shared_ptr<Sword>			m_spSword = nullptr;
	std::shared_ptr<TriggerBox>		m_spBossTrigger = nullptr;
	std::shared_ptr<Transition>		m_spBossTransition = nullptr;
	std::shared_ptr<TorchManager>	m_spTorchManager = nullptr;

	std::weak_ptr<KdSoundInstance>	m_wpTitleBGM = {};
	std::weak_ptr<KdSoundInstance>	m_wpGameBGM = {};
	std::weak_ptr<KdSoundInstance>	m_wpBossBGM = {};

	std::vector<std::weak_ptr<MapObject>> m_wpMapObjects = {};

	CameraMovie m_cameraMovie = {};

	// --- メニュー / 開始演出 ---
	bool m_isMenu = false;			// メニュー状態か
	bool m_isStarting = false;		// 開始ボタン押下後、左クリックが離されるのを待っているか
	bool m_isSkipMenu = false;
	bool m_isOpeningMovie = false;	// 開始演出(ドアップ → 通常位置)中か

	// --- ボス登場 ---
	// 前半(暗転と歩き)
	enum class BossIntroPhase
	{
		None,
		FadeOut,	// 暗転して、真っ暗になるのを待つ
		Walk,		// ボスマップの入口からプレイヤーが歩く
		Hold,		// プレイヤーの後ろへ切り替えたカメラを、少し止める
	};
	BossIntroPhase m_bossIntroPhase = BossIntroPhase::None;
	float m_bossIntroTimer = 0.0f;	// Holdの経過時間(秒)

	bool m_isBossMovie = false;		// ボスの顔アップ演出中か
	bool m_isBossShown = false;		// ボス登場演出を見せたか
	bool m_isFindBoss = false;		// ボスがプレイヤーを見つけたか

	// --- マップイベント ---
	int  m_mapEventStep = 0;		// 次に起こすイベントの番号
	bool m_isMapEventMovie = false;	// イベントのムービー中か
	bool m_isMapEventRotating = false;	// 扉が回っている最中か
	bool m_isMapEventRotated = false;	// 今回の回転が終わったか
};
