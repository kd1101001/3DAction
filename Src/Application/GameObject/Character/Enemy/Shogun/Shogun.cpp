#include "Shogun.h"

#include "../Formation/FormationPlacement.h"

#include "../../Player/Player.h"

#include "../../../../Scene/SceneManager.h"

#include "../../../../Editor/MapEditor/MapEditor.h"

#include "../../../../../Framework/Shader/ColorShapeManager.h"

#include "../../../Weapon/Sword/Sword.h"

#include "../../../../Action/Attack/Attack.h"

#include "../../../../Action/Hit/KnockBack/HeavyKnockBack/HeavyKnockBack.h"
#include "../../../../Action/Hit/KnockBack/LightKnockBack/LightKnockBack.h"
#include "../../../../Action/Hit/KnockBack/KnockBackManager.h"

#include "../../../../GameSystem/Decal/DecalManager.h"
#include "../../../../GameSystem/SpriteEffect/SpriteEffectManager.h"

#include "../../../../main.h"

void Shogun::Init()
{
	EnemyBase::Init();

	m_bodyScale = GetEnemyBodyScale(EnemyType::Shogun);

	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypeDamage;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Enemy", Math::Vector3::Zero, kBumpRadius, m_hitType);

	// アニメーションの再生
	PlayAnimation(kAnimIdle, true, kIdleBlend);

	m_isFindPlayer = false;
}

void Shogun::Update()
{
	// マップエディターを開いている間は動かさない
	if (!MapEditor::Instance().IsExpired()) return;

	// ノックダウンは追跡・攻撃より優先する
	if (m_isForcedKnockDown)
	{
		EnemyBase::Update();	// KnockDownの再生と落下だけ行う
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
		ChaseTarget();
	}

	// ----------------------------------------------------
	// ベースの更新処理
	// ----------------------------------------------------
	EnemyBase::Update();

	// ----------------------------------------------------
	// 攻撃
	// ----------------------------------------------------
	if (m_isAlive)
	{
		UpdateMist();

		if (m_isAttack)
		{
			m_attackFrame = 0;

			if (m_attackKind == AttackKind::Normal)
			{
				AttackAction();
			}
			else if (m_attackKind == AttackKind::Forward)
			{
				ForwardAttack();
			}
			else
			{
				RotationAttack();
			}

			if (m_upAnimator->IsAnimationEnd())
			{
				m_attackKind = AttackKind::None;

				m_animSpeed = kDefaultAnimSpeed;

				ClearColorShape();

				m_spAttack = nullptr;
				m_isAttackHitCreated = false;

				m_isAttack = false;
				m_isHitAttack = false;

				// アニメーションの再生
				PlayAnimation(kAnimIdle, true, kIdleBlend);
			}

			if (auto _spSword = m_wpSword.lock())
			{
				_spSword->AddTrailPoint();
			}
		}
		else
		{
			AttackManager();
		}
	}
	else if (m_isAttack)
	{
		m_isAttack = false;
		m_attackKind = AttackKind::None;
		ClearColorShape();
		m_spAttack = nullptr;
	}

	// ----------------------------------------------------
	// ターゲットの距離が回転攻撃範囲外になったら攻撃カウントをリセット
	// ----------------------------------------------------
	if (m_targetDistance > kRotationAttackDistance)
	{
		m_attackCnt = 0;
	}

	// ====================================================
	// 行列
	// ====================================================
	UpdateWorldMatrix();
}

