#include "Attack.h"

#include "../../Scene/SceneManager.h"

#include "../../GameObject/Weapon/Sword/Sword.h"

#include "../../GameSystem/Particle/GpuParticleManager.h"

#include "../../GameObject/Camera/TPSCamera/TPSCamera.h"

#include "../../main.h"

void Attack::Init()
{
	m_pCollider = std::make_unique<KdCollider>();

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_isExpired = false;

	m_hitCntCache = -1;

	m_isAttackSE = false;
}

void Attack::Update()
{
	if (!m_wpSword.expired())
	{
		m_pos = m_wpSword.lock()->GetTipPos();
		m_wpSword.lock()->AddTrailPoint();
	}

	m_offsetPos = m_mPlayerWorld.Forward() * 2.0f * m_boxSize;

	// 最後の攻撃の場合
	if (m_attackCnt >= m_attackCntMax)
	{
		m_radius = 2.5f;
	}
	else
	{
		m_radius = 1.0f;
	}

	if (m_attackPath == "SpecialAttack")
	{
		if (m_elapsedFrame >= m_hitStartFrame - 3)
		{
			if (!m_isEffect)
			{
				m_isEffect = true;

				Math::Vector3 pos = m_playerPos + m_offsetPos;
				pos.y += 1.25f;
				m_wpSpecialEffect = KdEffekseerManager::GetInstance().Play
				(
					"Attack/SpecialAttack/SpecialAttackEfk.efkefc",
					pos,
					0.5f,
					1.25f
				);

				if (!m_wpSpecialEffect.expired())
				{
					Math::Vector3 forward = m_mPlayerWorld.Forward();
					float yAngle = atan2f(forward.x, forward.z);

					m_wpSpecialEffect.lock()->SetRotation(Math::Vector3::Up, yAngle);
				}
			}
		}
	}

	if (m_isEffect)
	{
		if (!m_wpSpecialEffect.expired())
		{
			if (!m_wpSpecialEffect.lock()->IsPlaying())
			{
				m_isEffect = false;
			}
		}
	}

	if (m_enableCnt > 0)
	{
		m_enableCnt -= (Application::Instance().GetDeltaTime() * 60);
	}
	else
	{
		// 期限切れ
		m_isExpired = true;
	}

	// 攻撃開始からの経過フレームを加算
	m_elapsedFrame += (Application::Instance().GetDeltaTime() * 60);

	if (m_attackSEFrame > 0.0f)
	{
		m_attackSEFrame -= Application::Instance().GetDeltaTime() * 60;
		m_isAttackSE = false;
	}

	if (m_elapsedFrame >= m_SEStartFrame)
	{
		if (!m_isAttackSE)
		{
			if (m_attackSENum > 0 && m_attackSEFrame <= 0.0f)
			{
				KdAudioManager::Instance().Play(m_attackSEName);
				m_isAttackSE = true;
				--m_attackSENum;
				m_attackSEFrame = 12;
			}
		}
	}

	//bool isLastAttack = false;
	//if (m_type == heavy)
	//{
	//	if (m_attackCnt >= m_attackCntMax)
	//	{ 
	//		isLastAttack = true;
	//	}
	//}

	//if (isLastAttack)
	//{
	//	if (m_elapsedFrame >= m_hitStartFrame)
	//	{
	//		m_wpHeavyAttackGroundEffect = KdEffekseerManager::GetInstance().Play
	//		(
	//			"Attack/HeavyAttack/FlyingSlashBlue.efkefc",
	//			m_pos,
	//			0.75f,
	//		);
	//	}
	//}
}

void Attack::PostUpdate()
{
	// HitStartFrameに達するまでは判定を出さない
	if (m_elapsedFrame < m_hitStartFrame) return;

	// HitStartFrame ～ HitStartFrame + HitFrame の間だけ判定を出す
	if (m_elapsedFrame >= m_hitStartFrame + m_hitFrame) return;

	if (m_colliderType == ColliderType::sphere)
	{
		SphereCheck();
	}
	else
	{
		BoxCheck();
	}
}

