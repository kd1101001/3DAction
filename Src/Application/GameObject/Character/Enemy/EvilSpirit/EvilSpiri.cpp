#include "EvilSpiri.h"

#include "AssetManager.h"

#include "../../Player/Player.h"

#include "../../../../Action/Hit/KnockBack/KnockBackManager.h"

void EvilSpirit::Init()
{
	EnemyBase::Init();

	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypeDamage;

	m_pCollider = std::make_unique<KdCollider>();
	//m_pCollider->RegisterCollisionShape("Enemy", m_spModel, m_hitType);
	m_pCollider->RegisterCollisionShape("Enemy", Math::Vector3::Zero, m_BumpRadius, m_hitType);

	// アニメーションの再生
	PlayAnimation("Idle", true, 5);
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
	if (m_isHitAttack) return;

	// 移動フラグの初期化
	m_isMove = false;

	if (!m_wpTarget.expired())
	{
		Math::Vector3 targetPos = m_wpTarget.lock()->GetPos();

		Math::Vector3 targetDistance = targetPos - m_pos;

		const float m_SearchMaxDistance = 15.0f;

		if (targetDistance.Length() < m_SearchMaxDistance)
		{
			UpdateRotate();
		}

		if (targetDistance.Length() > 2.5f &&
			targetDistance.Length() < m_SearchMaxDistance)
		{
			m_isMove = true;

			if (m_searchRangeCnt <= 0.0f)
			{
				// アニメーションの再生
				PlayAnimation("Run", true, 3);
			}

			m_animSpeed = 1.0f;

			// 移動方向と現在の向きの差
			Math::Vector3 dir = m_dir - m_mWorld.Forward();

			// 移動方向と現在の向きの差が小さい場合、移動開始時の速度を上げる
			if (dir.Length() < 0.8f)
			{
				m_moveStartSpeed += 0.01f;
				m_moveStartSpeed *= 1.05f;
				// 移動開始時の速度が1.0fを超えないように制限
				if (m_moveStartSpeed > 1.0f)
				{
					m_moveStartSpeed = 1.0f;
				}
			}

			m_searchRangeCnt++;
		}
		else
		{
			m_animSpeed = 1.0f;
			m_moveStartSpeed = 0.0f;

			// 方向リセット
			m_dir = {};

			// 探索範囲カウントのリセット
			m_searchRangeCnt = 0;

			// アニメーションの再生
			PlayAnimation("Idle", true, 5);
		}

		if (m_searchRangeCnt > 30)
		{
			m_dir = targetDistance;
			m_dir.Normalize();
		}

		m_pos += m_dir * m_MoveSpeed * m_moveStartSpeed;
	}
}