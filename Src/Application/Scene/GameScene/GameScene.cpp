#include "GameScene.h"

#include "../../GameObject/Camera/FPSCamera/FPSCamera.h"
#include "../../GameObject/Camera/TPSCamera/TPSCamera.h"

#include "../../GameObject/Character/Player/Player.h"
#include "../../GameObject/Character/Enemy/EnemyBase.h"
#include "../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

#include "../../GameObject/Weapon/Sword/Sword.h"

#include "../../Editor/MapEditor/MapEditor.h"
#include "../../Editor/MapObject/Torch/TorchManager.h"

#include "../../GameObject/Environment/Sky/Sky.h"

#include "../../GameSystem/UI/TitleUI/TitleUI.h"
#include "../../GameSystem/UI/GameUI/GameUI.h"
#include "../../GameSystem/UI/ResultUI/ResultUI.h"
#include "../../GameSystem/Button/UIButtonManager.h"

#include "../../GameSystem/Decal/DecalManager.h"

#include "../../GameSystem/SpriteEffect/SpriteEffectManager.h"
#include "../../GameObject/Environment/TriggerBox/TriggerBox.h"

#include "../../GameSystem/Transition/Transition.h"

#include "../../../Framework/Shader/ColorShapeManager.h"

#include "../../main.h"

// =====================================================
// 定数・補助関数
// =====================================================
namespace
{
	// -------------------------------------------------
	// 共通
	// -------------------------------------------------
	constexpr int   kKeyDownMask = 0x8000;			// GetAsyncKeyState: 押されている
	constexpr float kHalf = 0.5f;
	constexpr float kCameraLookDist = 10.0f;		// 向きから注視点を作るときの距離
	constexpr float kMinDirLengthSq = 0.0001f;		// これ未満の向きは「ゼロ」とみなす

	// 影の範囲の中心を、カメラの向きへずらす距離(m)。遠くの影が切れて見えるのを減らす
	constexpr float kShadowForwardShift = 60.0f;

	// -------------------------------------------------
	// BGM
	// -------------------------------------------------
	constexpr const char* kTitleBGMPath = "Asset/Sound/BGM/Title/@TitleBGM.wav";
	constexpr const char* kGameBGMPath = "Asset/Sound/BGM/Game/@GameBGM.wav";
	constexpr const char* kBossBGMPath = "Asset/Sound/BGM/Boss/@BossBGM.wav";
	constexpr float kBGMVolume = 0.1f;

	// ループ再生して、音量を揃えて返す
	std::weak_ptr<KdSoundInstance> PlayBGM(const char* path)
	{
		std::weak_ptr<KdSoundInstance> _wpBGM = KdAudioManager::Instance().Play(path, true);
		if (auto _spBGM = _wpBGM.lock()) { _spBGM->SetVolume(kBGMVolume); }
		return _wpBGM;
	}

	// -------------------------------------------------
	// 桜の花びら(カメラの周りに毎フレーム出す)
	// -------------------------------------------------
	constexpr const char* kCherryBlossomEffectName = "CherryBlossom";
	constexpr float kCherryRangeXZ = 30.0f;			// カメラからの水平のばらつき(±)
	constexpr float kCherryOffsetYMin = -2.0f;		// カメラからの高さのばらつき
	constexpr float kCherryOffsetYMax = 5.0f;
	constexpr float kCherryDirXZ = 1.0f;			// 向きの水平成分のばらつき(±)
	constexpr float kCherryDirYMin = -0.2f;			// 向きの縦成分(少し下向き = 舞い落ちる)
	constexpr float kCherryDirYMax = -0.1f;

	// -------------------------------------------------
	// プレイヤー / 刀
	// -------------------------------------------------
	const Math::Vector3 kPlayerStartPos = Math::Vector3(-70.0f, 0.0f, 50.0f);
	constexpr float kPlayerStartAngle = 180.0f;

	constexpr const char* kSwordAssetName = "Tachi";
	constexpr const char* kSwordBoneName = "J_Bip_R_Hand";
	constexpr float kSwordRotXDeg = 180.0f;
	constexpr float kSwordRotZDeg = 90.0f;
	const Math::Vector3 kSwordOffset = Math::Vector3(-0.05f, -0.02f, -0.02f);

