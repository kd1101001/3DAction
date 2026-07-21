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

	m_isKnockBack = false;
}

void EvilSpirit::Update()
{
	if (!m_isKnockBack)
	{
		ChaseTarget();
	}
	else
	{
		m_pos += m_dir * 0.5f;
	}

	EnemyBase::Update();
}

void EvilSpirit::PostUpdate()
{
	EnemyBase::PostUpdate();
}

void EvilSpirit::OnHit()
{
	m_gravity -= 0.07f;

	// ノックバックしている
	m_isKnockBack = true;
}

void EvilSpirit::SetDir(const Math::Vector3& _dir)
{
	m_dir = _dir;
}

void EvilSpirit::ChaseTarget()
{
	if (!m_wpTarget.expired())
	{
		Math::Vector3 targetPos = m_wpTarget.lock()->GetPos();

		Math::Vector3 targetDistance = targetPos - m_pos;

		float speed = 0.1f;

		if (targetDistance.Length() < 30)
		{
			if (m_searchRangeCnt <= 0)
			{
				// アニメーションの再生
				PlayAnimation("Run", true, 5, 0, 5);
			}
			m_searchRangeCnt++;
		}
		else
		{
			// 方向リセット
			m_dir = {};

			// 探索範囲カウントのリセット
			m_searchRangeCnt = 0;

			// アニメーションの再生
			PlayAnimation("HoldHead", true, 7, 0, 18);
		}

		if (m_searchRangeCnt > 30)
		{
			m_dir = targetDistance;
			m_dir.Normalize();

			if (speed > m_dir.Length())
			{
				speed = m_dir.Length();
			}
		}

		m_pos += m_dir * speed;
	}
}