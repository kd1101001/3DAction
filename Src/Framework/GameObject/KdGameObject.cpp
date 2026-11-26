#include "KdGameObject.h"

void KdGameObject::DrawDebug()
{
	// 早期リターン
	if (!m_pDebugWire)return;

	m_pDebugWire->Draw();
}

void KdGameObject::SetScale(float scalar)
{
	Math::Vector3 scale(scalar);

	SetScale(scale);
}

void KdGameObject::SetScale(const Math::Vector3& scale)
{
	Math::Vector3 vecX = m_mWorld.Right();
	Math::Vector3 vecY = m_mWorld.Up();
	Math::Vector3 vecZ = m_mWorld.Backward(); 
	
	vecX.Normalize();
	vecY.Normalize();
	vecZ.Normalize();

	m_mWorld.Right(vecX * scale.x);
	m_mWorld.Up(vecY * scale.y);
	m_mWorld.Backward(vecZ * scale.z);
}

Math::Vector3 KdGameObject::GetScale() const
{
	return Math::Vector3(m_mWorld.Right().Length(), m_mWorld.Up().Length(), m_mWorld.Backward().Length());
}

void KdGameObject::CalcDistSqrFromCamera(const Math::Vector3& camPos)
{
	m_distSqrFromCamera = (m_mWorld.Translation() - camPos).LengthSquared();
}

void KdGameObject::SetHitType(const UINT _hitType)
{
	m_hitType = _hitType;

	if (!m_pCollider) return;

	// KdColliderが認識している全タイプを、m_hitTypeの状態に同期する
	constexpr UINT kAllTypes =
		KdCollider::TypeGround | KdCollider::TypeBump | KdCollider::TypeBumpObject |
		KdCollider::TypeDamage | KdCollider::TypeDamageLine | KdCollider::TypeSight |
		KdCollider::TypeEvent | KdCollider::TypeEditorPick | KdCollider::TypeCameraWall;

	for (UINT remain = kAllTypes; remain; remain &= (remain - 1))
	{
		UINT bit = remain & (~remain + 1); // 最下位ビットを取り出す
		m_pCollider->SetEnable(static_cast<int>(bit), (m_hitType & bit) != 0);
	}
}

bool KdGameObject::Intersects(const KdCollider::SphereInfo& targetShape, std::list<KdCollider::CollisionResult>* pResults)
{
	if (!m_pCollider) { return false; }

	return m_pCollider->Intersects(targetShape, m_mWorld, pResults);
}

bool KdGameObject::Intersects(const KdCollider::BoxInfo& targetBox, std::list<KdCollider::CollisionResult>* pResults)
{
	if (!m_pCollider) { return false; }

	return m_pCollider->Intersects(targetBox, m_mWorld, pResults);
}

bool KdGameObject::Intersects(const KdCollider::RayInfo& targetShape, std::list<KdCollider::CollisionResult>* pResults)
{
	if (!m_pCollider) { return false; }

	return m_pCollider->Intersects(targetShape, m_mWorld, pResults);
}
