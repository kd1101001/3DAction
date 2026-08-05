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
	if (!m_wpTarget.expired())
	{
		Math::Vector3 targetPos = m_wpTarget.lock()->GetPos();

		Math::Vector3 targetDistance = targetPos - m_pos;

		const float m_SearchMaxDistance = 10.0f;

		if (targetDistance.Length() < m_SearchMaxDistance)
		{
			UpdateRotate();
		}

		if (targetDistance.Length() > 2.5f &&
			targetDistance.Length() < m_SearchMaxDistance)
		{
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

void EvilSpirit::UpdateRotate()
{
	// 向きたい方向
	Math::Vector3 toDir = m_dir;

	// 方向ベクトルがゼロベクトルの場合は回転処理を行わない
	if (m_dir == Math::Vector3::Zero)
	{
		return;
	}

	// 内積を求める（ここから！）
	float dot = m_mWorld.Forward().Dot(toDir);
	//	  ↑cos（なす角）

	// 角度を出す（ラジアン角）
	float angle = acos(dot);

	angle = DirectX::XMConvertToDegrees(angle);

	// 求めた角度が少しでもあるなら
	if (angle >= 0.1)
	{
		if (angle > 8)
		{
			// 回転角度の上限を設定
			angle = 8;
		}

		// 外積：２つのベクトルに対し垂直なベクトルを算出
		Math::Vector3 cross = m_mWorld.Forward().Cross(toDir);

		if (cross.y >= 0)
		{
			// 外積が上を向いている
			m_angle += angle;
			if (m_angle > 360)
			{
				m_angle -= 360;
			}
		}
		else
		{
			// 外積が下を向いている
			m_angle -= angle;
			if (m_angle < -360)
			{
				m_angle += 360;
			}
		}
	}

	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}