void Shogun::PostUpdate()
{
	// ====================================================
	// 当たり判定：レイ
	// ====================================================
	KdCollider::RayInfo _ray;
	_ray.m_pos = m_pos;
	_ray.m_pos.y += kStepHeight;
	_ray.m_dir = Math::Vector3::Down;
	_ray.m_range = m_gravity + kStepHeight;
	_ray.m_type = KdCollider::TypeGround;

	// レイに当たったオブジェクト情報を格納するリスト
	std::list<KdCollider::CollisionResult> _retRayList;

	// 全オブジェクトと当たり判定を行う
	for (auto& obj : SceneManager::Instance().GetGroundObjList())
	{
		obj->Intersects(_ray, &_retRayList);
	}

	// レイに当たったリストから一番近いオブジェクトを探す
	float _maxOverLap = 0;
	Math::Vector3 _hitPos;
	m_isHitGround = false;

	for (auto& ret : _retRayList)
	{
		// レイを遮断しオーバーした長さが一番長いものを探す
		if (_maxOverLap < ret.m_overlapDistance)
		{
			_maxOverLap = ret.m_overlapDistance;
			_hitPos = ret.m_hitPos;
			m_isHitGround = true;
		}
	}

	if (m_isHitGround)
	{
		// 当たっていたら当たった座標を自分の座標にセット
		m_pos = _hitPos;
		m_gravity = 0.0f;

		if (m_spKnockBack)
		{
			if (m_spKnockBack->IsAction())
			{
				m_spKnockBack->SetExpired(true);   // ここでノックバックを終了させている
			}
		}
	}

	// ====================================================
	// 当たり判定：衝突
	// -----
	// 敵の押しのけ
	// 壁の当たり判定
	// ====================================================
	KdCollider::SphereInfo _sphere;
	_sphere.m_sphere.Radius = kBumpRadius;
	_sphere.m_sphere.Center = m_pos;
	_sphere.m_sphere.Center.y += kBumpRadius;
	_sphere.m_type = KdCollider::TypeBump;

	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	// このフレームで押している敵がいたかどうかをリセットしてから判定する
	m_isPushingEnemy = false;

	for (auto& wpObj : m_nearByBumpCache)
	{
		const std::shared_ptr<KdGameObject> _spObj = wpObj.lock();
		if (!_spObj) continue;
		if (_spObj.get() == this) continue;

		std::list<KdCollider::CollisionResult> _singleRet;

		if (_spObj->Intersects(_sphere, &_singleRet))
		{
			for (auto& ret : _singleRet)
			{
				if (ret.m_overlapDistance < kMinOverlap) continue;

				// 自分ではなく、相手(敵)を押しのける
				PushOther(_spObj, ret);

				// 押しているフラグを立てる
				m_isPushingEnemy = true;
			}
		}
	}

	// 壁
	MapEditor::Instance().ResolveWall(m_pos, kBumpRadius, kWallResolveRatio);

	// 前方に敵がいるかどうかを判定する
	CheckEnemyAhead();
}

void Shogun::Clear()
{
	ClearColorShape();
}

