#include "Transition.h"

#include "AssetManager.h"

#include "../../main.h"

void Transition::Init()
{
	m_spTex = std::make_shared<KdTexture>();
	m_spTex->Load(ASSET_MGR.GetFilePath("TransitionTex"));

	m_alpha = 0.0f;
	m_alphaAdd = 0.025f;
	m_isExpired = false;
}

void Transition::Update()
{
	m_alpha += m_alphaAdd * (Application::Instance().GetDeltaTime() * 60);
	m_color = { 1,1,1,m_alpha };

	m_alpha = std::clamp(m_alpha, 0.0f, 1.0f);

	if (m_alpha >= 1.0f)
	{
		m_alphaAdd *= -1;
	}

	if (m_alpha <= 0.0f)
	{
		m_isExpired = true;
	}
}

void Transition::DrawSprite()
{
	if (!m_spTex) return;

	KdShaderManager::Instance().m_spriteShader.DrawTex(m_spTex, 0, 0, 1280, 720, nullptr, &m_color);
}

bool Transition::IsSceneChange() const
{
	if (m_alpha >= 1.0f)
	{
		return true;
	}

	return false;
}
