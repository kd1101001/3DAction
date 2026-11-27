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

	void EnterMenu();
	void StartGame();

	void StartMovie();
	void UpdateMovie();
	void PlayGameBGM();

	// ボス登場: 暗転 → ボスマップへ移動 → 歩き → 顔アップ
	void StartBossIntro();
	void UpdateBossIntro();
	void SetBossWalkCamera();

	void StartBossMovie();
	void UpdateBossMovie();

	void StartMapEventMovie();
	void UpdateMapEventMovie();
	bool MoveMapEventObjects();

	void UpdateMapEvent();
	bool IsMapEventTrigger() const;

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

	bool m_isMovie = false;		// カメラ演出中か
	bool m_isBossMovie = false;

	// ボス登場の前半(暗転と歩き)
	enum class BossIntroPhase
	{
		None,
		FadeOut,	// 暗転して、真っ暗になるのを待つ
		Walk,		// ボスマップの入口からプレイヤーが歩く
		Hold,		// プレイヤーの後ろへ切り替えたカメラを、少し止める
	};
	BossIntroPhase m_bossIntroPhase = BossIntroPhase::None;
	float m_bossIntroTimer = 0.0f;	// Holdの経過時間(秒)

	// ボスがプレイヤーを見つけたかどうかのフラグ
	bool m_isFindBoss = false;
	bool m_isBossShown = false;

	bool m_isMenu = false;			// メニュー状態か
	bool m_isStarting = false;		// 開始ボタン押下後、左クリックが離されるのを待っているか
	bool m_isSkipMenu = false;

	int  m_mapEventStep = 0;		// 次に起こすイベントの番号
	bool m_isMapEventMovie = false;	// イベントのムービー中か
	bool m_isMapEventRotating = false;	// 扉が回っている最中か
	bool m_isMapEventRotated = false;	// 今回の回転が終わったか
};
