#include "EvilSpiri.h"

#include "AssetManager.h"

void EvilSpirit::Init()
{
	EnemyBase::Init();

	m_spModel = std::make_shared<KdModelWork>();
	m_spModel->SetModelData(ASSET_MGR.GetFilePath("DanceTagaku"));

	m_hitType = KdCollider::Type::TypeDamage;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Enemy", m_spModel, m_hitType);
}

void EvilSpirit::OnHit()
{
	m_gravity -= 0.1f;
}