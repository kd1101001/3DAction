#include "GameScene.h"
#include"../SceneManager.h"

#include "AssetManager.h"

#include "../../GameObject/Camera/FPSCamera/FPSCamera.h"
#include "../../GameObject/Camera/TPSCamera/TPSCamera.h"

#include "../../GameObject/Character/Player/Player.h"
#include "../../GameObject/Character/Enemy/EvilSpirit/EvilSpiri.h"
#include "../../GameObject/Character/Enemy/Boss/Boss.h"
#include "../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

#include "../../GameObject/Weapon/Arrow/ArrowManager.h"

#include "../../GameObject/Weapon/Sword/Sword.h"

#include "../../Editor/MapEditor/MapEditor.h"

#include "../../GameObject/Environment/Sky/Sky.h"

#include "../../GameSystem/UI/TitleUI/TitleUI.h"
#include "../../GameSystem/UI/GameUI/GameUI.h"
#include "../../GameSystem/UI/ResultUI/ResultUI.h"
#include "../../GameSystem/Button/UIButtonManager.h"

#include "../../GameSystem/Decal/DecalManager.h"

#include "../../GameSystem/SpriteEffect/SpriteEffectManager.h"
#include "../../GameObject/Environment/TriggerBox/TriggerBox.h"

#include "../../main.h"

namespace
{
	// ボス登場演出を始める範囲
	const Math::Vector3 kBossTriggerCenter = Math::Vector3(10.0f, 1.0f, -29.0f);
	const Math::Vector3 kBossTriggerExtents = Math::Vector3(2.5f, 1.0f, 10.0f);
}

namespace
{
	// メニュー中のカメラ: プレイヤーの背中のドアップ
	const CameraMovie::Pose kCloseUpPose = { Math::Vector3(0.75f, 1.0f, -1.35f), Math::Vector3(0.0f, 180.0f, 0.0f) };

	// 演出の長さ(秒)
	constexpr float kMovieTime = 2.0f;

	// ボス登場演出
	constexpr float kBossCamDist = 0.9f;		// ボスからカメラまでの水平距離
	constexpr float kBossCamHeight = 3.7f;		// カメラの高さ(注視点より低くして、下から見る)
	constexpr float kBossLookY = 3.8f;		// 注視点(顔)の高さ
	constexpr float kBossFaceSide = 0.25f;		// 注視点を、ボスから見て右にずらす距離(右ほほ)
	constexpr float kBossCamYaw = 0.0f;		// 正面からの角度のずらし(度)
	constexpr float kBossGoTime = 2.0f;		// 行き(秒)
	constexpr float kBossHoldTime = 2.0f;		// 止まる時間(秒)
	constexpr float kBossBackTime = 1.5f;		// 帰り(秒)
}

namespace
{
	// マップイベントの回転にかけるフレーム数
	constexpr float kMapEventFrame = 120.0f;

	// マップイベントの演出
	constexpr float kMapEventCamDist = 10.0f;	// 対象からカメラまでの水平距離
	constexpr float kMapEventCamHeight = 4.0f;	// カメラの高さ
	constexpr float kMapEventLookY = 2.0f;	// 注視点の高さ
	constexpr float kMapEventGoTime = 1.5f;	// 行き(秒)
	constexpr float kMapEventHoldTime = 2.5f;	// 止まる時間(秒) ※回転(120フレーム=2秒)より長くする
	constexpr float kMapEventBackTime = 1.5f;	// 帰り(秒)
}