	// 手のボーンから見た、刀の持ち位置
	Math::Matrix CreateSwordOffsetMatrix()
	{
		return Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(kSwordRotXDeg)) *
			Math::Matrix::CreateRotationZ(DirectX::XMConvertToRadians(kSwordRotZDeg)) *
			Math::Matrix::CreateTranslation(kSwordOffset);
	}

	// -------------------------------------------------
	// リザルトのボタン(画面中央が原点)
	// -------------------------------------------------
	constexpr int kResultButtonY = -200;
	constexpr int kResultButtonSideX = 200;
	constexpr const char* kToTitleLabel = "タイトル";
	constexpr const char* kRetryLabel = "再挑戦";

	// -------------------------------------------------
	// 開始演出
	// -------------------------------------------------
	// メニュー中のカメラ: プレイヤーの背中のドアップ
	const CameraMovie::Pose kCloseUpPose = { Math::Vector3(0.75f, 1.0f, -1.35f), Math::Vector3(0.0f, 180.0f, 0.0f) };

	constexpr float kMovieTime = 2.0f;				// 演出の長さ(秒)

	// -------------------------------------------------
	// ボス登場演出
	// -------------------------------------------------
	// 演出を始める範囲
	const Math::Vector3 kBossTriggerCenter = Math::Vector3(19.0f, 1.0f, 0.0f);
	const Math::Vector3 kBossTriggerExtents = Math::Vector3(2.5f, 1.0f, 10.0f);

	constexpr const char* kBossMapBlockName = "@BossGateWall";

	// ボスマップの範囲(この外の敵は、演出の暗転中に消す)  ※仮の値。マップに合わせて直す
	const Math::Vector3 kBossAreaCenter = Math::Vector3(50.0f, 0.0f, 0.0f);
	const Math::Vector3 kBossAreaExtents = Math::Vector3(30.0f, 10.0f, 30.0f);

	// 暗転中にプレイヤーを移す入口と、そこから歩いて止まる位置(Yは0固定)  ※仮の値
	const Math::Vector3 kBossEntryPos = Math::Vector3(22.0f, 0.0f, 0.0f);
	const Math::Vector3 kBossWalkGoalPos = Math::Vector3(30.0f, 0.0f, 0.0f);

	// 歩きの間のカメラ(位置固定。プレイヤーの右側面を正面にとらえ、足元を映す。画面の左から右へ走る)
	constexpr float kBossWalkCamDistRatio = 0.1f;	// 歩く距離に対する、カメラまでの距離の割合(小さいと寄る)
	constexpr float kBossWalkCamHeight = 0.3f;		// カメラの高さ(低く)
	constexpr float kBossWalkLookY = 0.6f;			// 注視点の高さ(足元)

	// 歩き終わりの切り替え後のカメラ(プレイヤーの後ろ。タイトルと同じ構図)
	constexpr float kBossStartCamBack = 1.35f;		// プレイヤーの後ろへの距離
	constexpr float kBossStartCamSide = 0.75f;		// プレイヤーの右への距離(負にすると左)
	constexpr float kBossStartCamHeight = 1.0f;		// カメラの高さ
	constexpr float kBossStartHoldTime = 1.0f;		// 切り替えたあと、顔アップへ動き出すまで止める時間(秒)

	// ボスの顔アップ
	constexpr float kBossCamDist = 0.9f;			// ボスからカメラまでの水平距離
	constexpr float kBossCamHeight = 3.8f;			// カメラの高さ(注視点より低くして、下から見る)
	constexpr float kBossLookY = 3.9f;				// 注視点(顔)の高さ
	constexpr float kBossFaceSide = 0.25f;			// 注視点を、ボスから見て右にずらす距離(右ほほ)
	constexpr float kBossCamYaw = 0.0f;				// 正面からの角度のずらし(度)
	constexpr float kBossGoTime = 2.0f;				// 行き(秒)
	constexpr float kBossHoldTime = 2.0f;			// 止まる時間(秒)
	constexpr float kBossBackTime = 1.5f;			// 帰り(秒)

	// -------------------------------------------------
	// マップイベント
	// -------------------------------------------------
	constexpr float kMapEventFrame = 120.0f;		// 回転にかけるフレーム数

	// イベント番号(IsMapEventTrigger の case と合わせる)
	constexpr int kFirstMapEventStep = 0;
	constexpr int kGateOpenMapEventStep = 1;		// 門が開く(ボスと最後のエリアの敵を出す)
	constexpr int kFirstEventWave = 1;				// 1回目のイベントが起きるウェーブ

	// 演出
	constexpr float kMapEventCamDist = 10.0f;		// 対象からカメラまでの水平距離
	constexpr float kMapEventCamHeight = 4.0f;		// カメラの高さ
	constexpr float kMapEventLookY = 2.0f;			// 注視点の高さ
	constexpr float kMapEventGoTime = 1.5f;			// 行き(秒)
	constexpr float kMapEventHoldTime = 2.5f;		// 止まる時間(秒) ※回転(120フレーム=2秒)より長くする
	constexpr float kMapEventBackTime = 1.5f;		// 帰り(秒)
	const Math::Vector3 kMapEventFallbackDir = Math::Vector3(0.0f, 0.0f, -1.0f);	// 向きが決まらないときの向き

	// -------------------------------------------------
	// GameUI
	// -------------------------------------------------
	constexpr int kSpecialAttackGuideIndex = 2;		// SetAttackCoolRate に渡す、スペシャルの番号

	// -------------------------------------------------
	// 補助関数
	// -------------------------------------------------
	// 入口から目的地へ向かう、水平の向き(長さ1)
	Math::Vector3 CalcBossWalkDir()
	{
		Math::Vector3 _dir = kBossWalkGoalPos - kBossEntryPos;
		_dir.y = 0.0f;
		_dir.Normalize();
		return _dir;
	}

	// 歩き終わりの、プレイヤーの後ろからのカメラ(タイトルと同じ構図)
	CameraMovie::WorldPose CalcBossStartPose(const Math::Vector3& playerPos)
	{
		const Math::Vector3 _walkDir = CalcBossWalkDir();
		const Math::Vector3 _playerRight = Math::Vector3::Up.Cross(_walkDir);

		CameraMovie::WorldPose _pose;
		_pose.pos = playerPos - _walkDir * kBossStartCamBack + _playerRight * kBossStartCamSide + Math::Vector3(0.0f, kBossStartCamHeight, 0.0f);
		_pose.lookAt = _pose.pos + _walkDir * kCameraLookDist;
		_pose.degAng = Math::Vector3(0.0f, DirectX::XMConvertToDegrees(atan2f(_walkDir.x, _walkDir.z)), 0.0f);
		return _pose;
	}

	// ボスの顔アップ(ボスの正面の、少し下から見上げる)
	CameraMovie::WorldPose CalcBossFacePose(const Math::Vector3& bossPos, float bossDegAngY)
	{
		// ボスの向き(Y角)から、水平の正面ベクトルと右ベクトルを作る
		const float _yaw = DirectX::XMConvertToRadians(bossDegAngY + kBossCamYaw);
		const Math::Vector3 _bossFront(sinf(_yaw), 0.0f, cosf(_yaw));
		const Math::Vector3 _bossRight(-_bossFront.z, 0.0f, _bossFront.x);	// ボスから見て右

		// 右ほほの位置を、画面の中心にする
		const Math::Vector3 _facePos = bossPos + _bossRight * kBossFaceSide + Math::Vector3(0.0f, kBossLookY, 0.0f);

		CameraMovie::WorldPose _pose;
		_pose.pos = _facePos + _bossFront * kBossCamDist;
		_pose.pos.y = bossPos.y + kBossCamHeight;	// 顔より低い位置から、見上げる
		_pose.lookAt = _facePos;
		return _pose;
	}

	// マップイベントの対象を、プレイヤーのいる側から見るカメラ
	CameraMovie::WorldPose CalcMapEventTargetPose(const Math::Vector3& center, const Math::Vector3& playerPos)
	{
		// 対象 → プレイヤーの水平方向
		Math::Vector3 _dir = playerPos - center;
		_dir.y = 0.0f;
		if (_dir.LengthSquared() < kMinDirLengthSq)
		{
			_dir = kMapEventFallbackDir;
		}
		_dir.Normalize();

		CameraMovie::WorldPose _pose;
		_pose.pos = center + _dir * kMapEventCamDist + Math::Vector3(0.0f, kMapEventCamHeight, 0.0f);
		_pose.lookAt = center + Math::Vector3(0.0f, kMapEventLookY, 0.0f);
		return _pose;
	}

	// 今のカメラの位置と向き
	CameraMovie::WorldPose CalcCurrentCameraPose(TPSCamera& camera)
	{
		CameraMovie::WorldPose _pose;
		_pose.pos = camera.GetPos();
		_pose.lookAt = _pose.pos + camera.GetMatrix().Backward() * kCameraLookDist;
		_pose.degAng = camera.GetDegAng();
		return _pose;
	}

	// 終了時の後片付け(消す指示を出して、持っている参照を手放す)
	template<class T>
	void ExpireAndReset(std::shared_ptr<T>& sp)
	{
		if (!sp) return;

		sp->SetExpired(true);
		sp = nullptr;
	}
}

