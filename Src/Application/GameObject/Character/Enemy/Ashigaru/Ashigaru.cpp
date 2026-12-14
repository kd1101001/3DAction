#include "Ashigaru.h"

#include "../../Player/Player.h"

#include "../EnemyManager/EnemyManager.h"

#include "../../../../Editor/MapEditor/MapEditor.h"

#include "../../../../Action/Attack/Attack.h"

#include "../../../../Action/Hit/KnockBack/KnockBackManager.h"

#include "../../../../GameSystem/SpriteEffect/SpriteEffectManager.h"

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
			ResetAction();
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
	else
	{
		// 被弾・ノックダウン・浮遊の間は、行動(守り・ジャンプ攻撃など)を打ち切る
		ResetAction();
	}

	// 通常攻撃のアニメーションが終わったら、攻撃を終える(ジャンプ攻撃は、自分で終わりを決める)
	if (m_upAnimator->GetAnimationName() == kAnimAttack && !IsJumpAction())
	{
		if (m_upAnimator->IsAnimationEnd())
		{
			m_attackFrame = 0;
			ResetAttackInterval();
			m_isAttack = false;

			ReleaseAttackToken();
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
		ResetAction();
		return;
	}

	// ジャンプ攻撃の途中などは、被弾の硬直があっても止めない(空中で止まらないように)
	const bool _isActionBusy = (m_action != Action::Chase && m_action != Action::Guard);
	if (m_isHitAttack && !_isActionBusy) return;

	// 移動フラグの初期化
	m_isMove = false;

	if (!_spTarget)
	{
		ResetAction();
		return;
	}

	const float _deltaFrame = Application::Instance().GetDeltaFrame();

	// 水平方向だけで考える(プレイヤーが跳んでいても、敵が上へ向かわないように)
	Math::Vector3 _toTarget = _spTarget->GetPos() - m_pos;
	_toTarget.y = 0.0f;
	const float _dist = _toTarget.Length();

	Math::Vector3 _toTargetDir = _toTarget;
	_toTargetDir.Normalize();

	// ジャンプ攻撃の流れの最中は、その行動が動きを決める
	switch (m_action)
	{
	case Action::Retreat:	UpdateRetreat(_toTargetDir, _dist, _deltaFrame);	return;
	case Action::Dash:		UpdateDash(_toTargetDir, _dist, _deltaFrame);		return;
	case Action::Jump:		UpdateJump(_toTargetDir, _dist);					return;
	case Action::Recover:	UpdateRecover(_deltaFrame);							return;
	default:				break;
	}

	// 通常攻撃の最中は、動かず、アニメーションと判定だけを進める
	if (m_isAttack)
	{
		m_animSpeed = kDefaultAnimSpeed;
		m_moveStartSpeed = 0.0f;
		m_dir = {};
		m_velocity = {};

		PlayAnimation(kAnimAttack, false, kAttackBlend);
		CreateAttackBox();
		return;
	}

	// 体が大きいほど、止まる距離・減速する距離・味方の詰まりを見る距離も大きくする
	const float _stopDistance = kStopDistance * m_bodyScale;
	const float _slowDownDistance = kSlowDownDistance * m_bodyScale;
	const float _blockCheckRadius = kBlockCheckRadius * m_bodyScale;
	const float _engageDistance = m_param.engageDistance * m_bodyScale;
	const float _guardMaxDistance = kGuardMaxDistance * m_bodyScale;
	const float _guardExitDistance = (kGuardMaxDistance + kGuardExitMargin) * m_bodyScale;

	if (_dist < kSearchMaxDistance)
	{
		UpdateRotate();
	}

	// 近くにいる間は、攻撃までの時間が進む
	if (_dist < _engageDistance)
	{
		m_attackFrame += _deltaFrame;
	}

	bool _hasToken = m_pEnemyManager && m_pEnemyManager->HasAttackToken(this);

	// 攻撃の準備ができたら、攻撃権を取りに行く(ジャンプ攻撃になったら、行動が変わる)
	if (!_hasToken && m_attackFrame >= m_attackInterval && _dist < _engageDistance)
	{
		_hasToken = TryEngage();

		if (m_action == Action::Retreat) return;
	}

	// 攻撃権を持ったまま、攻撃できずに長く待ったら、諦めて順番を返す
	if (_hasToken)
	{
		m_engageFrame += _deltaFrame;

		if (m_engageFrame > kEngageTimeoutFrame)
		{
			ReleaseAttackToken();
			_hasToken = false;

			m_attackFrame = m_attackInterval * KdRandom::GetFloat(kRetryMinRate, kRetryMaxRate);
		}
	}

	// 攻撃権を持たない敵は、守りの距離の範囲で、攻撃の順番を待つ
	// (守りの最中は、少し遠くへ離れても続ける。境目で、追跡と行き来しないように)
	const bool _isGuardRange = (m_action == Action::Guard) ? (_dist <= _guardExitDistance) : (_dist <= _guardMaxDistance);
	if (!_hasToken && _isGuardRange)
	{
		UpdateGuard(_toTargetDir, _dist, _deltaFrame);
		return;
	}

	m_action = Action::Chase;
	m_velocity = {};

	// 自分より前方(プレイヤーに近い側)に、既に足止めされている味方がいないかチェックする
	const bool _isBlockedByAlly = IsBlockedByAlly(_toTargetDir, _blockCheckRadius);

	// 攻撃権を持つ敵は止まる距離まで、持たない敵は守りの距離まで近づく
	const float _holdDistance = _hasToken ? _stopDistance : _guardMaxDistance;

	// 距離による停止条件に加えて、味方によるブロックも判定する
	const bool _isShouldMove = (_dist > _holdDistance) && (_dist < kSearchMaxDistance) && !_isBlockedByAlly;

	if (_isShouldMove)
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

		// 攻撃権を持っていて、攻撃できる距離まで来たら、通常攻撃を始める
		const bool _isInRange = _dist <= _stopDistance + kAttackStartMargin * m_bodyScale;

		if (_hasToken && _isInRange && m_attackFrame >= m_attackInterval)
		{
			PlayAnimation(kAnimAttack, false, kAttackBlend);

			m_isAttackBoxCreated = false;
			CreateAttackBox();
			m_isAttack = true;
		}
		else
		{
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
		_approachScale = CalcApproachScale(_dist, _stopDistance, _slowDownDistance);
	}

	m_pos += m_dir * kMoveSpeed * m_moveStartSpeed * _approachScale * _deltaFrame;
}