void GameScene::Event()
{
	// 向き＝プレイヤー側へ、少し上向き
	Math::Vector3 _cherryBlossomPos = m_spTPSCamera->GetPos();
	_cherryBlossomPos += {KdRandom::GetFloat(-30, 30), KdRandom::GetFloat(-2, 5), KdRandom::GetFloat(-30, 30)};
	Math::Vector3 _cherryBlossomDir = { KdRandom::GetFloat(-1, 1), KdRandom::GetFloat(-0.2f, -0.1f), KdRandom::GetFloat(-1, 1) };
	SpriteEffectManager::Instance().Play("CherryBlossom", _cherryBlossomPos, _cherryBlossomDir);

	static bool startFlg = false;
	if (m_isMenu)
	{
		if (m_spTitleUI && m_spTitleUI->IsStartRequested())
		{
			m_isStarting = true;
			startFlg = true;
		}

		// 開始ボタンのクリックで攻撃が出ないよう、左クリックが離されてから開始する
		if (m_isStarting && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000))
		{
			StartMovie();
		}
		return;
	}

	if (m_spGameUI)
	{
		// 何かしらのムービーが再生されているか？
		bool _isPlayMovie = m_isMovie || m_isBossMovie || m_isMapEventMovie;
		m_spGameUI->SetMovie(_isPlayMovie);
	}

	// 開始演出(ドアップ → 通常位置)
	if (m_isMovie)
	{
		UpdateMovie();
		return;
	}

	// ボス登場演出
	if (m_isBossMovie)
	{
		UpdateBossMovie();
		m_spGameUI->SetBossMovie(m_isBossMovie, m_cameraMovie.IsGoing());
		m_spGameUI->SetMovieHold(m_cameraMovie.IsHolding());
		return;
	}

	// マップイベントの演出
	if (m_isMapEventMovie)
	{
		UpdateMapEventMovie();
		return;
	}

	// ボスが出現済みで、プレイヤーがトリガーの範囲に入ったら演出を始める
	if (!m_isBossShown && m_spEnemyManager && m_spEnemyManager->IsSpawnBoss()
		&& m_spBossTrigger && m_spBossTrigger->IsHit(m_spPlayer))
	{
		StartBossMovie();
		return;
	}

	const bool isDefeated = m_spPlayer && m_spPlayer->IsDefeated();

	// 敗北：HPが0になり、跪く演出が進んだらリザルト(敗北)を出す
	if (m_spPlayer && m_spPlayer->IsDefeatFinished() && !m_spResultUI)
	{
		KdAudioManager::Instance().StopAllSound();

		m_spResultUI = std::make_shared<ResultUI>();
		m_spResultUI->SetResultType(ResultUI::ResultType::eDefeat);
		m_spResultUI->Init();
		m_objList.push_back(m_spResultUI);
	}

	if (m_spEnemyManager)
	{
		if ((m_spEnemyManager->GetWave() == m_spEnemyManager->waveClear && !isDefeated) || GetAsyncKeyState('U') & 0x8000)
		{
			if (!m_spResultUI)
			{
				KdAudioManager::Instance().StopAllSound();

				m_spResultUI = std::make_shared<ResultUI>();
				m_spResultUI->Init();
				m_objList.push_back(m_spResultUI);
			}
		}
	}

	// マップオブジェクトのイベント処理
	UpdateMapEvent();

	if (m_spResultUI)
	{
		if (m_spResultUI->IsClear())
		{
			if (!m_spButtonManager)
			{
				m_spTPSCamera->SetRotateByMouse(false);

				m_spButtonManager = std::make_shared<UIButtonManager>();
				m_spButtonManager->Init();
				// 敗北かどうか(プレイヤーが倒されている=敗北リザルト)
				const bool _isDefeat = m_spPlayer && m_spPlayer->IsDefeated();

				if (_isDefeat)
				{
					// 敗北時: タイトル + 再挑戦
					m_spButtonManager->AddButton({ -200, -200 }, "タイトル", ButtonID::ToTitle);
					m_spButtonManager->AddButton({ 200, -200 }, "再挑戦", ButtonID::Retry);
				}
				else
				{
					// ボス撃破クリア時: タイトルのみ(中央に配置)
					m_spButtonManager->AddButton({ 0, -200 }, "タイトル", ButtonID::ToTitle);
				}
				m_objList.push_back(m_spButtonManager);
			}
		}
	}

	if (m_spEnemyManager)
	{
		if (m_spEnemyManager->IsBossFindPlayer())
		{
			m_isFindBoss = true;
		}

		if (m_spEnemyManager->IsBossKnockDown() && m_spPlayer)
		{
			m_spPlayer->SetAttackLock(true);
		}
	}

	if (m_spGameUI)
	{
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
			for (int n = 0; n < (int)ComboInput::Count; ++n)
			{
				m_spGameUI->SetAttackGuide(n, m_spPlayer->CanAttackInput((ComboInput)n), m_spPlayer->IsAttackKeyDown((ComboInput)n));
			}
			m_spGameUI->SetAttackCoolRate(2, m_spPlayer->GetSpecialCoolRate());
		}
	}

	// リザルト表示中はプレイヤー操作を固定
	if (m_spResultUI && m_spPlayer)
	{
		m_spPlayer->SetIsTitle(true);
	}

	// リザルトが出たら、すぐにマウスを自由にする(ボタンが出るのを待たない)
	if (m_spResultUI && m_spTPSCamera)
	{
		m_spTPSCamera->SetRotateByMouse(false);
		m_spTPSCamera->SetMovieMouseLock(false);
	}
}

