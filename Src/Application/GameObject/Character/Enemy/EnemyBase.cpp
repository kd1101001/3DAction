#include "EnemyBase.h"

#include "../../Scene/SceneManager.h"

#include "../Player/Player.h"
#include "../../../Action/Attack/Attack.h"

#include "../../../Action/Hit/KnockBack/HeavyKnockBack/HeavyKnockBack.h"
#include "../../../Action/Hit/KnockBack/LightKnockBack/LightKnockBack.h"
#include "../../../Action/Hit/KnockBack/KnockBackManager.h"

#include "../../../Editor/MapEditor/MapEditor.h"

#include "../../../GameSystem/SpriteEffect/SpriteEffectManager.h"

#include "EnemyManager/EnemyManager.h"

#include "../../../main.h"

void EnemyBase::Init()
{
	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_pos.y = kInitHeight;

	m_isAlive = true;

	static int s_nextSlot = 0;
	m_mapBumpSlot = s_nextSlot++;

	m_isKnockOutCntFlg = true;
}

void EnemyBase::PreUpdate()
{
	if (!m_isAlive)
	{
		if (m_isHitGround)
		{
			if (m_spKnockBack)
			{
				m_spKnockBack->SetExpired(true);
				m_spKnockBack = nullptr;
			}
			m_deadFrame += Application::Instance().GetDeltaFrame();
		}
	}

	if (!m_isAlive && IsFloatable())
	{
		m_ditherRate = std::clamp((m_deadFrame - kDitherStartFrame) / (kMaxDeadFrame - kDitherStartFrame), 0.0f, 1.0f);
	}

	if (m_deadFrame >= kMaxDeadFrame && IsRemoveOnDead())
	{
		m_isExpired = true;
	}
}

void EnemyBase::Update()
{
	// 強制ノックダウンは全ての行動より優先する
	if (m_isForcedKnockDown)
	{
		UpdateForcedKnockDown();
		return;
	}

	const float _deltaFrame = Application::Instance().GetDeltaFrame();

	// ====================================================
	// 攻撃を一度だけするフラグ
	// ====================================================
	if (m_isHitAttack)
	{
		if (m_upAnimator->IsAnimationEnd())
		{
			m_isHitAttack = false;
		}
	}

	// ====================================================
	// ノックバックが期限切れなら nullptr
	// ====================================================
	if (m_spKnockBack)
	{
		if (m_spKnockBack->IsExpired())
		{
			m_spKnockBack = nullptr;
		}
	}

	if (m_isKnockDown && m_isHitGround)
	{
		if (!m_isDustEffect)
		{
			// 煙のエフェクトを出す(アニメーションの切り替え時に一度だけ)
			if (m_upAnimator->GetAnimationName() != kAnimStandUp)
			{
				// 足元より少し上に、少し上向きに出す
				const Math::Vector3 _dustPos = m_pos + Math::Vector3(0.0f, kDustOffsetY, 0.0f);

				SpriteEffectManager::Instance().Play(kDustEffectName, _dustPos, Math::Vector3(0.0f, kDustDirY, 0.0f));
			}
			m_isDustEffect = true;
		}
	}

	if (!m_isAlive)
	{
		// 死亡アニメーションがまだ終わっていなければ再生を続ける
		if (!m_upAnimator->IsAnimationEnd())
		{
			UpdateSkeleton();
		}

		m_pos.y -= m_gravity * _deltaFrame;

		m_gravity += kGravityAccel * _deltaFrame;

		return;   // 重力・移動・スタンアップ判定などは行わない
	}

	// ====================================================
	// ボーン計算処理
	// ====================================================
	UpdateSkeleton();

	// ====================================================
	// 倒れて地面に着いたら、起き上がる
	// ====================================================
	if (m_isKnockDown && m_isHitGround)
	{
		PlayAnimation(kAnimStandUp, false, kStandUpBlend);

		if (m_upAnimator->IsAnimationEnd())
		{
			m_isKnockDown = false;
			m_isDustEffect = false;
		}
	}

	// 座標処理
	if (m_isFloating)
	{
		// 浮いている間は重力を掛けない(目標の高さまで上昇し、そこで静止する)
		const float _targetY = m_floatBaseY + m_floatHeight;
		if (m_pos.y < _targetY)
		{
			const float _riseSpeed = m_floatHeight / kFloatRiseFrame;
			m_pos.y = std::min(m_pos.y + _riseSpeed * _deltaFrame, _targetY);
		}
		m_gravity = 0.0f;   // 落下速度を溜めない

		m_floatTimer -= _deltaFrame;
		if (m_floatTimer <= 0.0f)
		{
			EndFloat();

			if (m_isDeathPending)
			{
				Die();   // 保留していた死亡を、浮遊が終わった時点で確定する
			}
		}
	}
	else
	{
		m_pos.y -= m_gravity * _deltaFrame;
		m_gravity += kGravityAccel * _deltaFrame;
	}
}

