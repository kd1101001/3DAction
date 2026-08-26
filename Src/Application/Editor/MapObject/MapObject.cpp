#include "MapObject.h"

void MapObject::SetAsset(const std::string& fileName)
{
	m_fileName = fileName;
	m_spModel = std::make_shared<KdModelData>();
	m_spModel->Load(fileName);

	m_hitType = KdCollider::Type::TypeGround | KdCollider::Type::TypeEditorPick;

	// クリック選択用の当たり判定登録(モデル形状そのまま使用)
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Pick", m_spModel, m_hitType);

	m_spModelWork = std::make_shared<KdModelWork>();
	m_spModelWork->SetModelData(m_spModel);
	m_spModelWork->CalcNodeMatrices();
}

void MapObject::SetAsset(const std::shared_ptr<KdModelData>& modelData, const std::string& fileName)
{
	m_fileName = fileName;
	m_spModel = std::make_shared<KdModelData>();
	m_spModel = modelData;

	m_hitType = KdCollider::Type::TypeGround | KdCollider::Type::TypeEditorPick;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Pick", modelData, m_hitType);

	m_spModelWork = std::make_shared<KdModelWork>();
	m_spModelWork->SetModelData(modelData);
	m_spModelWork->CalcNodeMatrices();
}