void GameScene::Init()
{
	// =================================================
	// カメラ（エディタ用）
	// =================================================
	auto camera = std::make_shared<FPSCamera>();
	camera->Init();
	m_objList.push_back(camera);

	// =================================================
	// カメラ（ゲーム：プレイヤー追尾）
	// =================================================
	m_spTPSCamera = std::make_shared<TPSCamera>();
	m_spTPSCamera->Init();
	m_objList.push_back(m_spTPSCamera);

	// =================================================
	// 空
	// =================================================
	auto sky = std::make_shared<Sky>();
	sky->Init();
	m_objList.push_back(sky);

	// =================================================
	// エフェクシアのカメラの設定
	// =================================================
	KdEffekseerManager::GetInstance().SetCamera(m_spTPSCamera->GetCamera());

}

void GameScene::EnterMenu()
{
	m_isMenu = true;

	KdAudioManager::Instance().StopAllSound();
	m_wpTitleBGM = KdAudioManager::Instance().Play("Asset/Sound/BGM/Title/@TitleBGM.wav", true);
	if (auto bgm = m_wpTitleBGM.lock()) { bgm->SetVolume(0.1f); }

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
	m_isMovie = false;
	m_isStarting = false;

	// カメラを通常位置で固定 → プレイヤー操作 + マウスカメラ開始
	m_spTPSCamera->EndMovie();
	m_spTPSCamera->SetRotateByMouse(true);
	m_spPlayer->SetIsTitle(false);

	// =================================================
	// ゲームUI
	// =================================================
	m_spGameUI = std::make_shared<GameUI>();
	m_spGameUI->Init();
	m_spGameUI->SetEnemyManager(m_spEnemyManager);
	m_objList.push_back(m_spGameUI);
}

void GameScene::StartMovie()
{
	// マウスを非表示
	Application::Instance().SetCursorVisible(false);

	// 開始演出の間は、マウスを中央に固定する
	m_spTPSCamera->SetMovieMouseLock(true);

	m_isMenu = false;
	m_isStarting = false;
	m_isMovie = true;

	if (m_spTitleUI)
	{
		m_spTitleUI->SetExpired(true);
		m_spTitleUI = nullptr;
	}

	PlayGameBGM();

	// ドアップ → 通常位置へ
	CameraMovie::Pose _toPose;
	_toPose.localPos = m_spTPSCamera->GetDefaultLocalPos();
	_toPose.degAng = m_spTPSCamera->GetDefaultDegAng();

	m_cameraMovie.Start(kCloseUpPose, _toPose, kMovieTime);
}

