#include "Sky.h"
#include "AssetManager.h"

void Sky::Init()
{
	m_spModel = std::make_shared<KdModelData>();
	m_spModel->Load(ASSET_MGR.GetFilePath("Sky"));

	// 行列作成
	m_mWorld =
		Math::Matrix::CreateScale(15.0f) *
		Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(60));
}

void Sky::DrawUnLit()
{
	if (!m_spModel) return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}