#pragma once

class Attack
{
public:

	enum AttackType
	{
		light,
		heavy
	};
	void SetType(const AttackType _type) { m_type = _type; }
	AttackType GetType()const { return m_type; }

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

	void SetPlayerPos(const Math::Vector3& _playerPos)
	{
		m_playerPos = _playerPos;
	}

	bool IsExpired()const { return m_isExpired; }

private:

	// 当たり判定クラス
	std::unique_ptr<KdCollider> m_pCollider = nullptr;

	// デバッグ情報クラス
	std::unique_ptr<KdDebugWireFrame> m_pDebugWire = nullptr;

	// 座標
	Math::Vector3 m_pos = {};

	// プレイヤーの座標
	Math::Vector3 m_playerPos = {};

	// 攻撃タイプ
	AttackType m_type = light;

	// 半径の設定
	float m_radius = 5.0f;

	// 攻撃有効時間
	int m_enableCnt = 0;

	// 有効期限フラグ
	bool m_isExpired = false;
};