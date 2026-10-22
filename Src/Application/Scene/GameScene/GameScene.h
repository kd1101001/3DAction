#pragma once

#include"../BaseScene/BaseScene.h"
#include"../../GameObject/Camera/CameraMovie/CameraMovie.h"

class EnemyManager;
class Player;
class TitleUI;
class GameUI;
class ResultUI;
class TPSCamera;
class ArrowManager;
class UIButtonManager;
class Sword;
class TriggerBox;
class MapObject;

class GameScene : public BaseScene
{
public :

	GameScene()  { Init(); }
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

	void StartBossMovie();
	void UpdateBossMovie();

	void StartMapEventMovie();
	void UpdateMapEventMovie();
	bool MoveMapEventObjects();

	void UpdateMapEvent();
	bool IsMapEventTrigger() const;

	bool m_isMapEvent = false;	// マップイベントが始まったか

	std::shared_ptr<EnemyManager>	m_spEnemyManager = nullptr;
	std::shared_ptr<Player>			m_spPlayer = nullptr;
	std::shared_ptr<TitleUI>		m_spTitleUI = nullptr;
	std::shared_ptr<GameUI>			m_spGameUI = nullptr;
	std::shared_ptr<ResultUI>		m_spResultUI = nullptr;
	std::shared_ptr<TPSCamera>		m_spTPSCamera = nullptr;
	std::shared_ptr<ArrowManager>	m_spArrowManager = nullptr;
	std::shared_ptr<UIButtonManager>m_spButtonManager = nullptr;
	std::shared_ptr<Sword>			m_spSword = nullptr;
	std::shared_ptr<TriggerBox>		m_spBossTrigger = nullptr;

	std::weak_ptr<KdSoundInstance>	m_wpTitleBGM = {};
	std::weak_ptr<KdSoundInstance>	m_wpGameBGM = {};
	std::weak_ptr<KdSoundInstance>	m_wpResultBGM = {};

	std::vector<std::weak_ptr<MapObject>> m_wpMapObjects = {};

	CameraMovie m_cameraMovie = {};

	bool m_isMovie = false;		// カメラ演出中か
	bool m_isBossMovie = false;

	// ボスがプレイヤーを見つけたかどうかのフラグ
	bool m_isFindBoss = false;
	bool m_isBossShown = false;

	bool m_isMenu = false;			// メニュー状態か
	bool m_isStarting = false;		// 開始ボタン押下後、左クリックが離されるのを待っているか
	bool m_isSkipMenu = false;

	// リザルト表示時にプレイヤーを止める処理を済ませたか
	bool m_isResultStopped = false;

	int  m_mapEventStep = 0;		// 次に起こすイベントの番号
	bool m_isMapEventMovie = false;	// イベントのムービー中か
	bool m_isMapEventRotating = false;	// 扉が回っている最中か
	bool m_isMapEventRotated = false;	// 今回の回転が終わったか
};
