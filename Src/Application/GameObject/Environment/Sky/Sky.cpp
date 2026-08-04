#include "Sky.h"
#include "AssetManager.h"

void Sky::Init()
{
	m_spModel = std::make_shared<KdModelData>();
	m_spModel->Load(ASSET_MGR.GetFilePath("Sky"));
}

void Sky::Update()
{
	// 回転角度更新
	m_angle += 0.01f;

	// 360度を超えたら0に戻す
	if (m_angle > 360.0f)
	{
		m_angle -= 360.0f;	
	}

	// 行列作成
	m_mWorld =
		Math::Matrix::CreateScale(100.0f) *
		Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}

void Sky::DrawUnLit()
{
	if (!m_spModel) return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}