// =====================================================
// 毎フレーム
// =====================================================
void GameScene::Event()
{
	ColorShapeManager::Instance().Update();

	UpdateCherryBlossom();

	if (m_isMenu)
	{
		UpdateMenu();
		return;
	}

	// ムービー中は、UIと敵にそれを伝える
	NotifyMovieState(IsPlayingMovie());

	// ムービーの更新(再生中なら、他の処理はしない)
	if (UpdateMovies()) return;

	// ボスが出現済みで、プレイヤーがトリガーの範囲に入ったら演出を始める
	if (IsBossIntroTrigger())
	{
		StartBossIntro();
		return;
	}

	UpdateResultUI();

	// マップオブジェクトのイベント処理
	UpdateMapEvent();

	UpdateResultButtons();
	UpdateBossFlags();
	UpdateGameUI();
	LockControlForResult();
}

void GameScene::UpdateCherryBlossom()
{
	// 位置: カメラの周り
	Math::Vector3 _pos = m_spTPSCamera->GetPos();
	_pos += {
		KdRandom::GetFloat(-kCherryRangeXZ, kCherryRangeXZ),
			KdRandom::GetFloat(kCherryOffsetYMin, kCherryOffsetYMax),
			KdRandom::GetFloat(-kCherryRangeXZ, kCherryRangeXZ) };

	// 向き: 少し下向き(舞い落ちる)
	const Math::Vector3 _dir = {
		KdRandom::GetFloat(-kCherryDirXZ, kCherryDirXZ),
		KdRandom::GetFloat(kCherryDirYMin, kCherryDirYMax),
		KdRandom::GetFloat(-kCherryDirXZ, kCherryDirXZ) };

	SpriteEffectManager::Instance().Play(kCherryBlossomEffectName, _pos, _dir);
}

