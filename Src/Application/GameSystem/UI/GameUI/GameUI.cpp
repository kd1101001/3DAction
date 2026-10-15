#include "GameUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../Font/GameFont/GameFont.h"

#include "../../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

#include "../Combo/ComboUI.h"

#include "AssetManager.h"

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

	m_wpBossNameTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("BossNameTex"));

	m_spCombo = std::make_shared<ComboUI>();
	m_spCombo->Init();

	m_isCreateBossUI = false;
}

void GameUI::PreUpdate()
{
	auto it = m_uiList.begin();

	// 期限切れのUIはリストから削する
	while (it != m_uiList.end())
	{
		if ((*it)->IsExpired())
		{
			m_uiList.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void GameUI::Update()
{
	const float dt = Application::Instance().GetDeltaTime() * 60;

	for (auto& ui : m_uiList)
	{
		ui->Update();
	}

	if (m_spHitDamageTex)
	{
		m_hitDamageAlpha -= 0.01f * dt;
		m_hitDamageAlpha = std::clamp(m_hitDamageAlpha, 0.0f, 1.0f);

		if (m_hitDamageAlpha <= 0.0f)
		{
			m_spHitDamageTex = nullptr;
		}
	}

	if (!m_wpEnemyManager.expired())
	{
		m_knockOutNum = m_wpEnemyManager.lock()->GetKnockOutNum();
	}

	if (m_spGameFont)
	{
		m_spGameFont->SetKnockOutNum(m_knockOutNum);
		m_spGameFont->Update();
	}

	if (m_spCombo)
	{
		m_spCombo->Update();
	}

	// レターボックスのアルファ値
	if (m_isBossMovie)
	{
		m_isGo ?
			m_letterAlpha += 0.02f * dt :
			m_letterAlpha -= 0.02f * dt;

		m_letterAlpha = std::clamp(m_letterAlpha, 0.0f, 1.0f);

		m_isHold?
			m_bossNameAlpha += 0.1f * dt :
			m_bossNameAlpha -= 0.05f * dt;

		m_bossNameAlpha = std::clamp(m_bossNameAlpha, 0.0f, 1.0f);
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
		srcRect.height = m_spPlayerHP->GetSize().y;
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
			srcRect.height = m_spBossHP->GetSize().y;
			m_spBossHP->SetRectangle(srcRect);
		}
	}
}

void GameUI::DrawSprite()
{
	if (m_spHitDamageTex)
	{
		Math::Color col = { 1,1,1,m_hitDamageAlpha };
		KdShaderManager::Instance().m_spriteShader.DrawTex(m_spHitDamageTex, 0, 0, nullptr, &col);
	}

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

		if (m_spCombo)
		{
			m_spCombo->DrawSprite();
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
					y =  360 - _letterBoxTex->GetHeight() / 2.0f :
					y = -360 + _letterBoxTex->GetHeight() / 2.0f;

				KdShaderManager::Instance().m_spriteShader.DrawTex(_letterBoxTex, 0, y, nullptr, &col);
			}
		}
	}

	if (m_isHold)
	{
		Math::Color col = { 1,1,1,m_bossNameAlpha };
		if (auto _bossNameTex = m_wpBossNameTex.lock())
		{
			KdShaderManager::Instance().m_spriteShader.DrawTex(_bossNameTex, 350, 0, nullptr, &col);
		}
	}
}

void GameUI::SetEnemyManager(const std::shared_ptr<EnemyManager>& enemyManager)
{
	if (!enemyManager) return;

	m_wpEnemyManager = enemyManager;
}

void GameUI::SetSkillCoolRatio(float ratio)
{
	if (m_spCombo) m_spCombo->SetCoolRatio(ComboUI::UIGroup::eSkill, ratio);
}

void GameUI::SetFlurryCoolRatio(float ratio)
{
	if (m_spCombo) m_spCombo->SetCoolRatio(ComboUI::UIGroup::eFlurry, ratio);
}

void GameUI::SetComboGuide(bool isActive, int maxCnt, int doneCnt, int nextKey0, int nextKey1)
{
	if (m_spCombo) m_spCombo->SetComboGuide(isActive, maxCnt, doneCnt, nextKey0, nextKey1);
}

void GameUI::SetHitDamageEffect(bool isHitDamage)
{
	// 画像の生成
	if(!m_spHitDamageTex && isHitDamage)
	{
		m_hitDamageAlpha = 1.0f;
		m_spHitDamageTex = std::make_shared<KdTexture>();
		m_spHitDamageTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("DamageVignetteTex"));
	}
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
}
