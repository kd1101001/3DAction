#include "TriggerBox.h"

void TriggerBox::SetBox(const Math::Vector3& center, const Math::Vector3& extents)
{
	m_box = DirectX::BoundingBox(center, extents);

	if (!m_pDebugWire)
	{
		m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	}
}

bool TriggerBox::IsHit(const std::shared_ptr<KdGameObject>& spTarget) const
{
	if (!spTarget) return false;

	// プレイヤーの球が TypeBump で登録されている前提
	KdCollider::BoxInfo _boxInfo(KdCollider::TypeBump, m_box);

	return spTarget->Intersects(_boxInfo, nullptr);
}

void TriggerBox::DrawDebug()
{
	//if (!m_pDebugWire) return;

	//m_pDebugWire->AddDebugBox(Math::Matrix::CreateTranslation(m_box.Center), m_box.Extents);

	//// 積んだ線を描画する(基底クラス側のデバッグ描画)
	//KdGameObject::DrawDebug();
}