void GameScene::UpdateMenu()
{
	if (m_spTitleUI && m_spTitleUI->IsStartRequested())
	{
		m_isStarting = true;
	}

	// 開始ボタンのクリックで攻撃が出ないよう、左クリックが離されてから開始する
	if (m_isStarting && !(GetAsyncKeyState(VK_LBUTTON) & kKeyDownMask))
	{
		StartOpeningMovie();
	}
}

// =====================================================
// ムービー全般
// =====================================================
bool GameScene::IsPlayingMovie() const
{
	return m_isOpeningMovie || m_isBossMovie || m_isMapEventMovie || m_bossIntroPhase != BossIntroPhase::None;
}

void GameScene::NotifyMovieState(bool isPlayMovie)
{
	if (m_spGameUI)
	{
		m_spGameUI->SetMovie(isPlayMovie);
	}

	// ムービー中は、敵に攻撃も移動もさせない
	if (m_spEnemyManager)
	{
		m_spEnemyManager->SetEventHold(isPlayMovie);
	}
}

bool GameScene::UpdateMovies()
{
	// 開始演出(ドアップ → 通常位置)
	if (m_isOpeningMovie)
	{
		UpdateOpeningMovie();
		return true;
	}

	// ボス登場演出の前半(暗転と歩き)
	if (m_bossIntroPhase != BossIntroPhase::None)
	{
		UpdateBossIntro();
		return true;
	}

	// ボスの顔アップ
	if (m_isBossMovie)
	{
		UpdateBossMovie();
		if (m_spGameUI)
		{
			m_spGameUI->SetBossMovie(m_isBossMovie, m_cameraMovie.IsGoing());
			m_spGameUI->SetMovieHold(m_cameraMovie.IsHolding());
		}
		return true;
	}

	// マップイベントの演出
	if (m_isMapEventMovie)
	{
		UpdateMapEventMovie();
		return true;
	}

	return false;
}

void GameScene::LockControlForMovie()
{
	m_spPlayer->SetIsTitle(true);
	m_spPlayer->StopForEvent();
	m_spTPSCamera->SetRotateByMouse(false);
}

void GameScene::ReturnControlAfterMovie()
{
	m_spTPSCamera->EndMovie();
	m_spTPSCamera->SetRotateByMouse(true);
	m_spPlayer->SetIsTitle(false);
}

void GameScene::SetBossGateWallHit(bool isHit)
{
	auto _wpGateWall = MapEditor::Instance().FindNameMapObject(kBossMapBlockName);
	if (auto _spGateWall = _wpGateWall.lock())
	{
		_spGateWall->SetHit(isHit);
	}
}

// =====================================================
// 初期化
// =====================================================
void GameScene::Init()
{
	// カメラ（エディタ用）
	auto _spFpsCamera = std::make_shared<FPSCamera>();
	_spFpsCamera->Init();
	m_objList.push_back(_spFpsCamera);

	// カメラ（ゲーム：プレイヤー追尾）
	m_spTPSCamera = std::make_shared<TPSCamera>();
	m_spTPSCamera->Init();
	m_objList.push_back(m_spTPSCamera);

	// 空
	auto _spSky = std::make_shared<Sky>();
	_spSky->Init();
	m_objList.push_back(_spSky);

	// エフェクシアのカメラの設定
	KdEffekseerManager::GetInstance().SetCamera(m_spTPSCamera->GetCamera());
}

// =====================================================
// メニュー / 開始演出
// =====================================================
void GameScene::EnterMenu()
{
	m_isMenu = true;

	KdAudioManager::Instance().StopAllSound();
	m_wpTitleBGM = PlayBGM(kTitleBGMPath);

	m_spTitleUI = std::make_shared<TitleUI>();
	m_spTitleUI->Init();
	m_objList.push_back(m_spTitleUI);

	m_spTPSCamera->SetMoviePose(kCloseUpPose.localPos, kCloseUpPose.degAng);

	// タイトルはマウスでボタンを押すので、マウスを固定しない
	m_spTPSCamera->SetMovieMouseLock(false);
}

void GameScene::StartGame()
{
	m_isMenu = false;
	m_isOpeningMovie = false;
	m_isStarting = false;

	// カメラを通常位置で固定 → プレイヤー操作 + マウスカメラ開始
	ReturnControlAfterMovie();

	// ゲームUI
	m_spGameUI = std::make_shared<GameUI>();
	m_spGameUI->Init();
	m_spGameUI->SetEnemyManager(m_spEnemyManager);
	m_objList.push_back(m_spGameUI);
}

