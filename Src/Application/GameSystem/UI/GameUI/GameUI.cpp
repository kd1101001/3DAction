#include "GameUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../Font/GameFont/GameFont.h"

#include "../../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

#include "../../../main.h"

void GameUI::Init()
{
	m_knockOutNum = 0;

	m_spGameFont = std::make_shared<GameFont>();
	m_spGameFont->Init();

	ASSET_MGR.LoadJson("EnemyData", m_enemyJson);
	m_bossHP = m_enemyJson["Boss"]["HP"];

	nlohmann::json playerJson;
	ASSET_MGR.LoadJson("PlayerData", playerJson);
	m_playerHPMax = playerJson["HP"];
	m_playerHP = m_playerHPMax;

	auto playerHPFrame = std::make_shared<BaseUI>();
	playerHPFrame->Init();
	playerHPFrame->SetAsset("PlayerHitPointFrameTex");
	playerHPFrame->SetPos(Math::Vector2(-460, -300));
	Math::Vector2 size = playerHPFrame->GetSize() * 0.8f;
	playerHPFrame->SetSize(size);
	m_uiList.push_back(playerHPFrame);

	m_spPlayerHP = std::make_shared<BaseUI>();
	m_spPlayerHP->Init();
	m_spPlayerHP->SetAsset("PlayerHitPointTex");
	m_playerHPSize = m_spPlayerHP->GetSize() * 0.8f;
	m_spPlayerHP->SetSize(m_playerHPSize);
	m_spPlayerHP->SetPivot(Math::Vector2(0.0f, 0.5f));
	m_spPlayerHP->SetPos(Math::Vector2(-460 - m_playerHPSize.x / 2.0f, -300));
	m_uiList.push_back(m_spPlayerHP);

	for (int i = 0;i < 2;++i)
	{
		i == 0 ?
			m_wpLetterBox[0] = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("LetterBoxTopTex")) :
			m_wpLetterBox[1] = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("LetterBoxBottomTex"));
	}

	// ゲージ下
	m_wpBossNameTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("BossNameTex"));
	// ムービー用のボスの名前
	m_wpBossMovieNameTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("BossMovieNameTex"));

	m_isCreateBossUI = false;
	m_isBossName = false;
}