void GameScene::UpdateMovie()
{
	m_cameraMovie.Update(Application::Instance().GetDeltaTime());

	const CameraMovie::Pose& _pose = m_cameraMovie.GetPose();
	m_spTPSCamera->SetMoviePose(_pose.localPos, _pose.degAng);

	if (m_cameraMovie.IsFinished())
	{
		StartGame();

		// 矢を出す
		//if (m_spArrowManager)
		//{
		//	m_spArrowManager->SetPlayFlg(true);
		//}
	}
}

void GameScene::PlayGameBGM()
{
	if (auto titleBGM = m_wpTitleBGM.lock())
	{
		titleBGM->Stop();
	}
	m_wpGameBGM = KdAudioManager::Instance().Play("Asset/Sound/BGM/Game/@GameBGM.wav", true);
	if (auto bgm = m_wpGameBGM.lock()) { bgm->SetVolume(0.1f); }
}

void GameScene::StartBossMovie()
{
	m_isBossMovie = true;
	m_isBossShown = true;

	// 演出中はプレイヤー操作とマウスカメラを止める
	m_spPlayer->SetIsTitle(true);
	m_spTPSCamera->SetRotateByMouse(false);

	// 開始: 今のカメラ位置と向き
	CameraMovie::WorldPose _from;
	_from.pos = m_spTPSCamera->GetPos();
	_from.lookAt = _from.pos + m_spTPSCamera->GetMatrix().Backward() * 10.0f;
	_from.degAng = m_spTPSCamera->GetDegAng();

	// ボス側: ボスの正面から見る位置
	Math::Vector3 _bossPos = m_spEnemyManager->GetBossPos();

	// ボスの向き(Y角)から、水平の正面ベクトルと右ベクトルを作る
	const float _yaw = DirectX::XMConvertToRadians(m_spEnemyManager->GetBossDegAngY() + kBossCamYaw);
	const Math::Vector3 _bossFront(sinf(_yaw), 0.0f, cosf(_yaw));
	const Math::Vector3 _bossRight(-_bossFront.z, 0.0f, _bossFront.x);	// ボスから見て右

	// 右ほほの位置を、画面の中心にする
	const Math::Vector3 _facePos = _bossPos + _bossRight * kBossFaceSide + Math::Vector3(0.0f, kBossLookY, 0.0f);

	CameraMovie::WorldPose _to;
	_to.pos = _facePos + _bossFront * kBossCamDist;
	_to.pos.y = _bossPos.y + kBossCamHeight;	// 顔より低い位置から、見上げる
	_to.lookAt = _facePos;

	m_cameraMovie.StartWorld(_from, _to, kBossGoTime, kBossHoldTime, kBossBackTime);
	m_spTPSCamera->SetMovieWorld(_from.pos, _from.lookAt, _from.degAng);

	if (m_spPlayer)
	{
		m_spPlayer->StopForEvent();
	}

	if (auto gameBGM = m_wpGameBGM.lock())
	{
		gameBGM->Stop();
		m_wpResultBGM = KdAudioManager::Instance().Play("Asset/Sound/BGM/Boss/@BossBGM.wav", true);
		if (auto bgm = m_wpResultBGM.lock()) { bgm->SetVolume(0.1f); }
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
		m_spTPSCamera->EndMovie();
		m_spTPSCamera->SetRotateByMouse(true);
		m_spPlayer->SetIsTitle(false);
	}
}