void GameScene::StartOpeningMovie()
{
	// マウスを非表示
	Application::Instance().SetCursorVisible(false);

	// 開始演出の間は、マウスを中央に固定する
	m_spTPSCamera->SetMovieMouseLock(true);

	m_isMenu = false;
	m_isStarting = false;
	m_isOpeningMovie = true;

	ExpireAndReset(m_spTitleUI);

	PlayGameBGM();

	// ドアップ → 通常位置へ
	CameraMovie::Pose _toPose;
	_toPose.localPos = m_spTPSCamera->GetDefaultLocalPos();
	_toPose.degAng = m_spTPSCamera->GetDefaultDegAng();

	m_cameraMovie.Start(kCloseUpPose, _toPose, kMovieTime);
}

void GameScene::UpdateOpeningMovie()
{
	m_cameraMovie.Update(Application::Instance().GetDeltaTime());

	const CameraMovie::Pose& _pose = m_cameraMovie.GetPose();
	m_spTPSCamera->SetMoviePose(_pose.localPos, _pose.degAng);

	if (m_cameraMovie.IsFinished())
	{
		StartGame();
	}
}

void GameScene::PlayGameBGM()
{
	if (auto _spTitleBGM = m_wpTitleBGM.lock())
	{
		_spTitleBGM->Stop();
	}
	m_wpGameBGM = PlayBGM(kGameBGMPath);
}

// =====================================================
// ボス登場演出
// =====================================================
bool GameScene::IsBossIntroTrigger()
{
	return !m_isBossShown
		&& m_spEnemyManager && m_spEnemyManager->IsSpawnBoss()
		&& m_spBossTrigger && m_spBossTrigger->IsHit(m_spPlayer);
}

void GameScene::StartBossIntro()
{
	m_isBossShown = true;
	m_bossIntroPhase = BossIntroPhase::FadeOut;

	// 最後のエリアの敵を動けるようにする(演出中は、ムービーの待機で止まったまま)
	m_spEnemyManager->WakeFinalWave();

	// 演出中はプレイヤー操作とマウスカメラを止める
	LockControlForMovie();

	// 暗転を始める(シーンのオブジェクトとして置くので、終わると自分で消える)
	m_spBossTransition = std::make_shared<Transition>();
	m_spBossTransition->Init();
	m_objList.push_back(m_spBossTransition);
}

void GameScene::UpdateBossIntro()
{
	switch (m_bossIntroPhase)
	{
	case BossIntroPhase::FadeOut:
		// 真っ暗になるまで待つ
		if (!m_spBossTransition || !m_spBossTransition->IsSceneChange()) return;

		// 暗転中に、プレイヤーを入口へ移し、ボスマップ外の敵を消す
		m_spPlayer->WarpTo(kBossEntryPos, kBossWalkGoalPos);
		m_spEnemyManager->RemoveEnemiesOutside(kBossAreaCenter, kBossAreaExtents);
		m_spPlayer->StartScriptedWalk(kBossWalkGoalPos);

		// 明けたときにカメラが飛んで見えないよう、先に置いておく
		SetBossWalkCamera();

		m_bossIntroPhase = BossIntroPhase::Walk;
		break;

	case BossIntroPhase::Walk:
		// 着いたら、プレイヤーの後ろ(タイトルと同じ構図)へ切り替えて、少し止める
		if (!m_spPlayer->IsScriptedWalking())
		{
			const CameraMovie::WorldPose _startPose = CalcBossStartPose(m_spPlayer->GetPos());
			m_spTPSCamera->SetMovieWorld(_startPose.pos, _startPose.lookAt, _startPose.degAng);

			m_bossIntroTimer = 0.0f;
			m_bossIntroPhase = BossIntroPhase::Hold;
		}
		break;

	case BossIntroPhase::Hold:
		m_bossIntroTimer += Application::Instance().GetDeltaTime();

		// 止め終わったら、ボスの顔アップへ
		if (m_bossIntroTimer >= kBossStartHoldTime)
		{
			m_bossIntroPhase = BossIntroPhase::None;
			m_spBossTransition = nullptr;
			StartBossMovie();
		}
		break;

	default:
		break;
	}
}

void GameScene::SetBossWalkCamera()
{
	// 歩く道の真ん中を見る。向きは、画面の右が進む向きになるようにする
	const Math::Vector3 _walkDir = CalcBossWalkDir();
	const Math::Vector3 _walkCenter = (kBossEntryPos + kBossWalkGoalPos) * kHalf;
	const float _walkLength = (kBossWalkGoalPos - kBossEntryPos).Length();

	// 進む向きから見て右側(プレイヤーの右側面が見える側)にカメラを置く
	const Math::Vector3 _right = Math::Vector3::Up.Cross(_walkDir);

	const Math::Vector3 _camPos = _walkCenter + _right * (_walkLength * kBossWalkCamDistRatio) + Math::Vector3(0.0f, kBossWalkCamHeight, 0.0f);
	const Math::Vector3 _lookAt = _walkCenter + Math::Vector3(0.0f, kBossWalkLookY, 0.0f);

	m_spTPSCamera->SetMovieWorld(_camPos, _lookAt, m_spTPSCamera->GetDegAng());
}

