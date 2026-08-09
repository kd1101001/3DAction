#include "Attack.h"

#include "../../Scene/SceneManager.h"

#include "../../GameObject/Weapon/Sword/Sword.h"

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
	}

	// 最後の攻撃の場合
	if (m_attackCnt >= m_attackCntMax)
	{
		m_radius = 1.5f;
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

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	for (auto& obj : SceneManager::Instance().GetDamageObjList())
	{
		// 当たり判定
		if (obj->Intersects(sphere, nullptr))
		{
			// 当たった！！
			obj->OnHit();

			Math::Vector3 knockBackDir = {};
			knockBackDir = obj->GetPos() - m_playerPos;
			knockBackDir.Normalize();

			// 敵を吹き飛ばす方向をセット
			obj->SetDir(knockBackDir);
		}
	}
}

void Attack::DrawDebug()
{
	// 早期リターン
	if (!m_pDebugWire)return;

	m_pDebugWire->Draw();
}
