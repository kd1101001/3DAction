#include "GameUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../Font/GameFont/GameFont.h"

#include "../../../GameObject/Character/Enemy/EnemyManager/EnemyManager.h"

#include "../../../main.h"

namespace
{
	// -------------------------------------------------
	// アセット名
	// -------------------------------------------------
	constexpr const char* kEnemyDataName = "EnemyData";
	constexpr const char* kPlayerDataName = "PlayerData";

	constexpr const char* kPlayerGaugeFrameTex = "PlayerHitPointFrameTex";
	constexpr const char* kPlayerGaugeBarTex = "PlayerHitPointTex";
	constexpr const char* kBossGaugeFrameTex = "BossHitPointFrameTex";
	constexpr const char* kBossGaugeBarTex = "BossHitPointTex";

	constexpr const char* kLetterBoxTopTex = "LetterBoxTopTex";
	constexpr const char* kLetterBoxBottomTex = "LetterBoxBottomTex";
	constexpr const char* kBossNameTex = "BossNameTex";				// ゲージ下
	constexpr const char* kBossMovieNameTex = "BossMovieNameTex";	// ムービー用

	// -------------------------------------------------
	// 画面の寸法(画面中央が原点)
	// -------------------------------------------------
	constexpr float kHalf = 0.5f;
	constexpr float kScreenHalfHeight = 360.0f;

	// -------------------------------------------------
	// HPゲージ
	// -------------------------------------------------
	constexpr float kGaugeScale = 0.8f;												// 画像に対する表示の倍率
	const Math::Vector2 kGaugeBarPivot = Math::Vector2(0.0f, 0.5f);					// 左端を基準に縮める
	const Math::Vector2 kPlayerGaugePos = Math::Vector2(-460.0f, -300.0f);
	const Math::Vector2 kBossGaugePos = Math::Vector2(0.0f, 330.0f);

	// -------------------------------------------------
	// ボスの名前 / レターボックス
	// -------------------------------------------------
	constexpr int kBossNameGaugeY = 300;							// ゲージ下の名前
	constexpr int kBossMovieNameX = 350;							// ムービー用の名前
	constexpr int kBossMovieNameY = 0;

	constexpr float kLetterAlphaSpeed = 0.02f;						// レターボックスの出入り(1フレームあたり)
	constexpr float kMovieNameFadeInSpeed = 0.1f;					// 名前が出る速さ
	constexpr float kMovieNameFadeOutSpeed = 0.05f;					// 名前が消える速さ

	std::weak_ptr<KdTexture> LoadTexture(const char* texName)
	{
		return KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(texName));
	}

	// 0〜1に収めた割合(最大が0以下なら0)
	float CalcRatio(int value, int maxValue)
	{
		if (maxValue <= 0) return 0.0f;

		return std::clamp(static_cast<float>(value) / static_cast<float>(maxValue), 0.0f, 1.0f);
	}
}

void GameUI::Init()
{
	m_knockOutNum = 0;

	m_spGameFont = std::make_shared<GameFont>();
	m_spGameFont->Init();

	// HPの最大値
	nlohmann::json _enemyJson;
	ASSET_MGR.LoadJson(kEnemyDataName, _enemyJson);
	m_bossHPMax = _enemyJson["Boss"]["HP"];
	m_bossHP = m_bossHPMax;

	nlohmann::json _playerJson;
	ASSET_MGR.LoadJson(kPlayerDataName, _playerJson);
	m_playerHPMax = _playerJson["HP"];
	m_playerHP = m_playerHPMax;

	// プレイヤーのHPゲージ(ボスのゲージは、ボスが出てから作る)
	CreateGauge(m_playerGauge, kPlayerGaugeFrameTex, kPlayerGaugeBarTex, kPlayerGaugePos);

	m_wpLetterBoxTop = LoadTexture(kLetterBoxTopTex);
	m_wpLetterBoxBottom = LoadTexture(kLetterBoxBottomTex);
	m_wpBossNameTex = LoadTexture(kBossNameTex);
	m_wpBossMovieNameTex = LoadTexture(kBossMovieNameTex);
}

void GameUI::PreUpdate()
{
	// 期限切れのUIはリストから削除する
	m_uiList.remove_if([](const std::shared_ptr<BaseUI>& spUI) { return spUI->IsExpired(); });
}

void GameUI::Update()
{
	for (auto& _spUI : m_uiList)
	{
		_spUI->Update();
	}

	UpdateKnockOut();
	UpdateLetterBox();
	UpdateGauges();
}

void GameUI::UpdateKnockOut()
{
	if (auto _spEnemyManager = m_wpEnemyManager.lock())
	{
		m_knockOutNum = _spEnemyManager->GetKnockOutNum();
		if (m_prevKnockOutNum != m_knockOutNum)
		{
			m_prevKnockOutNum = m_knockOutNum;
			m_isChangeKnockOut = true;
		}
	}

	if (!m_spGameFont) return;

	if (m_isChangeKnockOut)
	{
		m_spGameFont->SetKnockOutNum(m_knockOutNum, true);
		m_isChangeKnockOut = false;
	}
	m_spGameFont->Update();
}

void GameUI::UpdateLetterBox()
{
	if (!m_isBossMovie) return;

	const float _deltaFrame = Application::Instance().GetDeltaFrame();

	// レターボックス: カメラが寄っている間は濃く、それ以外は薄く
	m_letterAlpha += (m_isGo ? kLetterAlphaSpeed : -kLetterAlphaSpeed) * _deltaFrame;
	m_letterAlpha = std::clamp(m_letterAlpha, 0.0f, 1.0f);

	// ボスの名前: カメラが止まっている間だけ出す
	m_bossMovieNameAlpha += (m_isHold ? kMovieNameFadeInSpeed : -kMovieNameFadeOutSpeed) * _deltaFrame;
	m_bossMovieNameAlpha = std::clamp(m_bossMovieNameAlpha, 0.0f, 1.0f);
}