void GameScene::StartMapEventMovie()
{
	// 今回のイベント番号のオブジェクトの中心を求める
	Math::Vector3 _center = Math::Vector3::Zero;
	int _targetNum = 0;

	for (auto& _wpMap : m_wpMapObjects)
	{
		auto _spMap = _wpMap.lock();
		if (!_spMap) continue;
		if (_spMap->GetEventId() != m_mapEventStep) continue;

		_center += _spMap->GetMatrix().Translation();
		++_targetNum;
	}

	// 対象がなければ、ムービーなしで次の番号へ
	if (_targetNum == 0)
	{
		++m_mapEventStep;
		return;
	}
	_center /= static_cast<float>(_targetNum);

	m_isMapEventMovie = true;
	m_isMapEventRotating = false;
	m_isMapEventRotated = false;

	// 演出中はプレイヤー操作とマウスカメラを止める
	m_spPlayer->SetIsTitle(true);
	m_spPlayer->StopForEvent();
	m_spTPSCamera->SetRotateByMouse(false);

	// 開始: 今のカメラ位置と向き
	CameraMovie::WorldPose _from;
	_from.pos = m_spTPSCamera->GetPos();
	_from.lookAt = _from.pos + m_spTPSCamera->GetMatrix().Backward() * 10.0f;
	_from.degAng = m_spTPSCamera->GetDegAng();

	// 対象側: プレイヤーのいる側から見る(対象 → プレイヤーの水平方向)
	Math::Vector3 _dir = m_spPlayer->GetPos() - _center;
	_dir.y = 0.0f;
	if (_dir.LengthSquared() < 0.0001f)
	{
		_dir = Math::Vector3(0.0f, 0.0f, -1.0f);
	}
	_dir.Normalize();

	CameraMovie::WorldPose _to;
	_to.pos = _center + _dir * kMapEventCamDist + Math::Vector3(0.0f, kMapEventCamHeight, 0.0f);
	_to.lookAt = _center + Math::Vector3(0.0f, kMapEventLookY, 0.0f);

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
		m_spTPSCamera->EndMovie();
		m_spTPSCamera->SetRotateByMouse(true);
		m_spPlayer->SetIsTitle(false);

		++m_mapEventStep;	// 次のイベントへ
	}
}

bool GameScene::MoveMapEventObjects()
{
	bool _isFinished = true;

	for (auto& _wpMap : m_wpMapObjects)
	{
		auto _spMap = _wpMap.lock();
		if (!_spMap) continue;
		if (_spMap->GetEventId() != m_mapEventStep) continue;

		if (!_spMap->IsEvent(_spMap->GetMoveRotY(), kMapEventFrame))
		{
			_isFinished = false;
		}
	}

	return _isFinished;
}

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
	case 0:  return m_spEnemyManager->GetWave() >= 1;	// 1回目のイベント
	case 1:  return m_spEnemyManager->GetWave() >= 2;	// 2回目のイベント
	default: return false;								// 以降はなし
	}

}

