#include "Sword.h"

#include "AssetManager.h"

#include "../../Character/Player/Player.h"

void Sword::Init()
{
	m_spModel = std::make_shared<KdModelWork>();
	m_spModel->SetModelData(ASSET_MGR.GetFilePath("Sword"));
}

void Sword::Update()
{
	// ========================================================
	// プレイヤーからモデル情報を取得する
	// ========================================================
	std::shared_ptr<KdModelWork>spPlayerModel = nullptr;
	Math::Matrix mPlayerWorld = Math::Matrix::Identity;

	if (!m_wpPlayer.expired())
	{
		spPlayerModel = m_wpPlayer.lock()->GetModel();
		mPlayerWorld  = m_wpPlayer.lock()->GetMatrix();
	}

	// ③手のボーンノードを検索(②で再計算済みの最新ワールド行列を持っている)
	const KdModelWork::Node* pHandNode = spPlayerModel->FindNode(m_weaponBoneName);

	if (!pHandNode) { return; }

	// ④ボーンのワールド行列(モデル内階層基準) × キャラクター自身のワールド行列
	Math::Matrix boneWorldMatrix = pHandNode->m_worldTransform * mPlayerWorld;

	// ⑤刀を握らせるための位置・回転の微調整(数値は仮、実際に見ながら調整が必要)
	Math::Matrix weaponOffset =
		Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(90.0f)) *
		Math::Matrix::CreateRotationZ(DirectX::XMConvertToRadians(90.0f)) *
		Math::Matrix::CreateTranslation(0.05f, 0.5f, 0.0f);

	m_mWorld = weaponOffset * boneWorldMatrix;
}

void Sword::DrawLit()
{
	if (!m_spModel) { return; }

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}