void GameUI::UpdateGauges()
{
	// プレイヤーHP
	if (m_playerHPMax > 0)
	{
		UpdateGauge(m_playerGauge, CalcRatio(m_playerHP, m_playerHPMax));
	}

	// ボスHP(ボスが出たら、ゲージを作る)
	if (!m_isFindBoss) return;

	if (!IsBossGaugeCreated())
	{
		CreateBossGauge();
	}

	UpdateGauge(m_bossGauge, CalcRatio(m_bossHP, m_bossHPMax));
}

void GameUI::DrawSprite()
{
	if (!m_isPlayMovie)
	{
		for (auto& _spUI : m_uiList)
		{
			_spUI->DrawSprite();
		}

		if (m_spGameFont)
		{
			m_spGameFont->DrawSprite();
		}
	}

	// ゲージ下のボスの名前
	if (IsBossGaugeCreated())
	{
		if (auto _spTex = m_wpBossNameTex.lock())
		{
			KdShaderManager::Instance().m_spriteShader.DrawTex(_spTex, 0, kBossNameGaugeY);
		}
	}

	if (m_isBossMovie)
	{
		DrawLetterBox();
	}

	if (m_isHold)
	{
		DrawBossMovieName();
	}
}

void GameUI::DrawLetterBox()
{
	const Math::Color _color = { 1.0f, 1.0f, 1.0f, m_letterAlpha };

	// 画面の上端と下端に、それぞれ画像の高さの半分だけ内側に置く
	const std::weak_ptr<KdTexture>* _wpTexList[] = { &m_wpLetterBoxTop, &m_wpLetterBoxBottom };
	const float _signList[] = { 1.0f, -1.0f };		// 上 / 下

	for (int n = 0; n < 2; ++n)
	{
		auto _spTex = _wpTexList[n]->lock();
		if (!_spTex) continue;

		const float _y = _signList[n] * (kScreenHalfHeight - _spTex->GetHeight() * kHalf);

		KdShaderManager::Instance().m_spriteShader.DrawTex(_spTex, 0, static_cast<int>(_y), nullptr, &_color);
	}
}

void GameUI::DrawBossMovieName()
{
	const Math::Color _color = { 1.0f, 1.0f, 1.0f, m_bossMovieNameAlpha };

	if (auto _spTex = m_wpBossMovieNameTex.lock())
	{
		KdShaderManager::Instance().m_spriteShader.DrawTex(_spTex, kBossMovieNameX, kBossMovieNameY, nullptr, &_color);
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

void GameUI::SetEnemyManager(const std::shared_ptr<EnemyManager>& spEnemyManager)
{
	if (!spEnemyManager) return;

	m_wpEnemyManager = spEnemyManager;
}

void GameUI::Release()
{
	ExpireGauge(m_playerGauge);
	ExpireGauge(m_bossGauge);
}

// =====================================================
// ゲージ
// =====================================================
void GameUI::CreateGauge(Gauge& gauge, const std::string& frameTexName, const std::string& barTexName, const Math::Vector2& centerPos)
{
	// 枠
	gauge.spFrame = std::make_shared<BaseUI>();
	gauge.spFrame->Init();
	gauge.spFrame->SetAsset(frameTexName);
	gauge.spFrame->SetPos(centerPos);
	gauge.spFrame->SetSize(gauge.spFrame->GetSize() * kGaugeScale);
	m_uiList.push_back(gauge.spFrame);

	// 中身(左端を基準にして、右から縮める)
	gauge.spBar = std::make_shared<BaseUI>();
	gauge.spBar->Init();
	gauge.spBar->SetAsset(barTexName);
	gauge.barSize = gauge.spBar->GetSize() * kGaugeScale;
	gauge.spBar->SetSize(gauge.barSize);
	gauge.spBar->SetPivot(kGaugeBarPivot);
	gauge.spBar->SetPos(Math::Vector2(centerPos.x - gauge.barSize.x * kHalf, centerPos.y));
	m_uiList.push_back(gauge.spBar);
}

void GameUI::CreateBossGauge()
{
	CreateGauge(m_bossGauge, kBossGaugeFrameTex, kBossGaugeBarTex, kBossGaugePos);
}

void GameUI::UpdateGauge(const Gauge& gauge, float ratio)
{
	if (!gauge.spBar) return;

	// 表示サイズを、比率で縮める
	gauge.spBar->SetSize({ gauge.barSize.x * ratio, gauge.barSize.y });

	// 切り取り範囲も、同じ比率でテクスチャの左側だけを指定する
	Math::Rectangle _srcRect;
	_srcRect.x = 0;
	_srcRect.y = 0;
	_srcRect.width = static_cast<long>(gauge.barSize.x * ratio);
	_srcRect.height = static_cast<long>(gauge.spBar->GetSize().y);
	gauge.spBar->SetRectangle(_srcRect);
}

void GameUI::ExpireGauge(Gauge& gauge)
{
	if (gauge.spBar)
	{
		gauge.spBar->SetExpired(true);
		gauge.spBar = nullptr;
	}

	if (gauge.spFrame)
	{
		gauge.spFrame->SetExpired(true);
		gauge.spFrame = nullptr;
	}
}
