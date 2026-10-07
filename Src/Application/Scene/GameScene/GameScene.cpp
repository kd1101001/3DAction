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

#include "../../GameSystem/UI/GameUI/GameUI.h"
#include "../../GameSystem/UI/ResultUI/ResultUI.h"
#include "../../GameSystem/Button/UIButtonManager.h"

#include "../../GameSystem/Decal/DecalManager.h"

#include "../../GameSystem/SpriteEffect/SpriteEffectManager.h"

void GameScene::Event()
{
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

	if (m_spResultUI)
	{
		if (m_spResultUI->IsClear())
		{
			if (!m_spButtonManager)
			{
				m_spTPSCamera->SetRotateByMouse(false);

				m_spButtonManager = std::make_shared<UIButtonManager>();
				m_spButtonManager->Init();
				m_spButtonManager->AddButton({ -200,-200 }, "タイトル", ButtonID::ToTitle);
				m_spButtonManager->AddButton({ 200,-200 }, "再挑戦", ButtonID::Retry);
				m_objList.push_back(m_spButtonManager);
			}
		}
	}

	if (m_spEnemyManager)
	{
		if (m_spEnemyManager->IsStopGameBGM())
		{
			m_isFindBoss = true;

			if (!m_wpGameBGM.expired())
			{
				m_wpGameBGM.lock()->Stop();
			}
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
		}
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

	// =================================================
	// 「ターゲット情報」をセットする
	// =================================================
	for (auto& mapObj : MapEditor::Instance().GetMapObject())
	{
		m_spTPSCamera->RegistHitObject(mapObj);
	}
}

void GameScene::Enter()
{
	m_isFindBoss = false;

	KdAudioManager::Instance().StopAllSound();
	m_wpGameBGM = KdAudioManager::Instance().Play("Asset/Sound/BGM/Game/@GameBGM.wav", true);

	if (m_spTPSCamera)
	{
		m_spTPSCamera->Init();
		m_spTPSCamera->SetRotateByMouse(true);
	}

	if (m_spGameUI)
	{
		m_spGameUI->Init();
	}

	// =================================================
	// プレイヤー
	// =================================================
	m_spPlayer = std::make_shared<Player>();
	m_spPlayer->Init();
	m_spPlayer->SetParam(Math::Vector3(-70, 0, 50), 90, false);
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
	// 矢管理クラスの生成
	// =================================================
	m_spArrowManager = std::make_shared<ArrowManager>();
	m_spArrowManager->Init();
	m_spArrowManager->SetPlayer(m_spPlayer);
	m_objList.push_back(m_spArrowManager);

	// =================================================
	// 敵：悪霊
	// =================================================
	m_spEnemyManager = std::make_shared<EnemyManager>();
	m_spEnemyManager->SetPlayer(m_spPlayer);
	m_spEnemyManager->Init();
	m_objList.push_back(m_spEnemyManager);

	// =================================================
	// ゲームシーンUI
	// =================================================
	m_spGameUI = std::make_shared<GameUI>();
	m_spGameUI->Init();
	m_objList.push_back(m_spGameUI);

	// =================================================
	// 「ターゲット情報」をセットする
	// =================================================
	m_spGameUI->SetEnemyManager(m_spEnemyManager);
	m_spPlayer->SetCamera(m_spTPSCamera);
	m_spPlayer->SetSword(m_spSword);
	m_spSword->SetOwner(m_spPlayer);
	m_spTPSCamera->SetTarget(m_spPlayer);
}

void GameScene::Exit()
{
	SpriteEffectManager::Instance().Clear();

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