bool Ashigaru::TryEngage()
{
	if (!m_pEnemyManager) return false;

	if (!m_pEnemyManager->TryAcquireAttackToken(this))
	{
		// 取れなかった敵は、ばらばらのタイミングで再挑戦させる
		m_attackFrame = m_attackInterval * KdRandom::GetFloat(kRetryMinRate, kRetryMaxRate);
		return false;
	}

	m_isEngaged = true;
	m_engageFrame = 0.0f;

	// ときどき、ジャンプ攻撃にする(通常攻撃は、そのまま近づいて斬る)
	const bool _isJumpRoll = KdRandom::GetFloat(kRateMin, kRateMax) < m_param.jumpAttackRate;

	if (CanJumpAttack() && _isJumpRoll && m_pEnemyManager->TryAcquireJumpToken(this))
	{
		StartRetreat();
	}

	return true;
}

void Ashigaru::ReleaseAttackToken()
{
	m_isEngaged = false;
	m_engageFrame = 0.0f;

	if (m_pEnemyManager)
	{
		m_pEnemyManager->AttackTokenRelease(this);
	}
}

void Ashigaru::ResetAction()
{
	// 何もしていない(攻撃権も持っていない)なら、何もしない
	if (m_action == Action::Chase && !m_isEngaged) return;

	// ジャンプ攻撃の途中なら、攻撃を打ち切る
	if (IsJumpAction())
	{
		m_isAttack = false;
		m_attackFrame = 0;
		ResetAttackInterval();
	}

	m_action = Action::Chase;
	m_velocity = {};
	m_moveStartSpeed = 0.0f;
	m_dir = {};

	ReleaseAttackToken();
}

//=============================================================================
// 守り
//=============================================================================