void Shogun::ChaseTarget()
{
	const auto _spTarget = m_wpTarget.lock();

	if (_spTarget && _spTarget->IsDefeated())
	{
		return;
	}
	if (m_isHitAttack) return;
	if (m_isAttack) return;

	// 移動フラグの初期化
	m_isMove = false;

	if (!_spTarget) return;

	const float _deltaFrame = Application::Instance().GetDeltaFrame();

	const Math::Vector3 _toTarget = _spTarget->GetPos() - m_pos;
	m_targetDistance = _toTarget.Length();

	// 突進の最大距離まで近づいたら、プレイヤーの方を向く
	if (m_targetDistance < kDashMaxDistance)
	{
		m_dir = _toTarget;
		m_dir.Normalize();

		UpdateRotate();
	}

	// 自分より前方(プレイヤーに近い側)に、既に足止めされている味方がいないかチェックする
	Math::Vector3 _toTargetDir = _toTarget;
	_toTargetDir.Normalize();
	const bool _isBlockedByAlly = IsBlockedByAlly(_toTargetDir, kBlockCheckRadius);

	// 距離による停止条件に加えて、味方によるブロックも判定する
	const bool _isShouldMove = (m_targetDistance > kStopDistance) && (m_targetDistance < kDashMaxDistance) && !_isBlockedByAlly;

	if (_isShouldMove)
	{
		m_isMove = true;
		m_isFindPlayer = true;

		// アニメーションの再生
		PlayAnimation(kAnimRun, true, kRunBlend);

		m_animSpeed = kDefaultAnimSpeed;

		// 移動方向と現在の向きの差が小さい場合、移動開始時の速度を上げる
		const Math::Vector3 _dirGap = m_dir - m_mWorld.Forward();
		if (_dirGap.Length() < kTurnDirThreshold)
		{
			AccelerateMoveStart(_deltaFrame);
		}
	}
	else
	{
		m_animSpeed = kDefaultAnimSpeed;
		m_moveStartSpeed = 0.0f;

		// 止まったら待機に戻す(見失った・止まる距離に着いた・味方に塞がれた、のどれでも)
		PlayAnimation(kAnimIdle, true, kIdleBlend);
	}

	// 止まる距離に近づくほど、moveStartSpeedとは別に速度を落とす
	// (減速を始める距離を切ってから徐々に0に近づけることで、止まる直前の急な突っ込み=オーバーシュートを防ぐ)
	float _approachScale = 1.0f;
	if (m_targetDistance < kSlowDownDistance)
	{
		_approachScale = CalcApproachScale(m_targetDistance, kStopDistance, kSlowDownDistance);
	}

	m_pos += m_dir * kMoveSpeed * m_moveStartSpeed * _approachScale * _deltaFrame;
}

void Shogun::PushOther(const std::shared_ptr<KdGameObject>& _target, KdCollider::CollisionResult& _ret)
{
	_ret.m_hitDir.y = 0;
	_ret.m_hitDir.Normalize();

	// m_hitDirは「相手(敵)から見て、判定を呼んだ側(自分)がいる方向」のはずなので、
	// 敵を押しのけるには"逆方向"(-m_hitDir)へ敵を動かす
	const Math::Vector3 _pushDir = -_ret.m_hitDir;

	const Math::Vector3 _newPos = _target->GetPos() + _pushDir * (_ret.m_overlapDistance * kPushResolveRatio);

	// 敵は、動かしたあとに壁へ押し戻す(止まっている敵が壁にめり込まないように)
	if (const auto _spEnemy = std::dynamic_pointer_cast<EnemyBase>(_target))
	{
		_spEnemy->PushTo(_newPos);
		return;
	}

	_target->SetPos(_newPos);
}

void Shogun::CheckEnemyAhead()
{
	m_isPlayerAhead = false;

	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	Math::Vector3 _forwardDir = m_mWorld.Forward();
	_forwardDir.Normalize();

	for (auto& wpObj : m_nearByBumpCache)
	{
		const std::shared_ptr<KdGameObject> _spObj = wpObj.lock();
		if (!_spObj) continue;
		if (!(_spObj->GetHitType() & KdCollider::Type::TypePlayer)) continue;

		Math::Vector3 _toObj = _spObj->GetPos() - m_pos;

		if (_toObj.Length() > kFrontCheckDistance) continue;

		_toObj.Normalize();

		// 自分の前方方向と、相手への方向がどれだけ近いか(内積)
		if (_forwardDir.Dot(_toObj) > kFrontCheckDotThreshold)
		{
			m_isPlayerAhead = true;
			break;
		}
	}
}

void Shogun::ClearColorShape()
{
	if (m_colorShapeID >= 0)
	{
		ColorShapeManager::Instance().RemoveShape(m_colorShapeID);
		m_colorShapeID = -1;
	}
}

float Shogun::GetDegAngY() const
{
	const Math::Vector3 _fwd = m_mWorld.Forward();

	return DirectX::XMConvertToDegrees(atan2f(_fwd.x, _fwd.z));
}

void Shogun::CancelAttack()
{
	ClearColorShape();			// 予告の表示を消す
	m_spAttack = nullptr;		// 攻撃判定を破棄(Updateされないのでダメージも出ない)
	m_isAttackHitCreated = false;
	m_attackKind = AttackKind::None;
	m_attackFrame = 0.0f;
	m_animSpeed = kDefaultAnimSpeed;
	m_isAttack = false;
}

