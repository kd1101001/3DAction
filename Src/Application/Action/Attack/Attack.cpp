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
}

void Attack::Update()
{
	if (!m_wpSword.expired())
	{
		m_pos = m_wpSword.lock()->GetTipPos();
		m_wpSword.lock()->AddTrailPoint();
	}

	// 最後の攻撃の場合
	if (m_attackCnt >= m_attackCntMax)
	{
		m_radius = 2.5f;
	}
	else
	{
		m_radius = 1.0f;
	}

	if (m_enableCnt > 0)
	{
		m_enableCnt--;
	}
	else
	{
		// 期限切れ
		m_isExpired = true;
	}
}

void Attack::PostUpdate()
{
	if (m_enableCnt > m_attackEnableTime) return;

	// ====================================================
	// スフィアの設定
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Radius = m_radius;
	sphere.m_type = KdCollider::TypeDamage;

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	//m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);

	// このAttackインスタンス自身が「最終段かどうか」を確定値として持っている
	bool isLastCombo = (m_attackCnt >= m_attackCntMax);

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	for (auto& obj : SceneManager::Instance().GetDamageObjList())
	{
		// 既にこの振りでヒット済みならスキップ(多重ヒット防止)
		if (m_hitObjects.count(obj.get()) > 0) continue;

		// 当たり判定
		if (obj->Intersects(sphere, nullptr))
		{
			// 先に分散方向を計算してから、OnHit()に直接渡す
			Math::Vector3 knockBackDir = obj->GetPos() - m_playerPos;
			knockBackDir.Normalize();

			// Playerの「今の」m_attackCntを見に行かず、
			// このAttack自身が生成された時点の値をそのまま渡す
			obj->OnHit(knockBackDir, isLastCombo, (int)m_type);

			// ヒット済みとして記録
			m_hitObjects.insert(obj.get());

			// ====================================================
			// 攻撃が当たったので、カメラを揺らす
			// 最終段は大きく長め、通常段は控えめに
			// ====================================================
			if (!m_wpCamera.expired())
			{
				if (isLastCombo)
				{
					m_wpCamera.lock()->TriggerShake(10, 1.5f);
				}
				else
				{
					m_wpCamera.lock()->TriggerShake(4, 0.6f);
				}
			}
		}
	}
}

void Attack::DrawDebug()
{
	// 早期リターン
	if (!m_pDebugWire)return;

	m_pDebugWire->Draw();
}