void Ashigaru::UpdateGuard(const Math::Vector3& toTargetDir, float dist, float deltaFrame)
{
	if (m_action != Action::Guard)
	{
		m_action = Action::Guard;
		m_guardFrame = 0.0f;
		m_guardMove = GuardMove::Stand;

		// 守りから追いかけに戻るとき、追いかけ始めの待ち時間を、もう一度かけない
		m_searchRangeFrame = kSearchStartFrame;
	}

	m_moveStartSpeed = 0.0f;
	m_dir = {};

	// プレイヤーを向き続ける
	UpdateRotate(toTargetDir);

	// 一定時間ごとに、動きを選び直す
	m_guardFrame -= deltaFrame;
	if (m_guardFrame <= 0.0f)
	{
		PickGuardMove(dist);
	}

	const float _guardMin = kGuardMinDistance * m_bodyScale;
	const float _guardMid = kGuardMidDistance * m_bodyScale;
	const float _guardMax = kGuardMaxDistance * m_bodyScale;

	// 範囲の端まで来たら、それ以上は近づかない・離れない
	if (m_guardMove == GuardMove::Forward && dist <= _guardMin) m_guardMove = GuardMove::Stand;
	if (m_guardMove == GuardMove::Back && dist >= _guardMax) m_guardMove = GuardMove::Stand;

	// 横へ動くときは、守りの距離の真ん中へ、少しずつ戻す(円を描くように動かすため)
	const float _radial = std::clamp((dist - _guardMid) / (_guardMax - _guardMid), -kGuardRadialClamp, kGuardRadialClamp);
	// 左手座標系なので、前(toTargetDir)に対する右は (z, 0, -x)
	const Math::Vector3 _side(toTargetDir.z, 0.0f, -toTargetDir.x);
	const Math::Vector3 _radialMove = toTargetDir * _radial * kGuardRadialWeight;

	Math::Vector3 _moveDir = Math::Vector3::Zero;
	const char* _walkAnim = kAnimIdle;

	switch (m_guardMove)
	{
	case GuardMove::Left:		_moveDir = -_side + _radialMove;	_walkAnim = kAnimWalkLeft;		break;
	case GuardMove::Right:		_moveDir = _side + _radialMove;		_walkAnim = kAnimWalkRight;		break;
	case GuardMove::Forward:	_moveDir = toTargetDir;				_walkAnim = kAnimWalkFront;		break;
	case GuardMove::Back:		_moveDir = -toTargetDir;			_walkAnim = kAnimWalkBack;		break;
	default:																						break;
	}

	_moveDir.Normalize();

	if (m_guardMove == GuardMove::Stand)
	{
		PlayAnimation(kAnimIdle, true, kIdleBlend);
		m_animSpeed = kDefaultAnimSpeed;
	}
	else
	{
		m_isMove = true;

		PlayAnimation(_walkAnim, true, kWalkBlend);
		m_animSpeed = kGuardAnimSpeed;
	}

	MoveSmooth(_moveDir, m_param.guardSpeed, deltaFrame);
}

void Ashigaru::PickGuardMove(float dist)
{
	m_guardFrame = KdRandom::GetFloat(kGuardChangeFrameMin, kGuardChangeFrameMax);

	const float _guardMin = kGuardMinDistance * m_bodyScale;
	const float _guardMax = kGuardMaxDistance * m_bodyScale;

	for (int n = 0; n < kGuardPickTryMax; ++n)
	{
		const GuardMove _move = static_cast<GuardMove>(KdRandom::GetInt(0, static_cast<int>(GuardMove::Count) - 1));

		// 範囲の端では、そちらへは動かない
		if (_move == GuardMove::Forward && dist <= _guardMin) continue;
		if (_move == GuardMove::Back && dist >= _guardMax) continue;

		m_guardMove = _move;
		return;
	}

	m_guardMove = GuardMove::Stand;
}

//=============================================================================
// ジャンプ攻撃(後退 → 助走 → ジャンプ → 硬直)
//=============================================================================

void Ashigaru::StartRetreat()
{
	m_action = Action::Retreat;
	m_actionFrame = 0.0f;
	m_retreatDistance = KdRandom::GetFloat(kRetreatDistanceMin, kRetreatDistanceMax) * m_bodyScale;

	m_velocity = {};
	m_moveStartSpeed = 0.0f;
	m_dir = {};
}

void Ashigaru::UpdateRetreat(const Math::Vector3& toTargetDir, float dist, float deltaFrame)
{
	m_isMove = true;

	// プレイヤーを向いたまま、後ろへ下がる
	UpdateRotate(toTargetDir);

	PlayAnimation(kAnimWalkBack, true, kWalkBlend);
	m_animSpeed = kRetreatAnimSpeed;

	MoveSmooth(-toTargetDir, m_param.retreatSpeed, deltaFrame);

	m_actionFrame += deltaFrame;

	if (dist >= m_retreatDistance || m_actionFrame >= kRetreatTimeoutFrame)
	{
		StartDash();
	}
}

void Ashigaru::StartDash()
{
	m_action = Action::Dash;
	m_actionFrame = 0.0f;

	// 後退の速度(後ろ向き)を引き継がず、止まってから走り出す
	m_velocity = {};
}

void Ashigaru::UpdateDash(const Math::Vector3& toTargetDir, float dist, float deltaFrame)
{
	m_isMove = true;

	UpdateRotate(toTargetDir);

	PlayAnimation(kAnimRun, true, kRunBlend);
	m_animSpeed = kDashAnimSpeed;

	MoveSmooth(toTargetDir, m_param.dashSpeed, deltaFrame);

	m_actionFrame += deltaFrame;

	if (dist <= kJumpTakeoffDistance * m_bodyScale || m_actionFrame >= kDashTimeoutFrame)
	{
		StartJump();
	}
}