void EnemyBase::PostUpdate()
{
	if (m_pos.y <= 0)
	{
		m_pos.y = 0;
		m_isHitGround = (m_gravity >= 0.0f);
	}
	else
	{
		m_isHitGround = false;
	}

	// 浮遊中は地面に接していない扱いにし、地面への吸着もしない
	if (m_isFloating)
	{
		m_isHitGround = false;
	}

	if (m_isHitGround)
	{
		m_gravity = 0.0f;

		if (m_spKnockBack)
		{
			if (m_spKnockBack->IsAction())
			{
				m_spKnockBack->SetExpired(true);
			}
		}
	}

	if (m_spKnockBack)
	{
		MapEditor::Instance().ResolveWall(m_pos, kBumpRadius * m_bodyScale, kPushWallResolveRatio);
	}

	if (!m_isAlive) return;

	// ====================================================
	// Farランクかつ間引き対象フレームなら、押し返し判定自体を省略する
	// ====================================================
	if (m_lodTier == LodTier::Far && !m_isDoFullUpdateThisFrame)
	{
		return;
	}

	// ====================================================
	// 当たり判定：衝突
	// ====================================================
	const float _bumpRadius = kBumpRadius * m_bodyScale;

	KdCollider::SphereInfo _sphere;
	_sphere.m_sphere.Center = m_pos;
	_sphere.m_sphere.Radius = _bumpRadius;
	_sphere.m_sphere.Center.y += _bumpRadius;
	_sphere.m_type = KdCollider::TypeBump;

	// Near の敵だけキャッシュを更新する
	const bool _isKnockingBack = (m_spKnockBack && m_gravity < 0.0f);
	const bool _isNeedBump = m_isMove || _isKnockingBack;

	// ====================================================
	// 全オブジェクトではなく、周囲のグリッドから絞り込んだ相手とだけ判定
	// ====================================================
	if (_isNeedBump || m_lodTier == LodTier::Near)
	{
		SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);
	}

	if (_isNeedBump)
	{
		std::list<KdCollider::CollisionResult> _retBumpList;

		for (auto& wpObj : m_nearByBumpCache)
		{
			const std::shared_ptr<KdGameObject> _spObj = wpObj.lock();
			if (!_spObj) continue;
			if (_spObj.get() == this) continue;

			_spObj->Intersects(_sphere, &_retBumpList);
		}

		// ノックバック中は緩いしきい値、通常時は今まで通りのしきい値を使う
		const float _overlapThreshold = _isKnockingBack ? kKnockBackOverlapThreshold : kMinOverlap;

		for (auto& ret : _retBumpList)
		{
			if (ret.m_overlapDistance < _overlapThreshold) continue;

			HitBump(ret);
		}
	}

	// 体の大きい敵は、壁へのめり込みが目立つので、毎フレーム・全量で押し返す
	const bool _isLargeBody = m_bodyScale > kLargeBodyScale;
	const bool _isMapBumpFrame = _isLargeBody || (m_frameCount + m_mapBumpSlot) % kMapBumpInterval == 0;

	if (_isNeedBump && _isMapBumpFrame)
	{
		const float _resolveRatio = _isLargeBody ? kLargeWallResolveRatio : kWallResolveRatio;

		MapEditor::Instance().ResolveWall(m_pos, _bumpRadius, _resolveRatio);
	}
}

