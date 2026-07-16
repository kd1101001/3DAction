#pragma once

class Attack
{
public:

	Attack(){}
	~Attack(){}

	void Init();
	void Update();
	void PostUpdate();
	void DrawDebug();

	void SetPos(const Math::Vector3& _pos)
	{
		m_pos = _pos;
	}

private:

	// 当たり判定クラス
	std::unique_ptr<KdCollider> m_pCollider = nullptr;

	// デバッグ情報クラス
	std::unique_ptr<KdDebugWireFrame> m_pDebugWire = nullptr;

	// 座標
	Math::Vector3 m_pos = {};

	// 半径の設定
	float m_radius = 2.0f;
};