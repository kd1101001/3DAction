#include "EvilSpiri.h"

#include "AssetManager.h"

#include "../../Player/Player.h"

#include "../../../../Action/Hit/KnockBack/UpwardKnockBack/UpwardKnockBack.h"
#include "../../../../Action/Hit/KnockBack/KnockBackManager.h"

void EvilSpirit::Init()
{
	EnemyBase::Init();

	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypeDamage;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Enemy", m_spModel, m_hitType);

	// アニメーションの再生
	PlayAnimation("Run", true, 0, 0, 5);
}

void EvilSpirit::Update()
{
	if (!m_spKnockBack)
	{
		ChaseTarget();
	}

	EnemyBase::Update();
}

void EvilSpirit::PostUpdate()
{
	EnemyBase::PostUpdate();
}

//void EvilSpirit::OnHit()
//{
//	if (m_spKnockBack) return;
//	
//	m_spKnockBack = std::make_shared<UpwardKnockBack>();
////	m_spKnockBack->OnHit(m_pos);
//	m_spKnockBack->SetPos(m_pos);
//	KnockBackManager::Instance().AddKnockBack(m_spKnockBack);
//}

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

		if (targetDistance.Length() > 5 &&
			targetDistance.Length() < 30)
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