void EnemyBase::OnHit(const Math::Vector3& _hitDir, bool _isLastCombo, int _attackType, int dmg)
{
	if (m_isForcedKnockDown) return;
	if (!m_isAlive) return;

	// 攻撃してきた側(プレイヤー)の向きと逆へ、体を向ける
	if (auto _spPlayer = m_wpTarget.lock())
	{
		m_dir = _spPlayer->GetForwardDir();
		m_dir.Normalize();
		m_dir *= -1;
		UpdateRotate();
	}

	// player->GetLastCombo() / player->GetAttackType() を見に行かず、
	// 引数でそのまま受け取った確定値を使う
	const bool _isHeavyAttack = (_attackType == Attack::AttackType::heavy || _attackType == Attack::AttackType::finish);

	m_hp -= dmg;

	// 浮かせ・乱撃(空中コンボ)の判定は、死亡判定より先に行う
	// HPが0でも、空中コンボを続ける
	bool _isFloatHit = false;
	if (_attackType == Attack::AttackType::launch && IsFloatable())
	{
		StartFloat();
		_isFloatHit = true;
	}
	else if (_attackType == Attack::AttackType::finish && m_isFloating)
	{
		EndFloat();   // 浮遊を終わらせて、以降は通常のノックバック処理へ
	}
	else if (m_isFloating)
	{
		// 浮遊中に受けた攻撃は、ノックバックさせず空中に留める
		// 乱撃なら、浮遊時間も延長する
		if (_attackType == Attack::AttackType::flurry)
		{
			m_floatTimer = kFloatHoldFrame;

			PlayAnimation(kAnimHitBig, false, kFlurryBlend, KdRandom::GetFloat(kFlurryAnimSpeedMin, kFlurryAnimSpeedMax), 0, true);

			FlurryHitPos();
		}
		_isFloatHit = true;
	}

	// 死亡判定
	if (m_hp <= 0)
	{
		if (m_isFloating)
		{
			// 浮遊中は死亡を保留する(攻撃を受け続けられるようにする)
			m_hp = 0;
			m_isDeathPending = true;
		}
		else
		{
			Die();

			// 攻撃中に倒された場合は、攻撃を打ち切って通常の吹き飛びへ
			if (m_isAttack)
			{
				CancelAttack();
				m_isAttack = false;
			}
		}
	}

	// ====================================================
	// 吹き飛ばす方向
	// ====================================================
	Math::Vector3 _knockBackDir = _hitDir;
	_knockBackDir.y = 0.0f;

	if (!m_isAttack && !_isFloatHit)
	{
		std::shared_ptr<KnockBackBase> _spKnockBack = nullptr;

		if (!_isLastCombo && m_isAlive)
		{
			_spKnockBack = std::make_shared<LightKnockBack>();

			if (_hitDir != Math::Vector3::Zero)
			{
				_spKnockBack->SetKnockBackDir(_knockBackDir);
			}

			// 通常ヒットは「怯み」のみ。吹き飛ばさない
			ChangeKnockBack(_spKnockBack);
			PlayAnimation(kAnimHitSmall, false, kHitSmallBlend, 0, 0, true);
		}
		else
		{
			// 重い攻撃の最終段: 少し上方向を混ぜて吹き飛ばす
			_spKnockBack = std::make_shared<HeavyKnockBack>();

			// ノックダウンした
			m_isKnockDown = true;

			// 最終段だけ、攻撃タイプに応じて吹き飛ばし方を変える
			m_gravity = -(_isHeavyAttack ? kHeavyLaunchSpeed : kNormalLaunchSpeed);

			if (_hitDir != Math::Vector3::Zero)
			{
				_spKnockBack->SetKnockBackDir(_knockBackDir);
			}

			ChangeKnockBack(_spKnockBack);
			PlayAnimation(kAnimHitBig, false, kHitBigBlend);
		}
	}

	// ====================================================
	// ヒットエフェクトは、技のデータ(ComboData.json の Fx)に従って Attack 側で出す
	// ====================================================
	m_isHitAttack = true;
}

