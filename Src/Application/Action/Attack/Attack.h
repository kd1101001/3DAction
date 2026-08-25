#pragma once

class Sword;
class TPSCamera;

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

	void SetPlayerPos(const Math::Vector3& _playerPos)
	{
		m_playerPos = _playerPos;
	}

	void SetSword(const std::shared_ptr<Sword>& _sword)
	{
		m_wpSword = _sword;
	}

	void SetCamera(const std::shared_ptr<TPSCamera>& _camera)
	{
		m_wpCamera = _camera;
	}

	// 攻撃回数（コンボ数）の設定
	void SetAttackCnt(const int _attackCnt, const int _attackCntMax)
	{
		m_attackCnt = _attackCnt;
		m_attackCntMax = _attackCntMax;
	}

	void SetSwordPos(const Math::Vector3& _swordPos)
	{
		m_pos = _swordPos;
	}

	void SetEnableCnt(const int _cnt)
	{
		m_enableCnt = _cnt;
	}

	void SetAttackEnableTime(const int _time)
	{
		m_attackEnableTime = _time;
	}

	bool IsExpired()const { return m_isExpired; }

private:

	// この攻撃インスタンスで既にヒットさせた相手を記録する
	// (同じ振りの間、同じ敵に何度も当たらないようにするため)
	std::unordered_set<KdGameObject*> m_hitObjects;

	// 当たり判定クラス
	std::unique_ptr<KdCollider> m_pCollider = nullptr;

	// デバッグ情報クラス
	std::unique_ptr<KdDebugWireFrame> m_pDebugWire = nullptr;

	std::weak_ptr<Sword> m_wpSword;
	std::weak_ptr<TPSCamera> m_wpCamera;

	// 座標
	Math::Vector3 m_pos = {};

	// プレイヤーの座標
	Math::Vector3 m_playerPos = {};

	// 攻撃タイプ
	AttackType m_type = light;

	// 半径の設定
	float m_radius = 1.0f;

	// 攻撃の回数（コンボ数）
	int m_attackCnt = 0;
	// 攻撃の回数（コンボ最大数）
	int m_attackCntMax = 0;

	// 攻撃有効時間
	int m_enableCnt = 0;
	// 攻撃有効時間の初期値
	int m_attackEnableTime = 0;

	// 有効期限フラグ
	bool m_isExpired = false;
};