#include "BaseUI.h"

#include "AssetManager.h"

void BaseUI::DrawSprite()
{
	if (!m_spTex) return;

	// UIの描画
	KdShaderManager::Instance().m_spriteShader.DrawTex(m_spTex, m_pos.x, m_pos.y, m_size.x, m_size.y);
}

void BaseUI::SetAsset(const std::string& _texName)
{
	m_spTex = std::make_shared<KdTexture>();

	m_spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(_texName));

	m_size =
	{
		(float)m_spTex->GetWidth(),
		(float)m_spTex->GetHeight()
	};
}
