#include "Attack.h"

#include "../../Scene/SceneManager.h"

void Attack::Init()
{
	m_pCollider = std::make_unique<KdCollider>();

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_enableCnt = 60;

	m_isExpired = false;
}

void Attack::Update()
{
	m_enableCnt--;

	if (m_enableCnt < 0)
	{
		// 期限切れ
		m_isExpired = true;
	}
}

void Attack::PostUpdate()
{
	// ====================================================
	// スフィアの設定
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Radius = m_radius;
	sphere.m_type = KdCollider::Type::TypeDamage;

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		// 当たり判定
		if (obj->Intersects(sphere, nullptr))
		{
			if (obj->GetHitType() == static_cast<UINT>(KdCollider::Type::TypeDamage))
			{
				// 当たった！！
				obj->OnHit();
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
