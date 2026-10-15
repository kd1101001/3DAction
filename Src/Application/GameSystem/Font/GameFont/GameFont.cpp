#include "GameFont.h"

#include "../../../main.h"

#include "AssetManager.h"

void GameFont::Init()
{
	m_knockOutNum = 0;
	m_koCnt = 0;
	m_prevKoCnt = 0;
	m_koMoveY = 2.0f;
	m_koPos = { 0,-330 };

	m_spWidthFrame = std::make_shared<KdTexture>();
	m_spWidthFrame = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("WidthFrameTex"));
	m_widthSize = { 470,150 };
}

void GameFont::Update()
{
	const float dt = Application::Instance().GetDeltaTime() * 60;
	
	if (!m_isAnimation)
	{
		m_koCnt = m_knockOutNum / 100;
		if (m_koCnt > m_prevKoCnt)
		{
			m_prevKoCnt = m_koCnt;
			m_isAnimation = true;
			m_koMoveY = 2.0f;
		}
	}
	else
	{
		m_koPos.y += m_koMoveY;

		if (m_koPos.y >= -320)
		{
			m_koMoveY *= -1;
		}

		if (m_koPos.y <= -330)
		{
			m_koPos.y = -330;
			m_isAnimation = false;
		}
	}
}

void GameFont::DrawSprite()
{
	KdShaderManager::Instance().m_spriteShader.DrawFont(m_koPos, &kWhiteColor, 0.5f, " %d K.O.", m_knockOutNum);
}