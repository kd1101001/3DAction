#include "BaseUI.h"

#include "AssetManager.h"

void BaseUI::DrawSprite()
{
	if (m_isRect)
	{
		DrawTex(m_rect);
	}
	else
	{
		DrawTex();
	}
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

void BaseUI::DrawTex()
{
	if (!m_spTex) return;

	// UIの描画
	KdShaderManager::Instance().m_spriteShader.DrawTex
	(
		m_spTex,				// 画像変数
		m_pos.x, m_pos.y,		// 座標
		m_size.x, m_size.y,		// サイズ
		nullptr,				// 切り取り範囲
		&kWhiteColor,			// 色
		m_pivot					// 中心
	);
}

void BaseUI::DrawTex(const Math::Rectangle& rect)
{
	if (!m_spTex) return;

	// UIの描画
	KdShaderManager::Instance().m_spriteShader.DrawTex
	(
		m_spTex,				// 画像変数
		m_pos.x, m_pos.y,		// 座標
		m_size.x, m_size.y,		// サイズ
		&rect,					// 切り取り範囲
		&kWhiteColor,			// 色
		m_pivot					// 中心
	);
}
