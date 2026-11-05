#include "GameFont.h"

#include "../../../main.h"

#include "AssetManager.h"

void GameFont::Init()
{
	m_knockOutNum = 0;
	m_koMoveY = 2.0f;
	m_size = 0.5f;
	m_koPos = { 0,-330 };

	m_spWidthFrame = std::make_shared<KdTexture>();
	m_spWidthFrame = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("WidthFrameTex"));
	m_widthSize = { 470,150 };
}

void GameFont::Update()
{
	const float _dt = Application::Instance().GetDeltaTime() * 60;
	
	if (m_isAct)
	{
		m_isAnimation = true;
		m_isAct = false;
		m_koMoveY = 2.0f;
		m_sizeAdd = kSizeAdd;
	}

	if(m_isAnimation)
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
	_pos.x -= 15 + (10 * _digit);
	KdShaderManager::Instance().m_spriteShader.DrawFont(_pos, &kWhiteColor, m_size, " %d", m_knockOutNum);
}