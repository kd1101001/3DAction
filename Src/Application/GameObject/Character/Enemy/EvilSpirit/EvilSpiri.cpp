#include "EvilSpiri.h"

#include "AssetManager.h"

void EvilSpirit::Init()
{
	EnemyBase::Init();

	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypeDamage;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Enemy", m_spModel, m_hitType);

	// アニメーションの再生
	PlayAnimation("Run", true, 0, 0, 5);
}

void EvilSpirit::PostUpdate()
{
	if (!m_wpTarget.expired())
	{
		Math::Vector3 targetPos = m_wpTarget.lock()->GetPos();

		Math::Vector3 targetDistance = targetPos - m_pos;

		if (targetDistance.Length() < 20)
		{
			m_dir = targetDistance;
			m_dir.Normalize();
			m_pos += m_dir * 0.3f;
		}
	}

	EnemyBase::PostUpdate();
}

void EvilSpirit::OnHit()
{
	m_gravity -= 0.1f;
}