#include "GameFont.h"

#include "../../../../Framework/Input/Controller/Controller.h"

#include "../../../main.h"

void GameFont::Init()
{
	m_knockOutNum = 0;
	m_koMoveY = 2.0f;
	m_size = 0.5f;
	m_koPos = { 0,-330 };

	m_spWidthFrame = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("WidthFrameTex"));
	m_widthSize = { 470,150 };

	m_hitCount = 0;
	m_hitSize = kHitSizeBase;

	// 攻撃ボタンの画像
	// アイコン(斬撃の絵)は弱・強・必殺の3枚、入力表示(マウス・Fキー)は押せる/押せないの2枚ずつ
	static const char* kIconName[kButtonNum] = { "AttackWeakTex", "AttackStrongTex", "AttackSpecialTex" };
	// クールタイム中にかぶせる黒い画像(クールタイムがあるボタンだけ。弱・強は無し)
	static const char* kCoolName[kButtonNum] = { nullptr, nullptr, "AttackSpecialCoolTex" };
	static const char* kBadgeName[kButtonNum][2] =
	{
		{ "AttackKeyLeftClickReadyTex", "AttackKeyLeftClickTex" },
		{ "AttackKeyRightClickReadyTex", "AttackKeyRightClickTex" },
		{ "AttackKeyFReadyTex",          "AttackKeyFTex" },
	};
	static const char* kPadBadgeName[kButtonNum] = { "PadXTex", "PadYTex", "PadBTex" };
	for (int n = 0; n < kButtonNum; ++n)
	{
		m_spPadBadgeTex[n] = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(kPadBadgeName[n]));
		m_spButtonIconTex[n] = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(kIconName[n]));
		if (kCoolName[n])
		{
			m_spButtonCoolTex[n] = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(kCoolName[n]));
		}
		for (int s = 0; s < 2; ++s)
		{
			m_spButtonBadgeTex[n][s] = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(kBadgeName[n][s]));
		}
		m_buttonSize[n] = kButtonSizeBase;
	}
}

void GameFont::SetHitCount(int hitCount)
{
	// 増えたときだけ、数字を大きくする
	if (hitCount > m_hitCount)
	{
		m_hitSize = kHitSizePop;
	}

	m_hitCount = hitCount;
}

void GameFont::SetAttackGuide(int index, bool canInput, bool isDown)
{
	if (index < 0 || index >= kButtonNum) return;

	// 押した瞬間だけ、文字を大きくする
	if (isDown && !m_isButtonDown[index])
	{
		m_buttonSize[index] = kButtonSizePop;
	}

	m_isButtonDown[index] = isDown;
	m_isButtonEnable[index] = canInput;
}

void GameFont::SetAttackCoolRate(int index, float rate)
{
	if (index < 0 || index >= kButtonNum) return;

	m_buttonCoolRate[index] = std::clamp(rate, 0.0f, 1.0f);
}

void GameFont::Update()
{
	const float _dt = Application::Instance().GetDeltaFrame();

	if (m_isAct)
	{
		m_isAnimation = true;
		m_isAct = false;
		m_koMoveY = 2.0f;
		m_sizeAdd = kSizeAdd;
	}

	// 攻撃ボタンの文字を、通常の大きさへ戻す
	for (int n = 0; n < kButtonNum; ++n)
	{
		m_buttonSize[n] = std::max(kButtonSizeBase, m_buttonSize[n] - kButtonSizeDecay * _dt);
	}

	// ヒット数の数字を、通常の大きさへ戻す
	m_hitSize = std::max(kHitSizeBase, m_hitSize - kHitSizeDecay * _dt);

	if (m_isAnimation)
	{
		m_koPos.y += m_koMoveY * _dt;
		m_koPos.y = std::clamp(m_koPos.y, -330.0f, -320.0f);

		m_size += m_sizeAdd * _dt;
		m_size = std::clamp(m_size, 0.5f, 2.0f);

		if (m_koPos.y >= -320)
		{
			m_koMoveY *= -1;
			m_sizeAdd = -kSizeAdd;
		}

		if (m_koPos.y < -330)
		{
			m_koPos.y = -330;
			m_isAnimation = false;
			m_sizeAdd = kSizeAdd;
		}
	}
}