void Shogun::AttackAction()
{
	// アニメーションの再生
	PlayAnimation(kAnimAttack, false, kAttackBlend);

	if (m_colorShapeID < 0)
	{
		m_warnDepth = 0.0f;
		m_isAttackHitCreated = false;
		m_isAttackSEDone = false;
		m_colorShapeID = ColorShapeManager::Instance().AddBox(m_pos, kWarnBoxWidth, kNormalWarnDepth, m_rotYMat);
	}

	// ブレンドが終わったら、SEを1回だけ鳴らす
	if (!m_isAttackSEDone && !m_upAnimator->IsBlendTime())
	{
		m_isAttackSEDone = true;
		PlayAttackSE(kNormalAttackSEPath, kSEVolume);
	}

	// 予告ボックスを、少しずつ奥へ伸ばす
	m_warnDepth = std::min(m_warnDepth + kNormalWarnGrowPerFrame * Application::Instance().GetDeltaFrame(), kNormalWarnDepth);
	ColorShapeManager::Instance().SetBoxDepth(m_colorShapeID, m_warnDepth);

	Math::Vector3 _efkPos = m_pos;
	_efkPos.y += kNormalEfkHeight;
	_efkPos += m_mWorld.Forward() * kNormalEfkForward;

	const float _time = m_upAnimator->GetTime();

	// 判定は「この時間を過ぎたら」1回だけ出す。
	// 窓(時間の幅)で判定すると、フレームが飛んだときに通り過ぎて出なくなるため
	if (!m_isAttackHitCreated && _time >= kNormalHitStartTime)
	{
		m_isAttackHitCreated = true;
		CreateNormalAttackHit(_efkPos);
	}

	if (_time >= kNormalHitStartTime && _time < kNormalBlurEndTime)
	{
		KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(kNormalBlurFrame);
		KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(kNormalChromaFrame);
	}

	if (auto _spAttackEfk = m_wpAttackEfk.lock())
	{
		const Math::Matrix _mWorld =
			m_rotYMat * Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(kEfkYawFlip)) *
			Math::Matrix::CreateTranslation(_efkPos);
		_spAttackEfk->SetWorldMatrix(_mWorld);
	}

	UpdateAttackHit();
}

void Shogun::CreateNormalAttackHit(const Math::Vector3& efkPos)
{
	const Math::Vector3 _atkPos = m_pos + m_mWorld.Forward() * kNormalHitForward;

	const Math::Matrix _mAttackWorld = m_rotYMat * Math::Matrix::CreateTranslation(_atkPos);

	m_spAttack = std::make_shared<Attack>();
	m_spAttack->Init();
	m_spAttack->SetMatrix(_mAttackWorld, m_angle);
	m_spAttack->SetBoxSize(Math::Vector3(kNormalHitHalfWidth, kNormalHitHalfHeight, kNormalHitHalfDepth));
	m_spAttack->SetTarget(m_wpTarget.lock());
	m_spAttack->SetHitType(KdCollider::Type::TypePlayerDamage);
	m_spAttack->SetHitStartFrame(kNormalHitStartFrame);
	m_spAttack->SetHitFrame(kNormalHitFrame);
	m_spAttack->SetAttackCnt(kNoCombo, kNoCombo, kNormalDamage);
	m_spAttack->SetEnableCnt(kNormalEnableFrame);

	m_wpAttackEfk = KdEffekseerManager::GetInstance().Play(kNormalEfkPath, efkPos);

	// 地面の割れ目
	const auto _spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(kGroundFissureTexKey));
	const Math::Vector3 _decalPos = m_pos + m_mWorld.Forward() * kNormalDecalForward;
	DecalManager::Instance().AddDecal(_decalPos, _spTex, kNormalDecalSize);
}