void Ashigaru::StartJump()
{
	m_action = Action::Jump;
	m_actionFrame = 0.0f;

	m_velocity = {};

	// 跳んでいる間は、被弾でひるまない(通常攻撃と同じ)
	m_isAttack = true;
	m_jumpPrevTime = 0.0f;

	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation(kAnimJumpAttack, false, kAttackBlend);
}

void Ashigaru::UpdateJump(const Math::Vector3& toTargetDir, float dist)
{
	m_isMove = true;

	UpdateRotate(toTargetDir);

	// アニメーションの残り時間で、着地点までを割って進む(着地するまで、プレイヤーの今の位置を追う)
	const float _animTime = m_upAnimator->GetTime();
	const float _remainTime = kJumpLandTime - m_jumpPrevTime;
	const float _step = (_remainTime > 0.0f) ? std::clamp((_animTime - m_jumpPrevTime) / _remainTime, 0.0f, 1.0f) : 1.0f;
	m_jumpPrevTime = _animTime;

	const float _landMove = std::max(dist - kJumpLandDistance * m_bodyScale, 0.0f);
	m_pos += toTargetDir * _landMove * _step;

	// 跳ぶ動き(高さ)は、JumpAttackアニメーションが持っているので、ここでは水平方向だけ動かす

	// 着地の時間を過ぎたら着地(アニメーションが終わってしまったときも、着地にする)
	if (_animTime >= kJumpLandTime || m_upAnimator->IsAnimationEnd())
	{
		Land();
	}
}

void Ashigaru::Land()
{
	m_action = Action::Recover;
	m_actionFrame = 0.0f;

	// 着地した瞬間に、判定と砂煙を出す
	CreateJumpAttackBox();

	const Math::Vector3 _dustPos = m_pos + Math::Vector3(0.0f, kDustOffsetY, 0.0f);
	SpriteEffectManager::Instance().Play(kDustEffectName, _dustPos, Math::Vector3(0.0f, kDustDirY, 0.0f));
}

void Ashigaru::UpdateRecover(float deltaFrame)
{
	m_isMove = false;

	m_actionFrame += deltaFrame;

	if (m_actionFrame >= m_param.recoverFrame)
	{
		FinishJumpAttack();
	}
}

void Ashigaru::FinishJumpAttack()
{
	m_action = Action::Chase;
	m_isAttack = false;

	m_attackFrame = 0;
	ResetAttackInterval();

	m_velocity = {};
	m_moveStartSpeed = 0.0f;
	m_dir = {};
	m_searchRangeFrame = 0.0f;

	// 通常の攻撃権と、ジャンプ攻撃の権利を返す
	ReleaseAttackToken();
}

void Ashigaru::CreateJumpAttackBox()
{
	const Math::Vector3 _atkPos = m_pos + m_mWorld.Forward() * kJumpAttackForwardOffset;

	// 体が大きい敵ほど、判定も大きくする
	const Math::Vector3 _boxSize = Math::Vector3(kJumpAttackHalfWidth, kJumpAttackHalfHeight, kJumpAttackHalfDepth) * m_bodyScale;

	const Math::Matrix _mAttackWorld = m_rotYMat * Math::Matrix::CreateTranslation(_atkPos);

	m_spAttack = std::make_shared<Attack>();
	m_spAttack->Init();
	m_spAttack->SetMatrix(_mAttackWorld, m_angle);
	m_spAttack->SetBoxSize(_boxSize);
	m_spAttack->SetTarget(m_wpTarget.lock());
	m_spAttack->SetHitType(KdCollider::Type::TypePlayerDamage);
	m_spAttack->SetHitStartFrame(0.0f);
	m_spAttack->SetHitFrame(kJumpAttackHitFrame);
	m_spAttack->SetAttackCnt(kNoCombo, kNoCombo, m_param.jumpAttackDamage);
	m_spAttack->SetEnableCnt(kJumpAttackEnableFrame);
}

void Ashigaru::CancelAttack()
{
	m_attackFrame = 0;
	ResetAttackInterval();
	m_spAttack = nullptr;
	m_isAttackBoxCreated = false;

	// ジャンプ攻撃の途中なら、空中で止まらないように、行動も打ち切る
	m_action = Action::Chase;
	m_velocity = {};
}

void Ashigaru::ResetAttackInterval()
{
	m_attackInterval = KdRandom::GetFloat(m_param.attackIntervalMin, m_param.attackIntervalMax);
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
	m_spAttack->SetAttackCnt(kNoCombo, kNoCombo, m_param.attackDamage);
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
