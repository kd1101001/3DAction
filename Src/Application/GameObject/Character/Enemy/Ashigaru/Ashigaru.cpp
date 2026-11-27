#include "Ashigaru.h"

#include "../../Player/Player.h"

#include "../EnemyManager/EnemyManager.h"

#include "../../../../Editor/MapEditor/MapEditor.h"

#include "../../../../Action/Attack/Attack.h"

#include "../../../../Action/Hit/KnockBack/KnockBackManager.h"

#include "../../../../main.h"

void Ashigaru::Init()
{
	EnemyBase::Init();

	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypeDamage;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Enemy", Math::Vector3::Zero, kBumpRadius, m_hitType);

	// 最初の攻撃までの時間を、敵ごとにばらけさせる
	ResetAttackInterval();

	m_isMove = false;

	// アニメーションの再生
	PlayAnimation(kAnimIdle, true, kIdleBlend);
}

void Ashigaru::Update()
{
	// マップエディターを開いている間は動かさない
	if (!MapEditor::Instance().IsExpired()) return;

	m_isEngaged = false;

	const float _deltaFrame = Application::Instance().GetDeltaFrame();

	// ノックダウンは追跡より優先する
	if (m_isForcedKnockDown)
	{
		EnemyBase::Update();
		UpdateWorldMatrix();
		return;
	}

	// ムービー中は、攻撃も移動もしない
	if (m_isEventHold)
	{
		HoldForEvent();
		EnemyBase::Update();
		UpdateWorldMatrix();
		return;
	}

	if (!m_spKnockBack && !m_isKnockDown)
	{
		// Near(近距離)の敵、または攻撃中の敵は、通常通り個別にAI・索敵を行う。
		// それ以外(Mid/Far)は、その場で待機する。
		if (m_lodTier != LodTier::Near && !m_isAttack)
		{
			m_isMove = false;
			// アニメーションの再生
			PlayAnimation(kAnimIdle, true, kIdleBlend);
			m_attackFrame -= _deltaFrame * kIdleAttackDecay;
		}
		else
		{
			ChaseTarget();
		}

		m_attackFrame = std::clamp(m_attackFrame, 0.0f, m_attackInterval);
	}

	if (m_upAnimator->GetAnimationName() == kAnimAttack)
	{
		if (m_upAnimator->IsAnimationEnd())
		{
			m_attackFrame = 0;
			ResetAttackInterval();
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
	UpdateWorldMatrix();
}

void Ashigaru::ChaseTarget()
{
	const auto _spTarget = m_wpTarget.lock();

	if (_spTarget && _spTarget->IsDefeated())
	{
		return;
	}

	if (m_isHitAttack) return;

	// 移動フラグの初期化
	m_isMove = false;

	if (!_spTarget) return;

	const float _deltaFrame = Application::Instance().GetDeltaFrame();

	// 体が大きいほど、止まる距離・減速する距離・味方の詰まりを見る距離も大きくする
	const float _stopDistance = kStopDistance * m_bodyScale;
	const float _slowDownDistance = kSlowDownDistance * m_bodyScale;
	const float _blockCheckRadius = kBlockCheckRadius * m_bodyScale;

	const Math::Vector3 _toTarget = _spTarget->GetPos() - m_pos;
	const float _dist = _toTarget.Length();

	// プレイヤーに絡んでいるか？
	m_isEngaged = (_dist < kSearchMaxDistance);

	if (_dist < kSearchMaxDistance)
	{
		UpdateRotate();
	}

	// 自分より前方(プレイヤーに近い側)に、既に足止めされている味方がいないかチェックする
	Math::Vector3 _toTargetDir = _toTarget;
	_toTargetDir.Normalize();
	const bool _isBlockedByAlly = IsBlockedByAlly(_toTargetDir, _blockCheckRadius);

	// 距離による停止条件に加えて、味方によるブロックも判定する
	const bool _isShouldMove = (_dist > _stopDistance) && (_dist < kSearchMaxDistance) && !_isBlockedByAlly;

	if (_isShouldMove && !m_isAttack)
	{
		m_isMove = true;

		// アニメーションの再生
		PlayAnimation(kAnimRun, true, kRunBlend);

		m_animSpeed = kDefaultAnimSpeed;

		// 移動方向と現在の向きの差が小さい場合、移動開始時の速度を上げる
		const Math::Vector3 _dirGap = m_dir - m_mWorld.Forward() / m_bodyScale;
		if (_dirGap.Length() < kTurnDirThreshold)
		{
			AccelerateMoveStart(_deltaFrame);
		}

		m_searchRangeFrame += _deltaFrame;
	}
	else
	{
		m_animSpeed = kDefaultAnimSpeed;
		m_moveStartSpeed = 0.0f;

		// 方向リセット
		m_dir = {};

		// 探索時間のリセット
		m_searchRangeFrame = 0.0f;

		// アニメーションの再生
		if (m_attackFrame >= m_attackInterval)
		{
			if (m_pEnemyManager && m_pEnemyManager->TryAcquireAttackToken(this))
			{
				PlayAnimation(kAnimAttack, false, kAttackBlend);

				// 攻撃を始めた最初の1回だけ、判定を作ったかの記録を戻す
				if (!m_isAttack)
				{
					m_isAttackBoxCreated = false;
				}

				CreateAttackBox();
				m_isAttack = true;
			}
			else
			{
				m_isMove = false;

				// 取れなかった敵は、ばらばらのタイミングで再挑戦させる
				m_attackFrame = m_attackInterval * KdRandom::GetFloat(kRetryMinRate, kRetryMaxRate);
				PlayAnimation(kAnimIdle, true, kIdleBlend);
			}
		}
		else
		{
			m_isMove = false;

			PlayAnimation(kAnimIdle, true, kIdleBlend);
		}
	}

	// 追いかけ始めてから一定時間が経ったら、プレイヤーの方向へ動き出す
	if (m_searchRangeFrame > kSearchStartFrame)
	{
		m_dir = _toTarget;
		m_dir.Normalize();
	}

	// 止まる距離に近づくほど、moveStartSpeedとは別に速度を落とす
	// (減速を始める距離を切ってから徐々に0に近づけることで、止まる直前の急な突っ込み=オーバーシュートを防ぐ)
	float _approachScale = 1.0f;
	if (_dist < _slowDownDistance)
	{
		m_attackFrame += _deltaFrame;
		_approachScale = CalcApproachScale(_dist, _stopDistance, _slowDownDistance);
	}

	m_pos += m_dir * kMoveSpeed * m_moveStartSpeed * _approachScale * _deltaFrame;
}

void Ashigaru::CancelAttack()
{
	m_attackFrame = 0;
	ResetAttackInterval();
	m_spAttack = nullptr;
	m_isAttackBoxCreated = false;
}

void Ashigaru::ResetAttackInterval()
{
	m_attackInterval = KdRandom::GetFloat(kAttackIntervalMin, kAttackIntervalMax);
}

void Ashigaru::CreateAttackBox()
{
	// 判定は、今の攻撃で1回だけ作る
	if (m_isAttackBoxCreated) return;

	// 窓(時間の幅)を決めず「この時間を過ぎたら」で判定する。
	// フレームが飛んだときに、窓を通り過ぎて判定が出ないのを防ぐため
	if (m_upAnimator->GetTime() < kAttackBoxStartTime) return;

	m_isAttackBoxCreated = true;

	const Math::Vector3 _atkPos = m_pos + m_mWorld.Forward() * kAttackForwardOffset;

	// 体が大きい敵ほど、判定も大きくする
	const Math::Vector3 _boxSize = Math::Vector3(kAttackHalfWidth, kAttackHalfHeight, kAttackHalfDepth) * m_bodyScale;

	const Math::Matrix _mAttackWorld = m_rotYMat * Math::Matrix::CreateTranslation(_atkPos);

	m_spAttack = std::make_shared<Attack>();
	m_spAttack->Init();
	m_spAttack->SetMatrix(_mAttackWorld, m_angle);
	m_spAttack->SetBoxSize(_boxSize);
	m_spAttack->SetTarget(m_wpTarget.lock());
	m_spAttack->SetHitType(KdCollider::Type::TypePlayerDamage);
	m_spAttack->SetHitStartFrame(kAttackHitStartFrame);
	m_spAttack->SetHitFrame(kAttackHitFrame);
	m_spAttack->SetAttackCnt(kNoCombo, kNoCombo, kAttackDamage);
	m_spAttack->SetEnableCnt(kAttackEnableFrame);
}

void Ashigaru::UpdateAttackHit()
{
	if (!m_spAttack) return;

	m_spAttack->Update();
	m_spAttack->PostUpdate();

	if (m_spAttack->IsExpired())
	{
		m_spAttack = nullptr;
	}
}
