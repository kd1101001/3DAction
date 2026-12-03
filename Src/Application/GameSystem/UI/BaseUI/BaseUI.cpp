#include "BaseUI.h"

void BaseUI::DrawSprite()
{
	DrawTex(m_isRect ? &m_rect : nullptr);
}

void BaseUI::SetAsset(const std::string& texName)
{
	m_spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(texName));
	if (!m_spTex) return;

	m_size =
	{
		static_cast<float>(m_spTex->GetWidth()),
		static_cast<float>(m_spTex->GetHeight())
	};
}

void BaseUI::DrawTex(const Math::Rectangle* rect)
{
	if (!m_spTex) return;

	// UIの描画
	KdShaderManager::Instance().m_spriteShader.DrawTex
	(
		m_spTex,				// 画像変数
		static_cast<int>(m_pos.x), static_cast<int>(m_pos.y),		// 座標
		static_cast<int>(m_size.x), static_cast<int>(m_size.y),		// サイズ
		rect,					// 切り取り範囲(nullptrで全体)
		&kWhiteColor,			// 色
		m_pivot					// 中心
	);
}