void GameFont::DrawSprite()
{
	// ==========================================
	// 
	// 敵の撃破数
	// 
	// ==========================================
	Math::Vector2 _pos = { 20 , -330 };
	KdShaderManager::Instance().m_spriteShader.DrawFont(_pos, &kWhiteColor, 0.5f, " K.O.");
	_pos = m_koPos;
	int _digit = 0;
	int _knockOutNum = m_knockOutNum;
	while (1)
	{
		_knockOutNum /= 10;
		++_digit;

		if (_knockOutNum <= 0) { break; }
	}
	_pos.x -= 20 + (10 * _digit);
	KdShaderManager::Instance().m_spriteShader.DrawFont(_pos, &kWhiteColor, m_size, " %d", m_knockOutNum);

	// ==========================================
	// 
	// 敵のヒット数
	// 
	// ==========================================
	if (m_hitCount > 0)
	{
		_pos = { kHitPosX, kHitPosY };
		KdShaderManager::Instance().m_spriteShader.DrawFont(_pos, &kWhiteColor, 1.0f, "HIT");
		_digit = 0;
		int _hitCount = m_hitCount;
		while (1)
		{
			_hitCount /= 10;
			++_digit;

			if (_hitCount <= 0) { break; }
		}
		_pos.x -= 55 + (18 * _digit);
		KdShaderManager::Instance().m_spriteShader.DrawFont(_pos, &kWhiteColor, m_hitSize, "%d", m_hitCount);
	}

	// リザルトなどでは、攻撃ボタンの案内を出さない
	if (!m_isAttackGuideVisible) return;

	// ==========================================
	// 
	// 攻撃ボタンの案内(弱・強・必殺)
	// 次につながるボタンは明るく、つながらないボタンは暗く出す
	// 
	// ==========================================
	static const char* kKeyName[kButtonNum] = { "L-CLICK", "R-CLICK", "F" };
	static const char* kActionName[kButtonNum] = { "WEAK", "STRONG", "SPECIAL" };

	for (int n = 0; n < kButtonNum; ++n)
	{
		// 画像があれば画像で出す
		// アイコンは押せないとき暗くし、入力表示は押せる/押せないで画像を切り替える
		const std::shared_ptr<KdTexture>& _spIcon = m_spButtonIconTex[n];
		if (_spIcon)
		{
			const float _scale = kButtonScale * m_buttonSize[n];
			// クールタイム中は、黒い画像で暗く見せるので、アイコン自体は明るいまま描く
			const bool _isCooling = m_buttonCoolRate[n] > 0.0f && m_spButtonCoolTex[n];
			const Math::Color _iconColor = (m_isButtonEnable[n] || _isCooling)
				? kWhiteColor : Math::Color(kIconDimRate, kIconDimRate, kIconDimRate, 1.0f);

			KdShaderManager::Instance().m_spriteShader.DrawTex(
				_spIcon, (int)kButtonPosX[n], (int)kButtonPosY,
				static_cast<int>(_spIcon->GetWidth() * _scale), static_cast<int>(_spIcon->GetHeight() * _scale),
				nullptr, &_iconColor, Math::Vector2(0.5f, 0.5f));

			// クールタイム中: 黒い画像を、上から削っていく(暗い部分が上から減る)
			// 画像は縮めず、使う範囲(srcRect)の開始位置を上から下へずらす。形は変わらない
			// pivot の y を 0 にすると、指定した y が画像の「下端」になるので、下端はアイコンの下端に固定しておく
			if (m_buttonCoolRate[n] > 0.0f && m_spButtonCoolTex[n])
			{
				const std::shared_ptr<KdTexture>& _spCool = m_spButtonCoolTex[n];
				const long _coolW = (long)_spCool->GetWidth();
				const long _coolH = (long)_spCool->GetHeight();

				// 残っている黒い部分の高さ(画像のピクセル数)
				const long _remainPixel = (long)std::lround(_coolH * m_buttonCoolRate[n]);

				if (_remainPixel > 0)
				{
					// 画像の下側だけを使う(上から _coolH - _remainPixel ぶん削る)
					Math::Rectangle _srcRect;
					_srcRect.x = 0;
					_srcRect.y = _coolH - _remainPixel;
					_srcRect.width = _coolW;
					_srcRect.height = _remainPixel;

					// DrawTex の座標・サイズは int のため、四捨五入してから渡す
					KdShaderManager::Instance().m_spriteShader.DrawTex(
						_spCool,
						(int)std::lround(kButtonPosX[n]), (int)std::lround(kButtonPosY - _coolH * _scale * 0.5f),
						(int)std::lround(_coolW * _scale), (int)std::lround(_remainPixel * _scale),
						&_srcRect, nullptr, Math::Vector2(0.5f, 0.0f));
				}
			}

			// 入力表示(アイコンの右下に重ねる)
			// パッドを触っているときはパッドのボタン画像、そうでなければキーボード・マウスの画像
			const bool _usePadBadge = Controller::Instance().IsPadActive() && m_spPadBadgeTex[n];
			const std::shared_ptr<KdTexture>& _spBadge = _usePadBadge
				? m_spPadBadgeTex[n]
				: m_spButtonBadgeTex[n][m_isButtonEnable[n] ? 0 : 1];
			if (_spBadge)
			{
				const Math::Color _badgeColor = (_usePadBadge && !m_isButtonEnable[n])
					? Math::Color(kIconDimRate, kIconDimRate, kIconDimRate, 1.0f) : kWhiteColor;

				KdShaderManager::Instance().m_spriteShader.DrawTex(
					_spBadge,
					static_cast<int>(kButtonPosX[n] + kBadgeOffsetX * _scale), static_cast<int>(kButtonPosY + kBadgeOffsetY * _scale),
					static_cast<int>(_spBadge->GetWidth() * _scale), static_cast<int>(_spBadge->GetHeight() * _scale),
					nullptr, &_badgeColor, Math::Vector2(0.5f, 0.5f));
			}
		}
	}

}