void GameScene::StartBossMovie()
{
	m_isBossMovie = true;

	// 演出中はプレイヤー操作とマウスカメラを止める
	LockControlForMovie();

	// 開始: プレイヤーの後ろ(タイトルと同じ構図) → ボスの正面から見る位置
	const CameraMovie::WorldPose _from = CalcBossStartPose(m_spPlayer->GetPos());
	const CameraMovie::WorldPose _to = CalcBossFacePose(m_spEnemyManager->GetBossPos(), m_spEnemyManager->GetBossDegAngY());

	m_cameraMovie.StartWorld(_from, _to, kBossGoTime, kBossHoldTime, kBossBackTime);
	m_spTPSCamera->SetMovieWorld(_from.pos, _from.lookAt, _from.degAng);

	// ゲームBGM → ボスBGM
	if (auto _spGameBGM = m_wpGameBGM.lock())
	{
		_spGameBGM->Stop();
		m_wpBossBGM = PlayBGM(kBossBGMPath);
	}
}

void GameScene::UpdateBossMovie()
{
	m_cameraMovie.UpdateWorld(Application::Instance().GetDeltaTime());

	const CameraMovie::WorldPose& _pose = m_cameraMovie.GetWorldPose();
	m_spTPSCamera->SetMovieWorld(_pose.pos, _pose.lookAt, _pose.degAng);

	if (m_cameraMovie.IsFinished())
	{
		m_isBossMovie = false;
		ReturnControlAfterMovie();

		// ボスの部屋に閉じ込める
		SetBossGateWallHit(true);
	}
}

// =====================================================
// マップイベント
// =====================================================
void GameScene::UpdateMapEvent()
{
	// 条件を満たしたら、ムービーを始める
	if (!IsMapEventTrigger()) return;

	StartMapEventMovie();
}

bool GameScene::IsMapEventTrigger() const
{
	if (!m_spEnemyManager) return false;

	// イベント番号ごとの条件を書く(今は仮：ウェーブが進むたびに次の番号)
	switch (m_mapEventStep)
	{
	case kFirstMapEventStep:    return m_spEnemyManager->GetWave() >= kFirstEventWave;	// 1回目のイベント
	case kGateOpenMapEventStep: return m_spEnemyManager->IsGatekeeperDefeated();		// 2回目のイベント：門番を倒したら
	default:                    return false;											// 以降はなし
	}
}

std::vector<std::shared_ptr<MapObject>> GameScene::GetCurrentEventObjects() const
{
	std::vector<std::shared_ptr<MapObject>> _objects;

	for (auto& _wpMap : m_wpMapObjects)
	{
		auto _spMap = _wpMap.lock();
		if (!_spMap) continue;
		if (_spMap->GetEventId() != m_mapEventStep) continue;

		_objects.push_back(_spMap);
	}

	return _objects;
}

void GameScene::StartMapEventMovie()
{
	// 門が開くイベントなら、ムービーを始める前に、ボスと最後のエリアの敵を出しておく
	// (出した敵は、ボス登場演出が始まるまで動かない)
	if (m_mapEventStep == kGateOpenMapEventStep)
	{
		m_spEnemyManager->SpawnFinalWave();
	}

	// 今回のイベント番号のオブジェクトの中心を求める
	const auto _targets = GetCurrentEventObjects();

	// 対象がなければ、ムービーなしで次の番号へ
	if (_targets.empty())
	{
		++m_mapEventStep;
		return;
	}

	Math::Vector3 _center = Math::Vector3::Zero;
	for (auto& _spMap : _targets)
	{
		_center += _spMap->GetMatrix().Translation();
	}
	_center /= static_cast<float>(_targets.size());

	m_isMapEventMovie = true;
	m_isMapEventRotating = false;
	m_isMapEventRotated = false;

	// 演出中はプレイヤー操作とマウスカメラを止める
	LockControlForMovie();

	// 開始: 今のカメラ位置と向き → 対象をプレイヤー側から見る位置
	const CameraMovie::WorldPose _from = CalcCurrentCameraPose(*m_spTPSCamera);
	const CameraMovie::WorldPose _to = CalcMapEventTargetPose(_center, m_spPlayer->GetPos());

	m_cameraMovie.StartWorld(_from, _to, kMapEventGoTime, kMapEventHoldTime, kMapEventBackTime);
	m_spTPSCamera->SetMovieWorld(_from.pos, _from.lookAt, _from.degAng);
}

void GameScene::UpdateMapEventMovie()
{
	m_cameraMovie.UpdateWorld(Application::Instance().GetDeltaTime());

	const CameraMovie::WorldPose& _pose = m_cameraMovie.GetWorldPose();
	m_spTPSCamera->SetMovieWorld(_pose.pos, _pose.lookAt, _pose.degAng);

	// カメラが止まったら扉を回し始める(回り終わるまで続ける)
	if (!m_isMapEventRotated && (m_isMapEventRotating || m_cameraMovie.IsHolding()))
	{
		m_isMapEventRotating = true;

		if (MoveMapEventObjects())
		{
			m_isMapEventRotating = false;
			m_isMapEventRotated = true;
		}
	}

	// 回転が終わり、カメラも戻ったら、プレイヤーに操作を返す
	if (m_isMapEventRotated && m_cameraMovie.IsFinished())
	{
		m_isMapEventMovie = false;
		ReturnControlAfterMovie();

		++m_mapEventStep;	// 次のイベントへ
	}
}

