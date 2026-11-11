#include "EvilSpiri.h"

#include "AssetManager.h"

#include "../../Player/Player.h"

#include "../EnemyManager/EnemyManager.h"

#include "../../../../Editor/MapEditor/MapEditor.h"

#include "../../../../Action/Hit/KnockBack/KnockBackManager.h"

#include "../../../../main.h"

void EvilSpirit::Init()
{
	EnemyBase::Init();

	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypeDamage;

	m_pCollider = std::make_unique<KdCollider>();
	//m_pCollider->RegisterCollisionShape("Enemy", m_spModel, m_hitType);
	m_pCollider->RegisterCollisionShape("Enemy", Math::Vector3::Zero, m_BumpRadius, m_hitType);

	m_isMove = false;

	// アニメーションの再生
	PlayAnimation("Idle", true, 5);
}

void EvilSpirit::Update()
{
	// マップエディターを開いている間は動かさない
	if (!MapEditor::Instance().IsExpired()) return;

	// デルタタイム
	const float dt = Application::Instance().GetDeltaTime() * 60;

	// ノックダウンは追跡より優先する
	if (m_isForcedKnockDown)
	{
		EnemyBase::Update();
		m_mWorld = m_rotYMat * Math::Matrix::CreateTranslation(m_pos);
		return;
	}

	if (!m_spKnockBack && !m_isKnockDown)
	{
		// リーダー自身、またはNear(近距離)の敵は通常通り個別にAI・索敵を行う。
		// それ以外(Mid/Farかつリーダーではない)は、リーダーへの簡易追従に切り替える。
		if (m_lodTier != LodTier::Near && !m_isAttack)
		{
			m_isMove = false;
			// アニメーションの再生
			PlayAnimation("Idle", true, 5);
			m_attackFrame -= (dt * 0.2f);
		}
		else
		{
			ChaseTarget();
		}

		m_attackFrame = std::clamp(m_attackFrame, 0.0f, kAttackFrame);
	}

	if (m_upAnimator->GetAnimationName() == "Attack")
	{
		if (m_upAnimator->IsAnimationEnd())
		{
			m_attackFrame = 0;
			m_isAttack = false;

			if (m_pEnemyManager)
			{
				m_pEnemyManager->AttackTokenRelease(this);
			}
		}
	}

	UpdateAttackHit();

	EnemyBase::Update();

	// ====================================================
	// 行列
	// ====================================================

	// 座標行列
	Math::Matrix mTrans = Math::Matrix::CreateTranslation(m_pos);

	// 行列合成
	m_mWorld = m_rotYMat * mTrans;
}

void EvilSpirit::ChaseTarget()
{
	const float _dt = Application::Instance().GetDeltaTime() * 60;
	if (auto player = m_wpTarget.lock())
	{
		if (player->IsDefeated())
		{
			return;
		}
	}

	if (m_isHitAttack) return;

	// 移動フラグの初期化
	m_isMove = false;

	if (auto target = m_wpTarget.lock())
	{
		Math::Vector3 targetPos = target->GetPos();

		Math::Vector3 targetDistance = targetPos - m_pos;
		const float Dist = targetDistance.Length();
		const float SearchMaxDistance = 15.0f;

		if (Dist < SearchMaxDistance)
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

		if (isShouldMove && !m_isAttack)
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
				m_moveStartSpeed += 0.01f * _dt;
				m_moveStartSpeed *= std::pow(1.05f, _dt);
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
			if (m_attackFrame >= kAttackFrame)
			{
				if (m_pEnemyManager && m_pEnemyManager->TryAcquireAttackToken(this))
				{
					PlayAnimation("Attack", false, 15);
					CreateAttackBox();
					m_isAttack = true;
				}
				else
				{
					m_isMove = false;

					// 取れなかった敵は、ばらばらのタイミングで再挑戦させる
					m_attackFrame = kAttackFrame * KdRandom::GetFloat(kRetryMinRate, kRetryMaxRate);
					PlayAnimation("Idle", true, 5);
				}
			}
			else
			{
				m_isMove = false;

				PlayAnimation("Idle", true, 5);
			}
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
			m_attackFrame += _dt;
			float t = (Dist - m_StopDistance) / (m_SlowDownDistance - m_StopDistance);
			approachScale = std::max(0.0f, std::min(1.0f, t));
		}

		m_pos += m_dir * m_MoveSpeed * m_moveStartSpeed * approachScale * _dt;
	}
}

void EvilSpirit::CancelAttack()
{
	m_attackFrame = 0;
	m_spAttack = nullptr;
}

void EvilSpirit::CreateAttackBox()
{
	if (m_upAnimator->GetTime() >= 10)
	{
		if (m_upAnimator->GetTime() < 11)
		{
			auto spPlayer = m_wpTarget.lock();

			if (!m_spAttack)
			{
				static constexpr float kAttackWidth = 1.0f;
				static constexpr float kAttackDepth = 1.2f;

				Math::Vector3 atkPos = m_pos;
				atkPos += m_mWorld.Forward() * 0.25f;

				Math::Vector3 _boxSize =
				{
					kAttackWidth * 0.5f, 1.0f, kAttackDepth * 0.5f
				};

				Math::Matrix mAttackWorld =
					m_rotYMat * Math::Matrix::CreateTranslation(atkPos);

				m_spAttack = std::make_shared<Attack>();
				m_spAttack->Init();
				m_spAttack->SetMatrix(mAttackWorld, m_angle);
				m_spAttack->SetBoxSize(_boxSize);
				m_spAttack->SetTarget(spPlayer);
				m_spAttack->SetHitType(KdCollider::Type::TypePlayerDamage);
				m_spAttack->SetHitStartFrame(12);
				m_spAttack->SetHitFrame(10.0f);
				m_spAttack->SetAttackCnt(0, 0, 2);
				m_spAttack->SetEnableCnt(45);
			}
		}
	}
}

void EvilSpirit::UpdateAttackHit()
{
	if (!m_spAttack) return;

	m_spAttack->Update();
	m_spAttack->PostUpdate();

	if (m_spAttack->IsExpired())
	{
		m_spAttack = nullptr;
	}
}