void EnemyBase::UpdateLod(const float _distSqFromPlayer, const int _frameCount)
{
	UpdateMeshLod(_distSqFromPlayer);

	m_frameCount = _frameCount;

	if (_distSqFromPlayer < kMidDistSq)
	{
		m_lodTier = LodTier::Near;
		m_isDoFullUpdateThisFrame = true;
	}
	else if (_distSqFromPlayer < kFarDistSq)
	{
		m_lodTier = LodTier::Mid;
		m_isDoFullUpdateThisFrame = (_frameCount % m_midProcessFrame) == 0;
	}
	else
	{
		m_lodTier = LodTier::Far;
		m_isDoFullUpdateThisFrame = (_frameCount % m_farProcessFrame) == 0;
	}
}

void EnemyBase::UpdateSkeleton()
{
	if (!m_spModel) return;

	// ========================================================
	// LODによって間引かれたフレームだけスキップする
	// スキップしたフレームは、直前のポーズがそのまま維持される
	// ========================================================
	if (!m_isDoFullUpdateThisFrame) return;

	// ========================================================
	// アニメーション更新
	// ========================================================
	m_upAnimator->AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
	m_spModel->CalcNodeMatrices();
}

void EnemyBase::PushTo(const Math::Vector3& newPos)
{
	m_pos = newPos;

	MapEditor::Instance().ResolveWall(m_pos, kBumpRadius * m_bodyScale, kPushWallResolveRatio);
}

void EnemyBase::UpdateWorldMatrix()
{
	m_mWorld = Math::Matrix::CreateScale(m_bodyScale) * m_rotYMat * Math::Matrix::CreateTranslation(m_pos);
}

void EnemyBase::HitBump(KdCollider::CollisionResult& _ret)
{
	_ret.m_hitDir.y = 0;
	_ret.m_hitDir.Normalize();

	// めり込んだ分だけ、補正係数をかけて押し返す(一気に解決しない)
	// 座標 += 当たった方向 * ( めり込み距離 * 補正係数 )
	m_pos += _ret.m_hitDir * (_ret.m_overlapDistance * kBumpResolveRatio);
}

bool EnemyBase::IsBlockedByAlly(const Math::Vector3& toTargetDir, float checkRadius) const
{
	for (const auto& wpObj : m_nearByBumpCache)
	{
		const auto _spObj = wpObj.lock();
		if (!_spObj || _spObj.get() == this) continue;

		Math::Vector3 _toAlly = _spObj->GetPos() - m_pos;

		// 近すぎない味方は無視(遠くの味方は関係ない)
		if (_toAlly.Length() > checkRadius) continue;

		_toAlly.Normalize();

		// 自分→味方の方向が、自分→プレイヤーの方向とどれだけ近いか(内積)
		// 1.0に近いほど「ほぼ真正面」、0は「真横」、負は「後ろ」
		if (toTargetDir.Dot(_toAlly) > kForwardThreshold)
		{
			return true;
		}
	}

	return false;
}

float EnemyBase::CalcApproachScale(float dist, float stopDist, float slowDist)
{
	// 減速を始める距離と止まる距離が同じなら、止まる距離の手前では速度0
	const float _slowRange = slowDist - stopDist;
	if (_slowRange <= 0.0f) return 0.0f;

	return std::clamp((dist - stopDist) / _slowRange, 0.0f, 1.0f);
}

void EnemyBase::AccelerateMoveStart(float deltaFrame)
{
	m_moveStartSpeed += kMoveStartAccelAdd * deltaFrame;
	m_moveStartSpeed *= std::pow(kMoveStartAccelMul, deltaFrame);

	m_moveStartSpeed = std::min(m_moveStartSpeed, kMoveStartSpeedMax);
}