void Shogun::ForwardAttack()
{
	// アニメーションの再生
	PlayAnimation(kAnimForwardAttack, false, kAttackBlend);

	// m_mWorldは拡大を含むので、必ず正規化する
	Math::Vector3 _forward = m_mWorld.Forward();
	_forward.y = 0.0f;
	_forward.Normalize();

	if (m_colorShapeID < 0)
	{
		m_dashStartPos = m_pos;
		m_isAttackHitCreated = false;
		m_isDashDone = false;
		m_dashDistance = std::clamp(m_targetDistance, kDashMinDistance, kDashMaxDistance);
		m_dashDistance = LimitDashDistance(m_dashDistance);
		m_baseDepth = m_dashDistance + kDashLaneMargin;
		m_colorShapeID = ColorShapeManager::Instance().AddBox(m_pos, kWarnBoxWidth, m_baseDepth, m_rotYMat);

		m_forwardAttackElapsed = 0.0f;

		m_wpForwardAttackEfk = KdEffekseerManager::GetInstance().Play(kDashEfkPath, m_pos, kDashEfkScale);

		m_isAtkBumpEfk = false;
		m_isAttackSEDone = false;
	}

	// ブレンドが終わったら、SEを1回だけ鳴らす
	if (!m_isAttackSEDone && !m_upAnimator->IsBlendTime())
	{
		m_isAttackSEDone = true;
		PlayAttackSE(kDashAttackSEPath, kSEVolume);
	}

	Math::Vector3 _efkPos = m_pos;
	_efkPos.y += kDashEfkHeight;

	// 予告ボックスを、少しずつ奥へ伸ばす
	m_forwardAttackElapsed += Application::Instance().GetDeltaFrame();
	const float _warnProgress = std::clamp(m_forwardAttackElapsed / kDashWarnGrowFrame, 0.0f, 1.0f);
	ColorShapeManager::Instance().SetBoxDepth(m_colorShapeID, m_baseDepth * _warnProgress);

	const float _time = m_upAnimator->GetTime();

	// 突進が始まったら、経路全体にボックス判定を出す
	if (!m_isAttackHitCreated && _time > kDashStartTime)
	{
		if (const auto _spPlayer = m_wpTarget.lock())
		{
			m_isAttackHitCreated = true;

			// 予告ボックスと同じ長さ(m_baseDepth = 突進距離 + 余裕)
			const float _laneLength = m_baseDepth;

			// 突進開始位置から前方へ _laneLength 伸びるボックスの中心
			Math::Vector3 _center = m_dashStartPos + _forward * (_laneLength * 0.5f);
			_center.y += kDashHitHeight;

			m_spAttack = std::make_shared<Attack>();
			m_spAttack->Init();
			m_spAttack->SetHitType(KdCollider::Type::TypePlayerDamage);
			m_spAttack->SetTarget(_spPlayer);
			m_spAttack->SetPlayerPos(m_dashStartPos);
			m_spAttack->SetMatrix(m_rotYMat, m_angle);   // 向きだけを使う(平行移動は0)
			m_spAttack->SetBoxSize(Math::Vector3(kDashHitWidth * 0.5f, kDashHitHeight, _laneLength * 0.5f));
			m_spAttack->SetBoxOffset(_center);            // ボックスの中心をワールド座標で直接指定
			m_spAttack->SetHitStartFrame(0.0f);
			m_spAttack->SetHitFrame(kDashHitFrame);
			m_spAttack->SetAttackCnt(kNoCombo, kNoCombo, kDashDamage);
			m_spAttack->SetEnableCnt(static_cast<int>(kDashHitFrame) + kEnableMarginFrame);
		}
	}

	Math::Vector3 _bumpEfkPos = m_pos;
	_bumpEfkPos.y += kDashBumpEfkHeight;
	_bumpEfkPos += m_mWorld.Forward() * kDashBumpEfkForward;

	if (!m_upAnimator->IsBlendTime())
	{
		if (!m_isAtkBumpEfk)
		{
			m_wpForwardAttackBumpEfk = KdEffekseerManager::GetInstance().Play(kDashBumpEfkPath, _bumpEfkPos);

			m_isAtkBumpEfk = true;
		}
	}

	// 突進: 速度を積み上げるのではなく、進行割合から絶対位置を直接計算する
	// 窓を通り過ぎても、最終位置までは必ず動かす(フレームが飛んでも、途中で止まらない)
	if (_time > kDashStartTime && !m_isDashDone)
	{
		const float _dashProgress = std::clamp((_time - kDashStartTime) / (kDashEndTime - kDashStartTime), 0.0f, 1.0f);

		m_pos = m_dashStartPos + _forward * m_dashDistance * _dashProgress;

		if (_dashProgress < 1.0f)
		{
			m_animSpeed = kDashAnimSpeed;

			KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(kDashBlurFrame);
			KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(kDashChromaFrame);
		}
		else
		{
			m_animSpeed = kDefaultAnimSpeed;
			m_isDashDone = true;
		}
	}
	else
	{
		m_animSpeed = kDefaultAnimSpeed;
	}

	if (auto _spForwardAttackEfk = m_wpForwardAttackEfk.lock())
	{
		const Math::Matrix _mWorld =
			Math::Matrix::CreateScale(kDashEfkScale) *
			Math::Matrix::CreateTranslation(_efkPos);
		_spForwardAttackEfk->SetWorldMatrix(_mWorld);
	}
	if (auto _spForwardAttackBumpEfk = m_wpForwardAttackBumpEfk.lock())
	{
		const Math::Matrix _mWorld =
			m_rotYMat * Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(kEfkYawFlip)) *
			Math::Matrix::CreateTranslation(_bumpEfkPos);
		_spForwardAttackBumpEfk->SetWorldMatrix(_mWorld);
	}

	UpdateAttackHit();
}

