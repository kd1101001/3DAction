#pragma once

class MapObject : public KdGameObject
{
public:
	void Init() override {}

	// ファイルパスから読み込む版、仮想関数のオーバーライド
	void SetAsset(const std::string& fileName) override;

	// 既に読み込み済みのモデルデータを直接受け取る版(再ロードなし)
	void SetAsset(const std::shared_ptr<KdModelData>& modelData, const std::string& fileName);

	void DrawLit() override;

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
	std::shared_ptr<KdModelData> GetModel()
	{
		if (!m_spModel) return nullptr;

		return m_spModel;
	}

	// ImGuizmoでの操作結果をそのまま反映するため、行列を直接書き込む関数
	void SetWorldMatrix(const Math::Matrix& mat) { m_mWorld = mat; }

	// 識別四用の名前
	const std::string& GetObjectName() const { return m_objectName; }
	void SetObjectName(const std::string& name) { m_objectName = name; }

	// オブジェクトの種類を返す
	const std::string& GetType() const
	{
		static const std::string kType = "StaticProp";
		return kType;
	}

	// 当たり判定タイプ
	UINT GetCollisionType() const { return m_collisionType; }
	void SetCollisionType(UINT _type) { m_collisionType = _type; }

private:
	std::string  m_fileName;
	std::string  m_objectName; // 識別用の名前
	std::shared_ptr<KdModelData> m_spModel = nullptr;

	UINT m_collisionType = KdCollider::TypeGround; // 当たり判定タイプフラグ

	Math::Vector3 m_rot = Math::Vector3::Zero;

	bool m_isSelected = false; // エディタ上での選択状態
};