bool GameScene::MoveMapEventObjects()
{
	bool _isFinished = true;

	for (auto& _spMap : GetCurrentEventObjects())
	{
		if (!_spMap->IsEvent(_spMap->GetMoveRotY(), kMapEventFrame))
		{
			_isFinished = false;
		}
	}

	return _isFinished;
}

// =====================================================
// リザルト / UI
// =====================================================
void GameScene::UpdateResultUI()
{
	if (m_spResultUI) return;

	const bool _isDefeated = m_spPlayer && m_spPlayer->IsDefeated();

	// 敗北：HPが0になり、跪く演出が進んだらリザルト(敗北)を出す
	if (m_spPlayer && m_spPlayer->IsDefeatFinished())
	{
		ShowResultUI(true);
		return;
	}

	// クリア：最後のウェーブまで進んだら、リザルト(クリア)を出す
	if (m_spEnemyManager && m_spEnemyManager->GetWave() == m_spEnemyManager->waveClear && !_isDefeated)
	{
		ShowResultUI(false);
	}
}

void GameScene::ShowResultUI(bool isDefeat)
{
	KdAudioManager::Instance().StopAllSound();

	m_spResultUI = std::make_shared<ResultUI>();
	if (isDefeat)
	{
		m_spResultUI->SetResultType(ResultUI::ResultType::eDefeat);
	}
	m_spResultUI->Init();
	m_objList.push_back(m_spResultUI);
}

void GameScene::UpdateResultButtons()
{
	if (!m_spResultUI || !m_spResultUI->IsClear()) return;
	if (m_spButtonManager) return;

	m_spTPSCamera->SetRotateByMouse(false);

	m_spButtonManager = std::make_shared<UIButtonManager>();
	m_spButtonManager->Init();

	// 敗北かどうか(プレイヤーが倒されている=敗北リザルト)
	const bool _isDefeat = m_spPlayer && m_spPlayer->IsDefeated();

	if (_isDefeat)
	{
		// 敗北時: タイトル + 再挑戦
		m_spButtonManager->AddButton({ -kResultButtonSideX, kResultButtonY }, kToTitleLabel, ButtonID::ToTitle);
		m_spButtonManager->AddButton({ kResultButtonSideX, kResultButtonY }, kRetryLabel, ButtonID::Retry);
	}
	else
	{
		// ボス撃破クリア時: タイトルのみ(中央に配置)
		m_spButtonManager->AddButton({ 0, kResultButtonY }, kToTitleLabel, ButtonID::ToTitle);
	}
	m_objList.push_back(m_spButtonManager);
}

void GameScene::UpdateBossFlags()
{
	if (!m_spEnemyManager) return;

	if (m_spEnemyManager->IsBossFindPlayer())
	{
		m_isFindBoss = true;
	}

	if (m_spEnemyManager->IsBossKnockDown() && m_spPlayer)
	{
		m_spPlayer->SetAttackLock(true);
	}
}

void GameScene::UpdateGameUI()
{
	if (!m_spGameUI) return;

	// リザルトが出ている間は、攻撃ボタンの案内を消す
	m_spGameUI->SetAttackGuideVisible(m_spResultUI == nullptr);

	if (m_isFindBoss)
	{
		m_spGameUI->SetFindBossFlg(true);
	}

	if (m_spEnemyManager)
	{
		m_spGameUI->SetBossHP(m_spEnemyManager->GetBossHP());
	}

	if (m_spPlayer)
	{
		m_spGameUI->SetPlayerHP(m_spPlayer->GetHP());
		m_spGameUI->SetHitCount(m_spPlayer->GetHitCount());

		for (int _n = 0; _n < static_cast<int>(ComboInput::Count); ++_n)
		{
			const ComboInput _input = static_cast<ComboInput>(_n);
			m_spGameUI->SetAttackGuide(_n, m_spPlayer->CanAttackInput(_input), m_spPlayer->IsAttackKeyDown(_input));
		}
		m_spGameUI->SetAttackCoolRate(kSpecialAttackGuideIndex, m_spPlayer->GetSpecialCoolRate());
	}
}

void GameScene::LockControlForResult()
{
	if (!m_spResultUI) return;

	// リザルト表示中はプレイヤー操作を固定
	if (m_spPlayer)
	{
		m_spPlayer->SetIsTitle(true);
	}

	// リザルトが出たら、すぐにマウスを自由にする(ボタンが出るのを待たない)
	if (m_spTPSCamera)
	{
		m_spTPSCamera->SetRotateByMouse(false);
		m_spTPSCamera->SetMovieMouseLock(false);
	}
}