void Shogun::RotationAttack()
{
	// アニメーションの再生
	PlayAnimation(kAnimRotationAttack, false, kAttackBlend, kRotationStartTime);

	if (m_colorShapeID < 0)
	{
		m_warnRadius = 0.0f;
		m_isAttackHitCreated = false;
		m_isRotationDecalDone = false;
		m_colorShapeID = ColorShapeManager::Instance().AddSphere(m_pos, kRotationAttackDistance);

		Math::Vector3 _efkPos = m_pos;
		_efkPos.y += kRotationEfkHeight;

		m_wpRotationAttackEfk = KdEffekseerManager::GetInstance().Play
		(
			kRotationEfkPath,
			_efkPos,
			kRotationEfkScale,
			kRotationEfkSpeed
		);

		m_isRotationSparkDone = false;
		m_isAttackSEDone = false;
	}

	if (!m_upAnimator->IsBlendTime())
	{
		// ブレンドが終わったら、SEを1回だけ鳴らす
		if (!m_isAttackSEDone)
		{
			m_isAttackSEDone = true;
			PlayAttackSE(kRotationAttackSEPath, kSEVolume);
		}

		if (!m_isRotationSparkDone)
		{
			ReserveRotationSparks();

			m_isRotationSparkDone = true;
		}

		UpdateRotationSparks();
	}

	// 予告の円を、少しずつ広げる
	m_warnRadius = std::min(m_warnRadius + kRotationWarnGrowPerFrame * Application::Instance().GetDeltaFrame(), kRotationAttackDistance);
	ColorShapeManager::Instance().SetSphereRadius(m_colorShapeID, m_warnRadius);

	const float _time = m_upAnimator->GetTime();

	if (_time >= kRotationDecalStartTime)
	{
		// 地面の割れ目は1回だけ出す
		if (!m_isRotationDecalDone)
		{
			m_isRotationDecalDone = true;

			const auto _spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(kGroundFissureTexKey));
			DecalManager::Instance().AddDecal(m_pos, _spTex, kRotationDecalSize);
		}

		if (_time < kRotationBlurEndTime)
		{
			KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(kRotationBlurFrame);
			KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(kRotationChromaFrame);
		}
	}

	// スピンが始まる時間になったら、予告の最大半径と同じ球の判定を出す
	if (!m_isAttackHitCreated && _time >= kRotationHitStartTime)
	{
		if (const auto _spPlayer = m_wpTarget.lock())
		{
			m_isAttackHitCreated = true;

			m_spAttack = std::make_shared<Attack>();
			m_spAttack->Init();
			m_spAttack->SetColliderType(Attack::sphere);
			m_spAttack->SetHitType(KdCollider::Type::TypePlayerDamage);
			m_spAttack->SetTarget(_spPlayer);
			m_spAttack->SetPlayerPos(m_pos);                    // 吹き飛ばし方向の基準(攻撃者の座標)
			m_spAttack->SetSwordPos(m_pos);                    // 球の中心(関数名はSwordだが、判定の中心座標を渡す)
			m_spAttack->SetRadius(kRotationAttackDistance);     // 予告の最大半径と同じ
			m_spAttack->SetHitStartFrame(0.0f);
			m_spAttack->SetHitFrame(kRotationHitFrame);
			m_spAttack->SetAttackCnt(kNoCombo, kNoCombo, kRotationDamage);
			m_spAttack->SetEnableCnt(static_cast<int>(kRotationHitFrame) + kEnableMarginFrame);
		}
	}

	UpdateAttackHit();
}

