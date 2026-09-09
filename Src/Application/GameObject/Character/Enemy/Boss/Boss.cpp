#include "Boss.h"

#include "AssetManager.h"

#include "../../Player/Player.h"

#include "../../../../Action/Hit/KnockBack/KnockBackManager.h"

#include "../../../../main.h"

void Boss::Init()
{
	EnemyBase::Init();

	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypeDamage;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Enemy", Math::Vector3::Zero, m_BumpRadius, m_hitType);

	// アニメーションの再生
	PlayAnimation("Idle", true, 5);
}

void Boss::Update()
{
	if (!m_spKnockBack && !m_isKnockDown)
	{
		ChaseTarget();
	}

	EnemyBase::Update();

	// ====================================================
	// 行列
	// ====================================================

	// 
	Math::Matrix mScale = Math::Matrix::CreateScale(1.5f);

	// 座標行列
	Math::Matrix mTrans = Math::Matrix::CreateTranslation(m_pos);

	// 行列合成
	m_mWorld = mScale * m_rotYMat * mTrans;
}

void Boss::PostUpdate()
{
	EnemyBase::PostUpdate();
}

void Boss::SetDir(const Math::Vector3& _dir)
{
	m_dir = _dir;
}

void Boss::ChaseTarget()
{
	if (m_isHitAttack) return;

	// 移動フラグの初期化
	m_isMove = false;

	if (!m_wpTarget.expired())
	{
		Math::Vector3 targetPos = m_wpTarget.lock()->GetPos();

		Math::Vector3 targetDistance = targetPos - m_pos;
		const float Dist = targetDistance.Length();
		const float SearchMaxDistance = 15.0f;

		if (targetDistance.Length() < SearchMaxDistance)
		{
			UpdateRotate();
		}

		// ====================================================
		// 自分より前方(プレイヤーに近い側)に、既に足止めされている
		// 味方がいないかチェックする。
		// m_nearByBumpCacheは前フレームのEnemyBase::PostUpdate()で
		// グリッドから取得した近傍オブジェクトのキャッシュを流用する。
		// ====================================================
		bool isBlockedByAlly = false;
		Math::Vector3 toTargetDir = targetDistance;
		toTargetDir.Normalize();   // 自分からプレイヤーへ向かう方向(単位ベクトル)
		for (auto& wpObj : m_nearByBumpCache)
		{
			auto obj = wpObj.lock();
			if (!obj || obj.get() == this) continue;

			Math::Vector3 toAlly = obj->GetPos() - m_pos;
			float allyDist = toAlly.Length();

			// 近すぎない味方は無視(遠くの味方は関係ない)
			if (allyDist > m_BlockCheckRadius) continue;

			toAlly.Normalize();

			// 自分→味方の方向が、自分→プレイヤーの方向とどれだけ近いか(内積)
			// 1.0に近いほど「ほぼ真正面」、0は「真横」、負は「後ろ」
			float forwardDot = toTargetDir.Dot(toAlly);

			if (forwardDot > m_ForwardThreshold)
			{
				isBlockedByAlly = true;
				break;
			}
		}

		// 距離による停止条件に加えて、味方によるブロックも判定する
		bool isShouldMove = false;
		if ((Dist > m_StopDistance) && (Dist < SearchMaxDistance) && !isBlockedByAlly)
		{
			isShouldMove = true;
		}

		if (isShouldMove)
		{
			m_isMove = true;

			// アニメーションの再生
			PlayAnimation("Run", true, 3);

			m_animSpeed = 1.0f;

			// 移動方向と現在の向きの差
			Math::Vector3 dir = m_dir - m_mWorld.Forward();

			// 移動方向と現在の向きの差が小さい場合、移動開始時の速度を上げる
			if (dir.Length() < 0.8f)
			{
				m_moveStartSpeed += 0.01f * (Application::Instance().GetDeltaTime() * 60);
				m_moveStartSpeed *= std::pow(1.05f, (Application::Instance().GetDeltaTime() * 60));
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

		// kStopDistanceに近づくほど、moveStartSpeedとは別に速度を落とす
		// (kSlowDownDistanceを切ってから徐々に0に近づけることで、
		// 止まる直前の急な突っ込み=オーバーシュートを防ぐ)
		float approachScale = 1.0f;
		if (Dist < m_SlowDownDistance)
		{
			float t = (Dist - m_StopDistance) / (m_SlowDownDistance - m_StopDistance);
			approachScale = std::max(0.0f, std::min(1.0f, t));
		}

		m_pos += m_dir * m_MoveSpeed * m_moveStartSpeed * approachScale * (Application::Instance().GetDeltaTime() * 60);
	}
}