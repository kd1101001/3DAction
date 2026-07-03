#pragma once
//#include "../MapEditor/MapEditor.h"

class MapObject : public KdGameObject
{
public:
	void Init() override {}

	void SetAsset(const std::string& fileName) override
	{
		m_fileName = fileName;
		m_modelWork.SetModelData(fileName);

		// クリック選択用の当たり判定登録(モデル形状そのまま使用)
		m_pCollider = std::make_unique<KdCollider>();
		m_pCollider->RegisterCollisionShape("Pick", m_modelWork.GetData(), KdCollider::TypeEditorPick);
	}

	void DrawLit() override
	{
		if (!m_modelWork.IsEnable()) { return; }

		KdShaderManager::Instance().m_StandardShader.DrawModel(m_modelWork, m_mWorld);
	}

	void SetRotation(const Math::Vector3& _rot)
	{
		m_mWorld =
			Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(_rot.x)) *
			Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(_rot.y)) *
			Math::Matrix::CreateRotationZ(DirectX::XMConvertToRadians(_rot.z));

		m_rot = _rot;
	}

	inline Math::Vector3 GetRotation() const
	{
		return m_rot;
	}

	const std::string& GetFileName() const { return m_fileName; }
	KdModelWork& WorkModel() { return m_modelWork; }

	// ImGuizmoでの操作結果をそのまま反映するため、行列を直接書き込む関数
	void SetWorldMatrix(const Math::Matrix& mat) { m_mWorld = mat; }

	// 識別四用の名前
	const std::string& GetObjectName() const { return m_objectName; }
	void SetObjectName(const std::string& name) { m_objectName = name; }

	// 当たり判定タイプ
	UINT GetCollisionType() const { return m_collisionType; }
	void SetCollisionType(UINT _type) { m_collisionType = _type; }

private:
	std::string  m_fileName;
	std::string  m_objectName; // 識別用の名前
	KdModelWork  m_modelWork;

	UINT m_collisionType = KdCollider::TypeGround; // 当たり判定タイプフラグ

	Math::Vector3 m_rot = Math::Vector3::Zero;

	bool m_isSelected = false; // エディタ上での選択状態
};