void GameScene::Enter()
{
	m_isFindBoss = false;
	m_isStarting = false;

	m_isBossShown = false;
	m_isBossMovie = false;
	m_isMovie = false;

	// マップイベントの準備：前回の途中状態を元に戻して、対象を集め直す
	m_isMapEvent = false;
	m_isMapEventMovie = false;
	m_isMapEventRotating = false;
	m_isMapEventRotated = false;
	m_wpMapObjects = MapEditor::Instance().FindEventMapObjects();
	m_mapEventStep = 0;

	for (auto& _wpMap : m_wpMapObjects)
	{
		if (auto _spMap = _wpMap.lock())
		{
			_spMap->ResetEvent();
		}
	}

	const bool isMenu = !m_isSkipMenu;
	m_isSkipMenu = false;

	if (m_spTPSCamera)
	{
		m_spTPSCamera->Init();
		m_spTPSCamera->SetRotateByMouse(false);

		// =================================================
		// 地面などの当たり判定対象を登録し直す
		// (コンストラクタの時点ではマップが空のため、Enterで登録する)
		// =================================================
		m_spTPSCamera->ClearHitObject();
		for (auto& mapObj : MapEditor::Instance().GetMapObject())
		{
			m_spTPSCamera->RegistHitObject(mapObj);
		}
	}

	if (m_spArrowManager)
	{
		m_spArrowManager->SetPlayFlg(false);
	}

	// =================================================
	// プレイヤー(メニュー中は操作なし)
	// =================================================
	m_spPlayer = std::make_shared<Player>();
	m_spPlayer->Init();
	m_spPlayer->SetParam(Math::Vector3(-70, 0, 50), 180, isMenu);
	m_objList.push_back(m_spPlayer);

	// =================================================
	// 刀
	// =================================================
	Math::Matrix mSwordOffsetWorld =
		Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(180.0f)) *
		Math::Matrix::CreateRotationZ(DirectX::XMConvertToRadians(90.0f)) *
		Math::Matrix::CreateTranslation(-0.05f, -0.02f, -0.02f);

	m_spSword = std::make_shared<Sword>();
	m_spSword->Init();
	m_spSword->SetParam("Tachi", "J_Bip_R_Hand", mSwordOffsetWorld);
	m_objList.push_back(m_spSword);

	// =================================================
	// ボス登場演出のトリガー範囲
	// =================================================
	m_spBossTrigger = std::make_shared<TriggerBox>();
	m_spBossTrigger->Init();
	m_spBossTrigger->SetBox(kBossTriggerCenter, kBossTriggerExtents);
	m_objList.push_back(m_spBossTrigger);

	// =================================================
	// 敵
	// =================================================
	m_spEnemyManager = std::make_shared<EnemyManager>();
	m_spEnemyManager->SetPlayer(m_spPlayer);
	m_spEnemyManager->Init();
	m_objList.push_back(m_spEnemyManager);

	// =================================================
	// 矢
	// =================================================
	m_spArrowManager = std::make_shared<ArrowManager>();
	m_spArrowManager->Init();
	m_spArrowManager->SetPlayer(m_spPlayer);
	m_objList.push_back(m_spArrowManager);

	// =================================================
	// 各オブジェクトの設定
	// =================================================
	m_spPlayer->SetCamera(m_spTPSCamera);
	m_spPlayer->SetSword(m_spSword);
	m_spSword->SetOwner(m_spPlayer);
	m_spTPSCamera->SetTarget(m_spPlayer);

	if (isMenu)
	{
		EnterMenu();
	}
	else
	{
		PlayGameBGM();
		StartGame();
	}
}

void GameScene::Exit()
{
	SpriteEffectManager::Instance().Clear();

	if (m_spBossTrigger)
	{
		m_spBossTrigger->SetExpired(true);
		m_spBossTrigger = nullptr;
	}

	if (m_spTitleUI)
	{
		m_spTitleUI->SetExpired(true);
		m_spTitleUI = nullptr;
	}
	m_isMenu = false;
	m_isStarting = false;

	if (m_spGameUI)
	{
		m_spGameUI->SetExpired(true);
		m_spGameUI = nullptr;
	}

	if (m_spResultUI)
	{
		m_spResultUI->SetExpired(true);
		m_spResultUI = nullptr;
	}

	if (m_spEnemyManager)
	{
		for (auto& enemy : m_spEnemyManager->GetEnemyList())
		{
			enemy->SetExpired(true);
		}

		m_spEnemyManager->SetExpired(true);
		m_spEnemyManager = nullptr;
	}

	if (m_spArrowManager)
	{
		m_spArrowManager->Clear();
		m_spArrowManager->SetExpired(true);
		m_spArrowManager = nullptr;
	}

	if (m_spButtonManager)
	{
		m_spButtonManager->SetExpired(true);
		m_spButtonManager = nullptr;
	}

	if (m_spPlayer)
	{
		m_spPlayer->SetExpired(true);
		m_spPlayer = nullptr;
	}

	if (m_spSword)
	{
		m_spSword->SetExpired(true);
		m_spSword = nullptr;
	}

	KdEffekseerManager::GetInstance().Reset();

	DecalManager::Instance().Clear();
}