void EnemyBase::StartForcedKnockDown()
{
	if (m_isForcedKnockDown) return;

	// 浮遊中に死亡が保留されていた敵は、通常の死亡処理に任せる
	if (m_isDeathPending)
	{
		EndFloat();	// 中でDie()が呼ばれる
		return;
	}

	m_isForcedKnockDown = true;

	if (m_pEnemyManager)
	{
		m_pEnemyManager->AttackTokenRelease(this);
	}

	// ノックバック・浮遊・被弾状態を破棄
	if (m_spKnockBack)
	{
		m_spKnockBack->SetExpired(true);
		m_spKnockBack = nullptr;
	}
	m_isFloating = false;
	m_isHitAttack = false;
	m_isMove = false;
	m_moveStartSpeed = 0.0f;
	m_dir = {};
	m_gravity = 0.0f;

	// 攻撃中なら中断
	CancelAttack();
	m_isAttack = false;

	// 以降は攻撃を受けない(Die()と同じ)
	SetHitType(KdCollider::Type::TypeNone);

	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation(kAnimKnockDown, true, kKnockDownBlend);
}

void EnemyBase::SetEventHold(bool isHold)
{
	if (m_isEventHold == isHold) return;

	m_isEventHold = isHold;
	if (!isHold) return;

	// 出ている攻撃を取り消し、攻撃権を返す
	CancelAttack();
	m_isAttack = false;
	m_isMove = false;
	m_moveStartSpeed = 0.0f;

	if (m_pEnemyManager)
	{
		m_pEnemyManager->AttackTokenRelease(this);
	}
}

void EnemyBase::HoldForEvent()
{
	m_isMove = false;
	m_moveStartSpeed = 0.0f;

	PlayAnimation(kAnimIdle, true, kIdleBlend);
}

void EnemyBase::SetEnemyManager(EnemyManager* pEnemyManager)
{
	if (!pEnemyManager) return;

	m_pEnemyManager = pEnemyManager;
}

void EnemyBase::ChangeKnockBack(const std::shared_ptr<KnockBackBase>& _newKnockBack)
{
	if (m_spKnockBack)
	{
		m_spKnockBack->SetExpired(true);
	}
	m_spKnockBack = _newKnockBack;
	m_spKnockBack->SetPos(m_pos);

	if (auto _spPlayer = m_wpTarget.lock())
	{
		m_spKnockBack->SetPlayerPos(_spPlayer->GetPos());
		m_spKnockBack->SetPlayerForWardDir(_spPlayer->GetForwardDir());

		// ノックバック速度は、プレイヤーの現在の攻撃(段)から取得する
		m_spKnockBack->SetSpeed(_spPlayer->GetKnockBackSpeed());
	}

	KnockBackManager::Instance().AddKnockBack(m_spKnockBack);
}

void EnemyBase::UpdateRotate()
{
	UpdateRotate(m_dir);
}

void EnemyBase::MoveSmooth(const Math::Vector3& moveDir, float speed, float deltaFrame)
{
	// 動きたい速度との差を、1フレームに変えられる量だけ埋める
	Math::Vector3 _diff = moveDir * speed - m_velocity;

	const float _maxStep = kMoveAccel * deltaFrame;
	const float _diffLength = _diff.Length();

	if (_diffLength > _maxStep)
	{
		_diff *= _maxStep / _diffLength;
	}

	m_velocity += _diff;
	m_pos += m_velocity * deltaFrame;
}

void EnemyBase::UpdateRotate(const Math::Vector3& faceDir)
{
	// 向きたい方向
	const Math::Vector3 _toDir = faceDir;

	// 方向ベクトルがゼロベクトルの場合は回転処理を行わない
	if (faceDir == Math::Vector3::Zero)
	{
		return;
	}

	// 内積を求める
	Math::Vector3 _forward = m_mWorld.Forward();
	_forward.Normalize();

	// cos(なす角)。誤差で ±1 を超えるとacosがNaNになるので、範囲に収める
	const float _dot = std::clamp(_forward.Dot(_toDir), -1.0f, 1.0f);

	// 角度を出す(度)
	float _angle = DirectX::XMConvertToDegrees(acosf(_dot));

	// 求めた角度が少しでもあるなら
	if (_angle >= kTurnMinAngle)
	{
		// 回転角度の上限を設定
		_angle = std::min(_angle, kTurnMaxAngle);

		const float _turn = _angle * Application::Instance().GetDeltaFrame();

		// 外積：２つのベクトルに対し垂直なベクトルを算出
		const Math::Vector3 _cross = m_mWorld.Forward().Cross(_toDir);

		if (_cross.y >= 0)
		{
			// 外積が上を向いている
			m_angle += _turn;
			if (m_angle > kFullCircle)
			{
				m_angle -= kFullCircle;
			}
		}
		else
		{
			// 外積が下を向いている
			m_angle -= _turn;
			if (m_angle < -kFullCircle)
			{
				m_angle += kFullCircle;
			}
		}
	}

	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}

