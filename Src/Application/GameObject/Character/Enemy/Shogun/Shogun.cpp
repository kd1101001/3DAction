#include "Shogun.h"

#include "AssetManager.h"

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
	m_pCollider->RegisterCollisionShape("Enemy", Math::Vector3::Zero, m_BumpRadius, m_hitType);

	// アニメーションの再生
	PlayAnimation("Idle", true, 5);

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
		m_mWorld = Math::Matrix::CreateScale(m_bodyScale) * m_rotYMat * Math::Matrix::CreateTranslation(m_pos);
		return;
	}

	if (!m_spKnockBack && !m_isKnockDown)
	{
		ChaseTarget();
	}

	// ----------------------------------------------------
	// 
	// ベースの更新処理
	// 
	// ----------------------------------------------------
	EnemyBase::Update();

	// ----------------------------------------------------
	// 
	// 攻撃
	// 
	// ----------------------------------------------------
	if (m_isAlive)
	{
		UpdateMist();

		if (m_isAttack)
		{
			m_attackFrame = 0;

			if (m_attackType == eAttack)
			{
				AttackAction();
			}
			else if (m_attackType == eForwardAttack)
			{
				ForwardAttack();
			}
			else
			{
				RotationAttack();
			}

			if (m_upAnimator->IsAnimationEnd())
			{
				m_attackType = eNone;

				m_animSpeed = 1.0f;

				ClearColorShape();

				m_spAttack = nullptr;
				m_isAttackHitCreated = false;

				m_isAttack = false;
				m_isHitAttack = false;

				// アニメーションの再生
				PlayAnimation("Idle", true, 5);
			}

			if (auto spSword = m_wpSword.lock())
			{
				spSword->AddTrailPoint();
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
		m_attackType = eNone;
		ClearColorShape();
		m_spAttack = nullptr;
	}

	// ----------------------------------------------------
	// 
	// ターゲットの距離が回転攻撃範囲外になったら攻撃カウントをリセット
	// 
	// ----------------------------------------------------
	if (m_targetDistance > kRotationAttackDistance)
	{
		m_attackCnt = 0;
	}

	// ====================================================
	// 
	// 行列
	// 
	// ====================================================

	// 
	Math::Matrix mScale = Math::Matrix::CreateScale(m_bodyScale);

	// 座標行列
	Math::Matrix mTrans = Math::Matrix::CreateTranslation(m_pos);

	// 行列合成
	m_mWorld = mScale * m_rotYMat * mTrans;
}

void Shogun::PostUpdate()
{
	// ====================================================
	// 当たり判定：レイ
	// ====================================================
	// レイ判定用の変数を作成
	KdCollider::RayInfo ray;
	// レイの発射位置を設定
	ray.m_pos = m_pos;
	// 段差の許容範囲
	float enableStepHigh = 0.2f;
	ray.m_pos.y += enableStepHigh;
	// レイの発射方向を設置
	ray.m_dir = { 0,-1,0 };
	// レイの長さを設定
	ray.m_range = m_gravity + enableStepHigh;
	// 当たり判定をしたいタイプを設定
	ray.m_type = KdCollider::TypeGround;

	// ====================================================
	// デバッグワイヤー：レイ
	// ====================================================
	//m_pDebugWire->AddDebugLine(ray.m_pos, ray.m_dir, ray.m_range);

	// レイに当たったオブジェクト情報を格納するリスト
	std::list<KdCollider::CollisionResult>retRayList;

	// 全オブジェクトと当たり判定を行う
	for (auto& obj : SceneManager::Instance().GetGroundObjList())
	{
		// レイと当たり判定！！
		obj->Intersects(ray, &retRayList);
	}

	// レイに当たったリストから一番近いオブジェクトを探す
	float maxOverLap = 0;
	Math::Vector3 hitPos;
	m_isHitGround = false;

	for (auto& ret : retRayList)
	{
		// レイを遮断しオーバーした長さが一番長いものを探す
		if (maxOverLap < ret.m_overlapDistance)
		{
			// 更新
			maxOverLap = ret.m_overlapDistance;
			hitPos = ret.m_hitPos;
			m_isHitGround = true;
		}
	}

	if (m_isHitGround)
	{
		// 当たっていたら当たった座標をプレイヤー座標にセット
		m_pos = hitPos + Math::Vector3(0, 0.0f, 0);
		m_gravity = 0.0f;

		if (m_spKnockBack)
		{
			if (m_spKnockBack->IsAction())
			{
				m_spKnockBack->SetExpired(true);   // ← ここでノックバックを終了させている
			}
		}
	}

	// ====================================================
	// 当たり判定：衝突
	// -----
	// 敵の押しのけ
	// 壁の当たり判定
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Radius = m_BumpRadius;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Center.y += m_BumpRadius;
	sphere.m_type = KdCollider::TypeBump;

	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	// このフレームで押している敵がいたかどうかをリセットしてから判定する
	m_isPushingEnemy = false;

	for (auto& wpObj : m_nearByBumpCache)
	{
		std::shared_ptr<KdGameObject> obj = wpObj.lock();
		if (!obj) continue;
		if (obj.get() == this) continue;

		std::list<KdCollider::CollisionResult> singleRet;

		if (obj->Intersects(sphere, &singleRet))
		{
			for (auto& ret : singleRet)
			{
				if (ret.m_overlapDistance < 0.01f) continue;

				// 自分ではなく、相手(敵)を押しのける
				PushOther(obj, ret);

				// 押しているフラグを立てる
				m_isPushingEnemy = true;
			}
		}
	}

	sphere.m_type = KdCollider::TypeBumpObject;
	std::list<KdCollider::CollisionResult> retBumpObjList;
	for (auto& mapObj : MapEditor::Instance().GetMapObject())
	{
		if (!mapObj) continue;

		mapObj->Intersects(sphere, &retBumpObjList);
	}

	for (auto&& ret : retBumpObjList)
	{
		// 少しのめり込みは処理しない
		if (ret.m_overlapDistance < 0.01f) continue;

		// １フレームにどれだけ解決するか
		const float resolveRatio = 0.5f;

		// 当たった面から押し返す
		m_pos += ret.m_hitNDir * (ret.m_overlapDistance * resolveRatio);
	}

	// 前方に敵がいるかどうかを判定する
	CheckEnemyAhead();
}

void Shogun::Clear()
{
	ClearColorShape();
}

void Shogun::ChaseTarget()
{
	if (auto player = m_wpTarget.lock())
	{
		if (player->IsDefeated())
		{
			return;
		}
	}
	if (m_isHitAttack) return;
	if (m_isAttack) return;

	// 移動フラグの初期化
	m_isMove = false;

	if (auto spTarget = m_wpTarget.lock())
	{
		Math::Vector3 targetPos = spTarget->GetPos();

		Math::Vector3 targetDistance = targetPos - m_pos;
		m_targetDistance = targetDistance.Length();
		const float SearchMaxDistance = kDashMaxDistance;

		if (targetDistance.Length() < SearchMaxDistance)
		{
			m_dir = targetDistance;
			m_dir.Normalize();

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
		if ((m_targetDistance > m_StopDistance) && (m_targetDistance < SearchMaxDistance) && !isBlockedByAlly)
		{
			isShouldMove = true;
		}

		// デルタタイムを60FPS換算に変換しておく(フレーム依存の速度計算用)
		const float _dt = Application::Instance().GetDeltaTime() * 60;

		if (isShouldMove)
		{
			m_isMove = true;
			m_isFindPlayer = true;

			// アニメーションの再生
			PlayAnimation("Run", true, 3);

			m_animSpeed = 1.0f;

			// 移動方向と現在の向きの差
			Math::Vector3 dir = m_dir - m_mWorld.Forward();

			// 移動方向と現在の向きの差が小さい場合、移動開始時の速度を上げる
			if (dir.Length() < 3.0f)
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

			// 探索範囲カウントのリセット
			m_searchRangeCnt = 0;
		}

		// kStopDistanceに近づくほど、moveStartSpeedとは別に速度を落とす
		// (kSlowDownDistanceを切ってから徐々に0に近づけることで、
		// 止まる直前の急な突っ込み=オーバーシュートを防ぐ)
		float approachScale = 1.0f;
		if (m_targetDistance < m_SlowDownDistance)
		{
			float t = (m_targetDistance - m_StopDistance) / (m_SlowDownDistance - m_StopDistance);
			approachScale = std::max(0.0f, std::min(1.0f, t));
		}

		m_pos += m_dir * m_MoveSpeed * m_moveStartSpeed * approachScale * _dt;
	}
}

void Shogun::PushOther(const std::shared_ptr<KdGameObject>& _target, KdCollider::CollisionResult& _ret)
{
	_ret.m_hitDir.y = 0;
	_ret.m_hitDir.Normalize();

	const float resolveRaito = 0.95f;

	// m_hitDirは「相手(敵)から見て、判定を呼んだ側(プレイヤー)がいる方向」のはずなので、
	// 敵を押しのけるには"逆方向"(-m_hitDir)へ敵を動かす
	Math::Vector3 pushDir = -_ret.m_hitDir;

	Math::Vector3 newPos = _target->GetPos() + pushDir * (_ret.m_overlapDistance * resolveRaito);
	_target->SetPos(newPos);
}

void Shogun::CheckEnemyAhead()
{
	m_isPlayerAhead = false;

	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	Math::Vector3 forwardDir = m_mWorld.Forward();
	forwardDir.Normalize();

	for (auto& wpObj : m_nearByBumpCache)
	{
		std::shared_ptr<KdGameObject> obj = wpObj.lock();
		if (!obj) continue;
		if (!(obj->GetHitType() & KdCollider::Type::TypePlayer)) continue;

		Math::Vector3 toObj = obj->GetPos() - m_pos;
		float dist = toObj.Length();

		if (dist > kFrontCheckDistance) continue;

		toObj.Normalize();

		// 自分の前方方向と、相手への方向がどれだけ近いか(内積)
		float dot = forwardDir.Dot(toObj);

		if (dot > kFrontCheckDotThreshold)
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

float Shogun::GetDegAngY()
{
	const Math::Vector3 _fwd = m_mWorld.Forward();
	float _yaw = DirectX::XMConvertToDegrees(atan2f(_fwd.x, _fwd.z));

	return _yaw;
}

void Shogun::CancelAttack()
{
	ClearColorShape();			// 予告の表示を消す
	m_spAttack = nullptr;		// 攻撃判定を破棄(Updateされないのでダメージも出ない)
	m_isAttackHitCreated = false;
	m_attackType = eNone;
	m_attackFrame = 0.0f;
	m_animSpeed = 1.0f;
	m_isAttack = false;
}

void Shogun::AttackAction()
{
	// アニメーションの再生
	PlayAnimation("Attack", false, 30);

	static float depth = 0.0f;

	if (m_colorShapeID < 0)
	{
		depth = 0.0f;
		m_colorShapeID = ColorShapeManager::Instance().AddBox(m_pos, 5.0f, 4.0f, m_rotYMat);

		m_isAttackEfk = false;
	}

	depth += 0.05f * Application::Instance().GetDeltaTime() * 60;

	if (depth >= 4.0f)
	{
		depth = 4.0f;
	}

	ColorShapeManager::Instance().SetBoxDepth(m_colorShapeID, depth);

	Math::Vector3 atkEfkPos = m_pos;
	atkEfkPos.y += 1.0f;
	atkEfkPos += m_mWorld.Forward() * 2.0f;

	if (m_upAnimator->GetTime() >= 10)
	{
		if (m_upAnimator->GetTime() < 11)
		{
			auto spPlayer = m_wpTarget.lock();

			if (!m_spAttack)
			{
				static constexpr float kAttackWidth = 5.0f;
				static constexpr float kAttackDepth = 4.0f;

				Math::Vector3 atkPos = m_pos;
				atkPos += m_mWorld.Forward() * 0.5f;

				Math::Matrix mAttackWorld =
					m_rotYMat * Math::Matrix::CreateTranslation(atkPos);

				m_spAttack = std::make_shared<Attack>();
				m_spAttack->Init();
				m_spAttack->SetMatrix(mAttackWorld, m_angle);
				m_spAttack->SetBoxSize(Math::Vector3(kAttackWidth * 0.5f, 1.0f, kAttackDepth * 0.5f));
				m_spAttack->SetTarget(spPlayer);
				m_spAttack->SetHitType(KdCollider::Type::TypePlayerDamage);
				m_spAttack->SetHitStartFrame(12);
				m_spAttack->SetHitFrame(3.0f);
				m_spAttack->SetAttackCnt(0, 0, 4);
				m_spAttack->SetEnableCnt(40);
			}

			if (!m_isAttackEfk)
			{
				m_wpAttackEfk = KdEffekseerManager::GetInstance().Play
				(
					"Attack/BossAttack/Attack/BossAttack.efkefc",
					atkEfkPos
				);

				m_isAttackEfk = true;
			}

			m_spTex = std::make_shared<KdTexture>();
			m_spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("GroundFissureTex"));
			Math::Vector3 decalPos = m_pos;
			decalPos += m_mWorld.Forward() * 1.5f;
			DecalManager::Instance().AddDecal(decalPos, m_spTex, 5.0f);
		}

		if (m_upAnimator->GetTime() < 20)
		{
			KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(20);
			KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(25);
		}
	}

	if (auto spAttackEfk = m_wpAttackEfk.lock())
	{
		Math::Matrix mWorld =
			m_rotYMat * Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(180)) *
			Math::Matrix::CreateTranslation(atkEfkPos);
		spAttackEfk->SetWorldMatrix(mWorld);
	}

	UpdateAttackHit();
}

void Shogun::ForwardAttack()
{
	// アニメーションの再生
	PlayAnimation("ForwardAttack", false, 30);

	static float depth = 0.0f;

	if (m_colorShapeID < 0)
	{
		m_dashStartPos = m_pos;
		m_isAttackHitCreated = false;
		m_dashDistance = std::clamp(m_targetDistance, kDashMinDistance, kDashMaxDistance);

		depth = 0.0f;
		m_baseDepth = m_dashDistance + 2.0f;
		m_colorShapeID = ColorShapeManager::Instance().AddBox(m_pos, 5.0f, m_baseDepth, m_rotYMat);

		m_forwardAttackElapsed = 0.0f;

		m_wpForwardAttackEfk = KdEffekseerManager::GetInstance().Play
		(
			"Attack/BossAttack/ForwardAttack/BossForwardAttack.efkefc",
			m_pos,
			0.2f
		);

		m_isAtkBumpEfk = false;
	}

	Math::Vector3 forwardAtkPos = m_pos;
	forwardAtkPos.y += 1.0f;

	m_forwardAttackElapsed += Application::Instance().GetDeltaTime() * 24.0f;

	{
		static constexpr float kBlendTime = 30;
		float progress = std::clamp(m_forwardAttackElapsed / kBlendTime, 0.0f, 1.0f);
		depth = m_baseDepth * progress;
		depth = std::min(depth, m_baseDepth);

		ColorShapeManager::Instance().SetBoxDepth(m_colorShapeID, depth);
	}

	static constexpr float kAttackStartFrame = 13.0f;
	static constexpr float kAttackEndFrame = 19.0f;

	// 突進が始まったら、経路全体にボックス判定を出す
	if (!m_isAttackHitCreated && m_upAnimator->GetTime() > kAttackStartFrame)
	{
		if (auto spPlayer = m_wpTarget.lock())
		{
			m_isAttackHitCreated = true;

			// 予告ボックスと同じ長さ(m_baseDepth = 突進距離 + 2)
			const float laneLength = m_dashDistance + 2.0f;

			// m_mWorldは拡大(1.5)を含むので、必ず正規化する
			Math::Vector3 dir = m_mWorld.Forward();
			dir.y = 0.0f;
			dir.Normalize();

			// 突進開始位置から前方へ laneLength 伸びるボックスの中心
			Math::Vector3 center = m_dashStartPos + dir * (laneLength * 0.5f);
			center.y += kDashHitHeight;

			m_spAttack = std::make_shared<Attack>();
			m_spAttack->Init();
			m_spAttack->SetHitType(KdCollider::Type::TypePlayerDamage);
			m_spAttack->SetTarget(spPlayer);
			m_spAttack->SetPlayerPos(m_dashStartPos);
			m_spAttack->SetMatrix(m_rotYMat, m_angle);   // 向きだけを使う(平行移動は0)
			m_spAttack->SetBoxSize(Math::Vector3(kDashHitWidth * 0.5f, kDashHitHeight, laneLength * 0.5f));
			m_spAttack->SetBoxOffset(center);            // ボックスの中心をワールド座標で直接指定
			m_spAttack->SetHitStartFrame(0.0f);
			m_spAttack->SetHitFrame(kDashHitFrame);
			m_spAttack->SetAttackCnt(0, 0, kDashDamage);
			m_spAttack->SetEnableCnt((int)kDashHitFrame + 10);
		}
	}

	Math::Vector3 bumpEfkPos = m_pos;
	bumpEfkPos.y += 1.0f;
	bumpEfkPos += m_mWorld.Forward() * 2.0f;

	if (!m_upAnimator->IsBlendTime())
	{
		if (!m_isAtkBumpEfk)
		{
			m_wpForwardAttackBumpEfk = KdEffekseerManager::GetInstance().Play
			(
				"Attack/BossAttack/ForwardAttack/BossForwardAttackBump.efkefc",
				bumpEfkPos
			);

			m_isAtkBumpEfk = true;
		}
	}

	if (m_upAnimator->GetTime() > kAttackStartFrame && m_upAnimator->GetTime() < kAttackEndFrame)
	{
		m_animSpeed = 2.0f;

		// このウィンドウ内での進行割合(0～1)
		float progress = (m_upAnimator->GetTime() - kAttackStartFrame) / (kAttackEndFrame - kAttackStartFrame);
		progress = std::clamp(progress, 0.0f, 1.0f);

		Math::Vector3 dir = m_mWorld.Forward();
		dir.y = 0;
		dir.Normalize();

		// 速度を積み上げるのではなく、進行割合から絶対位置を直接計算する
		m_pos = m_dashStartPos + dir * m_dashDistance * progress;

		KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(30);
		KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(45);
	}
	else
	{
		m_animSpeed = 1.0f;
	}

	if (auto spForwardAttackEfk = m_wpForwardAttackEfk.lock())
	{
		Math::Matrix mWorld =
			Math::Matrix::CreateScale(0.2f) *
			Math::Matrix::CreateTranslation(forwardAtkPos);
		spForwardAttackEfk->SetWorldMatrix(mWorld);
	}
	if (auto spForwardAttackBumpEfk = m_wpForwardAttackBumpEfk.lock())
	{
		Math::Matrix mWorld =
			m_rotYMat * Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(180)) *
			Math::Matrix::CreateTranslation(bumpEfkPos);
		spForwardAttackBumpEfk->SetWorldMatrix(mWorld);
	}

	UpdateAttackHit();
}

void Shogun::RotationAttack()
{
	// アニメーションの再生
	PlayAnimation("RotationAttack", false, 30, 5);

	static float radius = 0.0f;

	if (m_colorShapeID < 0)
	{
		radius = 0.0f;
		m_isAttackHitCreated = false;
		m_colorShapeID = ColorShapeManager::Instance().AddSphere(m_pos, kRotationAttackDistance);

		Math::Vector3 pos = m_pos;
		pos.y += 0.1f;

		m_wpRotationAttackEfk = KdEffekseerManager::GetInstance().Play
		(
			"Attack/BossAttack/RotationAttack/BossRotationAttack.efkefc",
			pos,
			0.4f,
			1.25f
		);

		m_isAtkRainEfk = false;
	}

	if (!m_upAnimator->IsBlendTime())
	{
		if (!m_isAtkRainEfk)
		{
			m_wpRotationAttackRainEfk = KdEffekseerManager::GetInstance().Play
			(
				"Attack/BossAttack/RotationAttack/BossRotationAttackRain.efkefc",
				m_pos
			);

			m_isAtkRainEfk = true;
		}
	}

	radius += 0.1f * Application::Instance().GetDeltaTime() * 60;

	if (radius >= kRotationAttackDistance)
	{
		radius = kRotationAttackDistance;
	}

	ColorShapeManager::Instance().SetSphereRadius(m_colorShapeID, radius);

	if (m_upAnimator->GetTime() >= 20)
	{
		if (m_upAnimator->GetTime() < 21)
		{
			m_spTex = std::make_shared<KdTexture>();
			m_spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("GroundFissureTex"));
			DecalManager::Instance().AddDecal(m_pos, m_spTex, 15.0f);
		}
		if (m_upAnimator->GetTime() < 40)
		{
			KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(35);
			KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(45);
		}
	}

	// スピンが始まる時間になったら、予告の最大半径と同じ球の判定を出す
	if (!m_isAttackHitCreated && m_upAnimator->GetTime() >= kRotationHitStartTime)
	{
		if (auto spPlayer = m_wpTarget.lock())
		{
			m_isAttackHitCreated = true;

			m_spAttack = std::make_shared<Attack>();
			m_spAttack->Init();
			m_spAttack->SetColliderType(Attack::sphere);
			m_spAttack->SetHitType(KdCollider::Type::TypePlayerDamage);
			m_spAttack->SetTarget(spPlayer);
			m_spAttack->SetPlayerPos(m_pos);                    // 吹き飛ばし方向の基準(攻撃者の座標)
			m_spAttack->SetSwordPos(m_pos);                    // 球の中心(関数名はSwordだが、判定の中心座標を渡す)
			m_spAttack->SetRadius(kRotationAttackDistance);     // 予告の最大半径と同じ
			m_spAttack->SetHitStartFrame(0.0f);
			m_spAttack->SetHitFrame(kRotationHitFrame);
			m_spAttack->SetAttackCnt(0, 0, kRotationDamage);
			m_spAttack->SetEnableCnt((int)kRotationHitFrame + 10);
		}
	}

	UpdateAttackHit();
}