void Shogun::ReserveRotationSparks()
{
	m_sparkGroups.clear();

	const int _centerCount = KdRandom::GetInt(kRotationSparkCenterGroupMin, kRotationSparkCenterGroupMax);
	const int _ringCount = KdRandom::GetInt(kRotationSparkRingGroupMin, kRotationSparkRingGroupMax);
	const int _nameCount = static_cast<int>(std::size(kRotationSparkNames));

	for (int n = 0; n < _centerCount + _ringCount; ++n)
	{
		const bool _isCenter = n < _centerCount;

		// 中心のグループは中心付近に、それ以外はボスの周りに散らす
		const float _radius = _isCenter
			? KdRandom::GetFloat(0.0f, kRotationSparkCenterRadius)
			: KdRandom::GetFloat(kRotationSparkRingRadiusMin, kRotationSparkRingRadiusMax);
		const float _angle = KdRandom::GetFloat(0.0f, DirectX::XM_2PI);

		SparkGroup _group;
		_group.offset = Math::Vector3(cosf(_angle) * _radius, kRotationSparkHeight, sinf(_angle) * _radius);
		_group.delay = KdRandom::GetFloat(0.0f, kRotationSparkDelayMax);
		_group.nameIndex = KdRandom::GetInt(0, _nameCount - 1);

		m_sparkGroups.push_back(_group);
	}
}

void Shogun::UpdateRotationSparks()
{
	if (m_sparkGroups.empty()) return;

	const float _deltaFrame = Application::Instance().GetDeltaFrame();

	for (auto& group : m_sparkGroups)
	{
		group.delay -= _deltaFrame;

		if (group.delay > 0.0f) continue;

		SpriteEffectManager::Instance().Play(kRotationSparkNames[group.nameIndex], m_pos + group.offset);
	}

	// 出し終えたグループを取り除く
	m_sparkGroups.erase(
		std::remove_if(m_sparkGroups.begin(), m_sparkGroups.end(),
			[](const SparkGroup& group) { return group.delay <= 0.0f; }),
		m_sparkGroups.end());
}