// =====================================================
// シーンの出入り
// =====================================================
void GameScene::Enter()
{
	ResetState();
	ResetMapEvent();
	SetBossGateWallHit(false);

	const bool _isMenu = !m_isSkipMenu;
	m_isSkipMenu = false;

	MapEditor::Instance().RestoreBrokenObjects();

	KdShaderManager::Instance().SetShadowForwardShift(kShadowForwardShift);

	SetupCamera();
	CreatePlayer(_isMenu);
	CreateSword();
	CreateBossTrigger();
	CreateTorchManager();
	CreateEnemyManager();
	LinkObjects();

	if (_isMenu)
	{
		EnterMenu();
	}
	else
	{
		PlayGameBGM();
		StartGame();
	}
}

void GameScene::ResetState()
{
	m_isFindBoss = false;
	m_isStarting = false;

	m_isBossShown = false;
	m_isBossMovie = false;
	m_bossIntroPhase = BossIntroPhase::None;
	m_spBossTransition = nullptr;
	m_isOpeningMovie = false;
}

void GameScene::ResetMapEvent()
{
	// 前回の途中状態を元に戻して、対象を集め直す
	m_isMapEventMovie = false;
	m_isMapEventRotating = false;
	m_isMapEventRotated = false;
	m_wpMapObjects = MapEditor::Instance().FindEventMapObjects();
	m_mapEventStep = kFirstMapEventStep;

	for (auto& _wpMap : m_wpMapObjects)
	{
		if (auto _spMap = _wpMap.lock())
		{
			_spMap->ResetEvent();
		}
	}
}

void GameScene::SetupCamera()
{
	if (!m_spTPSCamera) return;

	m_spTPSCamera->Init();
	m_spTPSCamera->SetRotateByMouse(false);

	// 地面などの当たり判定対象を登録し直す
	// (コンストラクタの時点ではマップが空のため、Enterで登録する)
	m_spTPSCamera->ClearHitObject();
	for (auto& _mapObj : MapEditor::Instance().GetMapObject())
	{
		m_spTPSCamera->RegistHitObject(_mapObj);
	}
}

void GameScene::CreatePlayer(bool isMenu)
{
	// メニュー中は操作なし
	m_spPlayer = std::make_shared<Player>();
	m_spPlayer->Init();
	m_spPlayer->SetParam(kPlayerStartPos, kPlayerStartAngle, isMenu);
	m_objList.push_back(m_spPlayer);
}

void GameScene::CreateSword()
{
	m_spSword = std::make_shared<Sword>();
	m_spSword->Init();
	m_spSword->SetParam(kSwordAssetName, kSwordBoneName, CreateSwordOffsetMatrix());
	m_objList.push_back(m_spSword);
}

void GameScene::CreateBossTrigger()
{
	// ボス登場演出のトリガー範囲
	m_spBossTrigger = std::make_shared<TriggerBox>();
	m_spBossTrigger->Init();
	m_spBossTrigger->SetBox(kBossTriggerCenter, kBossTriggerExtents);
	m_objList.push_back(m_spBossTrigger);
}

void GameScene::CreateTorchManager()
{
	// 松明(カメラの近くだけ光らせる)
	m_spTorchManager = std::make_shared<TorchManager>();
	m_spTorchManager->Init();
	m_spTorchManager->SetTarget(m_spTPSCamera);
	m_objList.push_back(m_spTorchManager);
}

void GameScene::CreateEnemyManager()
{
	m_spEnemyManager = std::make_shared<EnemyManager>();
	m_spEnemyManager->SetPlayer(m_spPlayer);
	m_spEnemyManager->Init();
	m_objList.push_back(m_spEnemyManager);
}

void GameScene::LinkObjects()
{
	m_spPlayer->SetCamera(m_spTPSCamera);
	m_spPlayer->SetSword(m_spSword);
	m_spSword->SetOwner(m_spPlayer);
	m_spTPSCamera->SetTarget(m_spPlayer);
}

void GameScene::Exit()
{
	KdShaderManager::Instance().SetShadowForwardShift(0.0f);

	SpriteEffectManager::Instance().Clear();

	ExpireAndReset(m_spBossTrigger);
	ExpireAndReset(m_spTitleUI);
	m_isMenu = false;
	m_isStarting = false;

	ExpireAndReset(m_spGameUI);
	ExpireAndReset(m_spResultUI);
	ExpireAndReset(m_spTorchManager);

	if (m_spEnemyManager)
	{
		for (auto& _enemy : m_spEnemyManager->GetEnemyList())
		{
			_enemy->SetExpired(true);
		}
	}
	ExpireAndReset(m_spEnemyManager);

	ColorShapeManager::Instance().Clear();

	ExpireAndReset(m_spButtonManager);
	ExpireAndReset(m_spPlayer);
	ExpireAndReset(m_spSword);

	KdEffekseerManager::GetInstance().Reset();

	DecalManager::Instance().Clear();
}
