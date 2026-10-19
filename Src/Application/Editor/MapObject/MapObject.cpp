#include "MapObject.h"

#include "../../main.h"

void MapObject::Init()
{
	m_finishRotY = 0.0f;
	m_startRotY = 0.0f;
	m_progress = 0.0f;
	m_RotFrame = 0.0f;
}

bool MapObject::IsEvent(float rotY, float frame)
{
	if (!m_isRotating)
	{
		// 開始時に1回だけ分解して覚える
		ImGuizmo::DecomposeMatrixToComponents(&m_mWorld.m[0][0], m_baseTrans, m_baseRot, m_baseScale);

		m_startRotY = m_baseRot[1];
		m_finishRotY = m_startRotY + rotY;
		m_RotFrame = 0.0f;
		m_isRotating = true;

		m_eventStartWorld = m_mWorld;
	}

	m_RotFrame += Application::Instance().GetDeltaTime() * 60;
	m_progress = std::clamp(m_RotFrame / frame, 0.0f, 1.0f);

	// 覚えておいた値のうち、Yだけを差し替えて組み立てる
	float _r[3] = { m_baseRot[0], m_startRotY + (m_finishRotY - m_startRotY) * KdEase::InOutSine(m_progress), m_baseRot[2] };

	Math::Matrix _newMat;
	ImGuizmo::RecomposeMatrixFromComponents(m_baseTrans, _r, m_baseScale, &_newMat.m[0][0]);
	m_mWorld = _newMat;

	return m_progress >= 1.0f;
}

void MapObject::SetAsset(const std::string& fileName)
{
	m_fileName = fileName;
	m_spModel = std::make_shared<KdModelData>();
	m_spModel->Load(fileName);

	m_hitType = KdCollider::Type::TypeGround | KdCollider::Type::TypeBumpObject | KdCollider::Type::TypeEditorPick;

	// クリック選択用の当たり判定登録(モデル形状そのまま使用)
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Pick", m_spModel, m_hitType);
}

void MapObject::SetAsset(const std::shared_ptr<KdModelData>& modelData, const std::string& fileName)
{
	m_fileName = fileName;
	m_spModel = std::make_shared<KdModelData>();
	m_spModel = modelData;

	m_hitType = KdCollider::Type::TypeGround | KdCollider::Type::TypeBumpObject | KdCollider::Type::TypeEditorPick;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Pick", modelData, m_hitType);
}

void MapObject::ResetEvent()
{
	if (!m_isRotating) return;

	m_mWorld = m_eventStartWorld;
	m_isRotating = false;
	m_RotFrame = 0.0f;
	m_progress = 0.0f;
}