void EnemyBase::StartFloat()
{
	// 進行中のノックバック(水平移動)は打ち切る
	if (m_spKnockBack)
	{
		m_spKnockBack->SetExpired(true);
		m_spKnockBack = nullptr;
	}

	if (m_pEnemyManager)
	{
		m_pEnemyManager->AttackTokenRelease(this);
	}

	if (m_isAttack)
	{
		CancelAttack();
		m_isAttack = false;
	}

	if (!m_isFloating)
	{
		m_floatBaseY = m_pos.y;   // 浮かされる前の高さを覚える
		m_floatHeight = KdRandom::GetFloat(kFloatHeightMin, kFloatHeightMax);
	}

	m_isFloating = true;
	m_floatTimer = kFloatHoldFrame;
	m_isKnockDown = true;         // AIを止め、着地後はStandUpで復帰させる(既存の仕組み)
	m_gravity = 0.0f;

	PlayAnimation(kAnimHitBig, false, kHitBigBlend, 0, 0, true);
}

void EnemyBase::EndFloat()
{
	m_isFloating = false;
	m_gravity = 0.0f;
	PlayAnimation(kAnimHitBig, false, kHitBigBlend, kEndFloatStartTime, 0, true);

	if (m_isDeathPending)
	{
		Die();   // 保留していた死亡を確定する
	}
}

void EnemyBase::Die()
{
	m_isAlive = false;
	m_isFloating = false;
	m_isDeathPending = false;
	Clear();
	SetHitType(KdCollider::Type::TypeNone);

	if (m_pEnemyManager)
	{
		m_pEnemyManager->AttackTokenRelease(this);
	}

	Math::Vector3 _pos = m_pos;
	_pos.y += kDeathEffectOffsetY;
	SpriteEffectManager::Instance().Play(kDeathEffectName, _pos, Math::Vector3(0.0f, kDeathEffectDirY, 0.0f));
}

void EnemyBase::FlurryHitPos()
{
	m_pos +=
	{
		KdRandom::GetFloat(-kFlurryShake, kFlurryShake),
			KdRandom::GetFloat(-kFlurryShake, kFlurryShake),
			KdRandom::GetFloat(-kFlurryShake, kFlurryShake),
	};
}

void EnemyBase::UpdateMeshLod(float distSqFromPlayer)
{
	// 遠くなったら、段階を上げる(より低ポリにする)
	while (m_meshLod < kMeshLodMax)
	{
		const float _dist = kMeshLodDist[m_meshLod];
		if (distSqFromPlayer <= _dist * _dist) { break; }
		++m_meshLod;
	}

	// 近づいたら、段階を下げる(ヒステリシス分だけ手前で戻す)
	while (m_meshLod > 0)
	{
		const float _dist = kMeshLodDist[m_meshLod - 1] - kMeshLodHysteresis;
		if (distSqFromPlayer >= _dist * _dist) { break; }
		--m_meshLod;
	}
}

void EnemyBase::UpdateForcedKnockDown()
{
	// アニメーション
	UpdateSkeleton();

	// 空中にいたら落下させる(接地はPostUpdateで処理される)
	const float _deltaFrame = Application::Instance().GetDeltaFrame();
	m_pos.y -= m_gravity * _deltaFrame;
	m_gravity += kGravityAccel * _deltaFrame;
}
