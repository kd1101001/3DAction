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

	LoadLodModels();
}

void MapObject::SetAsset(const std::shared_ptr<KdModelData>& modelData, const std::string& fileName)
{
	m_fileName = fileName;
	m_spModel = std::make_shared<KdModelData>();
	m_spModel = modelData;

	m_hitType = KdCollider::Type::TypeGround | KdCollider::Type::TypeBumpObject | KdCollider::Type::TypeEditorPick;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Pick", modelData, m_hitType);

	LoadLodModels();
}

void MapObject::LoadLodModels()
{
	m_lodLevel = 0;

	const std::filesystem::path _base(m_fileName);

	for (int n = 0; n < kLodNum; ++n)
	{
		m_spLodModels[n] = nullptr;

		// 「Xxx.gltf」→「Xxx_LOD1.gltf」
		const std::filesystem::path _lodPath =
			_base.parent_path() / (_base.stem().string() + "_LOD" + std::to_string(n + 1) + _base.extension().string());

		if (!std::filesystem::exists(_lodPath)) continue;

		m_spLodModels[n] = KdAssets::Instance().m_modeldatas.GetData(_lodPath.generic_string());
	}
}

std::shared_ptr<KdModelData> MapObject::GetDrawModel(const Math::Vector3& camPos)
{
	// LODが1つも無いオブジェクトは、いつも元のモデル
	if (!m_spLodModels[0] && !m_spLodModels[1]) return m_spModel;

	const float _dist = (m_mWorld.Translation() - camPos).Length();

	// 今のLODより遠ければ上げる。戻るのは、境目より少し近づいたときだけ
	int _level = m_lodLevel;
	for (int n = 0; n < kLodNum; ++n)
	{
		const float _border = kLodDistance[n];
		if (_level <= n && _dist > _border)               _level = n + 1;
		else if (_level == n + 1 && _dist < _border * kLodHysteresis) _level = n;
	}
	m_lodLevel = _level;

	// 選んだLODのモデルが無ければ、近いほうの用意されているモデルを使う
	for (int n = m_lodLevel; n > 0; --n)
	{
		if (m_spLodModels[n - 1]) return m_spLodModels[n - 1];
	}
	return m_spModel;
}

std::shared_ptr<KdModelData> MapObject::GetShadowModel() const
{
	for (int n = kLodNum - 1; n >= 0; --n)
	{
		if (m_spLodModels[n]) return m_spLodModels[n];
	}
	return m_spModel;
}

void MapObject::ResetEvent()
{
	if (!m_isRotating) return;

	m_mWorld = m_eventStartWorld;
	m_isRotating = false;
	m_RotFrame = 0.0f;
	m_progress = 0.0f;
}