void Shogun::AttackManager()
{
	if (const auto _spPlayer = m_wpTarget.lock())
	{
		if (_spPlayer->IsDefeated())
		{
			return;
		}
	}

	// 通常攻撃
	if (m_isPlayerAhead)
	{
		AttackKind _attackKind = AttackKind::Normal;

		++m_attackCnt;

		if (m_attackCnt > kForwardAttackCount)
		{
			_attackKind = AttackKind::Forward;
		}
		else if (m_attackCnt > kRotationAttackCount)
		{
			_attackKind = AttackKind::Rotation;
		}

		BeginAttack(_attackKind);

		return;
	}

	const float _deltaFrame = Application::Instance().GetDeltaFrame();

	// 回転攻撃
	if (m_targetDistance < kRotationAttackDistance)
	{
		if (!m_isKnockDown)
		{
			m_attackFrame += _deltaFrame;
		}

		if (m_attackFrame > kAttackFrame)
		{
			BeginAttack(AttackKind::Rotation);
		}

		return;
	}

	// 前方攻撃
	if (m_targetDistance < kForwardAttackDistance)
	{
		if (!m_isKnockDown)
		{
			m_attackFrame += _deltaFrame;
		}

		if (m_attackFrame > kAttackFrame)
		{
			BeginAttack(AttackKind::Forward);
		}

		return;
	}
}

void Shogun::PlayAttackSE(const char* sePath, float vol)
{
	m_wpAttackSE = KdAudioManager::Instance().Play(sePath);

	if (auto _spSE = m_wpAttackSE.lock())
	{
		_spSE->SetVolume(vol);
	}
}

void Shogun::BeginAttack(AttackKind attackKind)
{
	// 攻撃を優先する: のけぞり(ノックバック)と転倒を打ち切ってから、攻撃を始める
	// 打ち切らないと、攻撃の再生と転倒の復帰(StandUp)のアニメーションが取り合いになり、固まる
	if (m_spKnockBack)
	{
		m_spKnockBack->SetExpired(true);
		m_spKnockBack = nullptr;
	}

	m_isKnockDown = false;
	m_isDustEffect = false;
	m_isHitAttack = false;

	// 吹き飛びで上へ向かっていた勢いは止める(以降は通常の落下)
	if (m_gravity < 0.0f)
	{
		m_gravity = 0.0f;
	}

	m_isAttack = true;
	m_attackKind = attackKind;
}

float Shogun::LimitDashDistance(float distance) const
{
	Math::Vector3 _forward = m_mWorld.Forward();
	_forward.y = 0.0f;
	_forward.Normalize();

	const Math::Vector3 _rayStart = m_pos + Math::Vector3(0.0f, kBumpRadius, 0.0f);
	const float _range = distance + kBumpRadius;

	KdCollider::RayInfo _ray(KdCollider::TypeBumpObject, _rayStart, _forward, _range);

	std::list<KdCollider::CollisionResult> _retList;
	for (auto& _mapObj : MapEditor::Instance().GetMapObject())
	{
		if (!_mapObj) continue;
		_mapObj->Intersects(_ray, &_retList);
	}

	float _nearest = _range;
	for (auto& _ret : _retList)
	{
		_nearest = std::min(_nearest, _range - _ret.m_overlapDistance);
	}

	// 壁の手前(半径ぶん手前)まで
	return std::min(distance, std::max(0.0f, _nearest - kBumpRadius));
}

void Shogun::UpdateMist()
{
	m_mistTimer += Application::Instance().GetDeltaFrame();
	if (m_mistTimer < kMistInterval) return;

	m_mistTimer -= kMistInterval;
	if (m_mistTimer > kMistInterval) m_mistTimer = 0.0f;

	// 体のまわりに立ちのぼる靄と、足元に広がる靄(SpriteEffectData.json)
	SpriteEffectManager::Instance().Play(kMistEffectName, m_pos);
	SpriteEffectManager::Instance().Play(kMistGroundEffectName, m_pos);
}

void Shogun::UpdateAttackHit()
{
	if (!m_spAttack) return;

	m_spAttack->Update();
	m_spAttack->PostUpdate();

	if (m_spAttack->IsExpired())
	{
		m_spAttack = nullptr;
	}
}