void Attack::DrawDebug()
{
	// 早期リターン
	if (!m_pDebugWire)return;

	m_pDebugWire->Draw();
}

void Attack::SphereCheck()
{
	// ====================================================
	// スフィアの設定
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Radius = m_radius;
	sphere.m_type = m_hitType;

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	if (auto spTarget = m_wpSpecificTarget.lock())
	{
		// 対象が指定されていれば、その1体だけを判定する
		if (m_hitObjects.count(spTarget.get()) == 0)
		{
			if (spTarget->Intersects(sphere, nullptr))
			{
				OnHit(spTarget);
			}
		}
	}
	else
	{
		// 従来通り、敵のリストから探す
		for (auto& obj : SceneManager::Instance().GetDamageObjList())
		{
			if (m_hitObjects.count(obj.get()) > 0) continue;
			if (obj->Intersects(sphere, nullptr))
			{
				OnHit(obj);
			}
		}
	}
}

void Attack::BoxCheck()
{
	// ====================================================
	// スフィアの設定
	// ====================================================
	KdCollider::BoxInfo box;
	m_offsetPos = m_mPlayerWorld.Forward() * 0.5f * m_boxSize;
	m_offsetPos.y += m_boxSize.y;
	m_mBoxWorld = m_mPlayerWorld;
	box = KdCollider::BoxInfo(m_hitType, m_mBoxWorld, m_offsetPos, m_boxSize, true);

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	m_pDebugWire->AddDebugBox(m_mBoxWorld, m_boxSize, m_offsetPos, true);

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	if (auto spTarget = m_wpSpecificTarget.lock())
	{
		// 対象が指定されていれば、その1体だけを判定する
		if (m_hitObjects.count(spTarget.get()) == 0)
		{
			if (spTarget->Intersects(box, nullptr))
			{
				OnHit(spTarget);

				if (!m_isHitStop)
				{
					m_isHitStop = true;
				}
			}
		}
	}
	else
	{
		// 従来通り、敵のリストから探す
		for (auto& obj : SceneManager::Instance().GetDamageObjList())
		{
			if (m_hitObjects.count(obj.get()) > 0) continue;

			if (obj->Intersects(box, nullptr))
			{
				OnHit(obj);

				if (!m_isHitStop)
				{
					m_isHitStop = true;
				}
			}
		}
	}

	if (m_isHitStop)
	{
		if (m_attackCnt != m_hitCntCache)
		{
			if (m_attackCnt >= m_attackCntMax)
			{
				Application::Instance().StartHitStop(0.15f);
			}

			m_hitCntCache = m_attackCnt;
			m_isHitStop = false;
		}
	}
}

void Attack::OnHit(const std::shared_ptr<KdGameObject>& obj)
{
	// このAttackインスタンス自身が「最終段かどうか」を確定値として持っている
	bool isLastCombo = (m_attackCnt >= m_attackCntMax);

	// 先に分散方向を計算してから、OnHit()に直接渡す
	Math::Vector3 knockBackDir = obj->GetPos() - m_playerPos;
	knockBackDir.Normalize();

	// Playerの「今の」m_attackCntを見に行かず、
	// このAttack自身が生成された時点の値をそのまま渡す
	obj->OnHit(knockBackDir, isLastCombo, (int)m_type, m_dmg);

	// ヒット済みとして記録
	m_hitObjects.insert(obj.get());

	// ====================================================
	// 攻撃が当たったので、カメラを揺らす
	// 最終段は大きく長め、通常段は控えめに
	// ====================================================
	if (!m_wpCamera.expired())
	{
		if (m_type == special)
		{
			m_wpCamera.lock()->TriggerShake(10.0f);
			Application::Instance().StartHitStop(0.1f);
			KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(90);
			KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(90, 0.15f);
			return;
		}
		if (isLastCombo)
		{
			m_wpCamera.lock()->TriggerShake(1.5f);
			KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(10);
			KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(20);
		}
		else
		{
			m_wpCamera.lock()->TriggerShake(0.6f);
			KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(5);
			KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(10);
		}
	}
}