void Shogun::AttackManager()
{
	if (auto player = m_wpTarget.lock())
	{
		if (player->IsDefeated())
		{
			return;
		}
	}

	// 通常攻撃
	if (m_isPlayerAhead)
	{
		UINT _attackType = eAttack;

		++m_attackCnt;

		if (m_attackCnt > 3)
		{
			_attackType = eForwardAttack;
		}
		else if (m_attackCnt > 2)
		{
			_attackType = eRotationAttack;
		}

		BeginAttack(_attackType);

		return;
	}

	const float _dt = Application::Instance().GetDeltaTime() * 60;

	// 回転攻撃
	if (m_targetDistance < kRotationAttackDistance)
	{
		if (!m_isKnockDown)
		{
			m_attackFrame += _dt;
		}

		if (m_attackFrame > kAttackFrame)
		{
			BeginAttack(eRotationAttack);
		}

		return;
	}

	// 前方攻撃
	if (m_targetDistance < kForwardAttackDistance)
	{
		if (!m_isKnockDown)
		{
			m_attackFrame += _dt;
		}

		if (m_attackFrame > kAttackFrame)
		{
			BeginAttack(eForwardAttack);
		}

		return;
	}
}

void Shogun::BeginAttack(UINT attackType)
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
	m_attackType = attackType;
}

void Shogun::UpdateMist()
{
	m_mistTimer += Application::Instance().GetDeltaTime() * 60;
	if (m_mistTimer < kMistInterval) return;

	m_mistTimer -= kMistInterval;
	if (m_mistTimer > kMistInterval) m_mistTimer = 0.0f;

	// 体のまわりに立ちのぼる靄と、足元に広がる靄(SpriteEffectData.json)
	SpriteEffectManager::Instance().Play("BossMist", m_pos);
	SpriteEffectManager::Instance().Play("BossMistGround", m_pos);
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