void GameUI::PreUpdate()
{
	auto it = m_uiList.begin();

	// 期限切れのUIはリストから削する
	while (it != m_uiList.end())
	{
		if ((*it)->IsExpired())
		{
			it = m_uiList.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void GameUI::Update()
{
	const float dt = Application::Instance().GetDeltaFrame();

	for (auto& ui : m_uiList)
	{
		ui->Update();
	}

	if (auto enemyManager = m_wpEnemyManager.lock())
	{
		m_knockOutNum = enemyManager->GetKnockOutNum();
		if (m_prevKnockOutNum != m_knockOutNum)
		{
			m_prevKnockOutNum = m_knockOutNum;
			m_isChangeKnockOut = true;
		}
	}

	if (m_spGameFont)
	{
		if (m_isChangeKnockOut)
		{
			m_spGameFont->SetKnockOutNum(m_knockOutNum, true);
			m_isChangeKnockOut = false;
		}
		m_spGameFont->Update();
	}

	// レターボックスのアルファ値
	if (m_isBossMovie)
	{
		m_isGo ?
			m_letterAlpha += 0.02f * dt :
			m_letterAlpha -= 0.02f * dt;

		m_letterAlpha = std::clamp(m_letterAlpha, 0.0f, 1.0f);

		m_isHold ?
			m_bossMovieNameAlpha += 0.1f * dt :
			m_bossMovieNameAlpha -= 0.05f * dt;

		m_bossMovieNameAlpha = std::clamp(m_bossMovieNameAlpha, 0.0f, 1.0f);
	}

	// プレイヤーHP
	if (m_spPlayerHP && m_playerHPMax > 0)
	{
		float ratio = (float)m_playerHP / 100.0f;
		ratio = std::clamp(ratio, 0.0f, 1.0f);

		// 表示サイズは、今まで通り比率で縮める
		Math::Vector2 displaySize = { m_playerHPSize.x * ratio, m_playerHPSize.y };
		m_spPlayerHP->SetSize(displaySize);

		// 切り取り範囲も、同じ比率でテクスチャの左側だけを指定する
		Math::Rectangle srcRect;
		srcRect.x = 0;
		srcRect.y = 0;
		srcRect.width = (long)(m_playerHPSize.x * ratio);
		srcRect.height = static_cast<long>(m_spPlayerHP->GetSize().y);
		m_spPlayerHP->SetRectangle(srcRect);
	}

	if (m_isFindBoss)
	{
		if (!m_isCreateBossUI)
		{
			CreateBossHP();
		}

		if (m_spBossHP)
		{
			float ratio = (float)m_bossHP / (float)m_enemyJson["Boss"]["HP"];
			ratio = std::clamp(ratio, 0.0f, 1.0f);

			// 表示サイズは、今まで通り比率で縮める
			Math::Vector2 displaySize = { m_bossHPSize.x * ratio, m_bossHPSize.y };
			m_spBossHP->SetSize(displaySize);

			// 切り取り範囲も、同じ比率でテクスチャの左側だけを指定する
			Math::Rectangle srcRect;
			srcRect.x = 0;
			srcRect.y = 0;
			srcRect.width = (long)(m_bossHPSize.x * ratio);
			srcRect.height = static_cast<long>(m_spBossHP->GetSize().y);
			m_spBossHP->SetRectangle(srcRect);
		}
	}
}

void GameUI::DrawSprite()
{
	if (!m_isPlayMovie)
	{
		for (auto& ui : m_uiList)
		{
			ui->DrawSprite();
		}

		if (m_spGameFont)
		{
			m_spGameFont->DrawSprite();
		}
	}

	// ゲージ下のボスの名前
	if (m_isBossName)
	{
		if (auto _spTex = m_wpBossNameTex.lock())
		{
			KdShaderManager::Instance().m_spriteShader.DrawTex(_spTex, 0, 300);
		}
	}

	if (m_isBossMovie)
	{
		Math::Color col = { 1,1,1,m_letterAlpha };

		for (int i = 0;i < 2;++i)
		{
			if (auto _letterBoxTex = m_wpLetterBox[i].lock())
			{
				float y;
				i == 0 ?
					y = 360 - _letterBoxTex->GetHeight() / 2.0f :
					y = -360 + _letterBoxTex->GetHeight() / 2.0f;

				KdShaderManager::Instance().m_spriteShader.DrawTex(_letterBoxTex, 0, static_cast<int>(y), nullptr, &col);
			}
		}
	}

	if (m_isHold)
	{
		Math::Color col = { 1,1,1,m_bossMovieNameAlpha };
		if (auto _bossNameTex = m_wpBossMovieNameTex.lock())
		{
			KdShaderManager::Instance().m_spriteShader.DrawTex(_bossNameTex, 350, 0, nullptr, &col);
		}
	}
}

void GameUI::SetAttackGuideVisible(bool isVisible)
{
	if (m_spGameFont)
	{
		m_spGameFont->SetAttackGuideVisible(isVisible);
	}
}

void GameUI::SetHitCount(int hitCount)
{
	if (m_spGameFont)
	{
		m_spGameFont->SetHitCount(hitCount);
	}
}

void GameUI::SetAttackGuide(int index, bool canInput, bool isDown)
{
	if (m_spGameFont)
	{
		m_spGameFont->SetAttackGuide(index, canInput, isDown);
	}
}

void GameUI::SetAttackCoolRate(int index, float rate)
{
	if (m_spGameFont)
	{
		m_spGameFont->SetAttackCoolRate(index, rate);
	}
}

void GameUI::SetEnemyManager(const std::shared_ptr<EnemyManager>& enemyManager)
{
	if (!enemyManager) return;

	m_wpEnemyManager = enemyManager;
}

void GameUI::Release()
{
	if (m_spBossHP)
	{
		m_spBossHP->SetExpired(true);
		m_spBossHP = nullptr;
	}

	if (m_spBossHPFrame)
	{
		m_spBossHPFrame->SetExpired(true);
		m_spBossHPFrame = nullptr;
	}
}

void GameUI::CreateBossHP()
{
	m_spBossHPFrame = std::make_shared<BaseUI>();
	m_spBossHPFrame->Init();
	m_spBossHPFrame->SetAsset("BossHitPointFrameTex");
	m_spBossHPFrame->SetPos(Math::Vector2(0, 330));
	Math::Vector2 size = m_spBossHPFrame->GetSize() * 0.8f;
	m_spBossHPFrame->SetSize(size);
	m_uiList.push_back(m_spBossHPFrame);

	m_spBossHP = std::make_shared<BaseUI>();
	m_spBossHP->Init();
	m_spBossHP->SetAsset("BossHitPointTex");
	m_bossHPSize = m_spBossHP->GetSize() * 0.8f;
	m_spBossHP->SetSize(m_bossHPSize);
	m_spBossHP->SetPivot(Math::Vector2(0.0f, 0.5f));
	m_spBossHP->SetPos(Math::Vector2(-m_bossHPSize.x / 2.0f, 330));
	m_uiList.push_back(m_spBossHP);

	m_isCreateBossUI = true;
	m_isBossName = true;
}
