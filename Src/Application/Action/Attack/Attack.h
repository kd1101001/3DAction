#pragma once

class Sword;
class TPSCamera;

class Attack
{
public:

	enum AttackType
	{
		light,
		heavy,
		special
	};
	enum AttackState
	{
		none,
		ready,
		active,
		end
	};
	enum ColliderType
	{
		sphere,
		box
	};

	void SetType(const AttackType _type) { m_type = _type; }
	AttackType GetType()const { return m_type; }

	Attack() {}
	~Attack() {}

	void Init();
	void Update();
	void PostUpdate();
	void DrawDebug();

	void SetPlayerPos(const Math::Vector3& _playerPos)
	{
		m_playerPos = _playerPos;
	}

	void SetMatrix(const Math::Matrix& mWorld, float angle)
	{
		m_mPlayerWorld = mWorld;
		m_angle = angle;
	}

	void SetSword(const std::shared_ptr<Sword>& _sword)
	{
		m_wpSword = _sword;
	}

	void SetCamera(const std::shared_ptr<TPSCamera>& _camera)
	{
		m_wpCamera = _camera;
	}

	void SetColliderType(ColliderType _type)
	{
		m_colliderType = _type;
	}

	// 攻撃回数（コンボ数）の設定
	void SetAttackCnt(int _attackCnt, int _attackCntMax, int dmg)
	{
		m_attackCnt = _attackCnt;
		m_attackCntMax = _attackCntMax;
		m_dmg = dmg;
		m_isHitStop = false;
	}

	void SetBoxSize(const Math::Vector3& boxSize)
	{
		m_boxSize = boxSize;
	}

	void SetSwordPos(const Math::Vector3& _swordPos)
	{
		m_pos = _swordPos;
	}

	void SetEnableCnt(const int _cnt)
	{
		m_enableCnt = _cnt;
	}

	// 攻撃判定が出現するフレーム（アタック開始からの経過フレーム）
	void SetHitStartFrame(const float _frame)
	{
		m_hitStartFrame = _frame;
	}

	// 攻撃判定が出続けるフレーム数
	void SetHitFrame(const float _frame)
	{
		m_hitFrame = _frame;
	}

	void SetAttackPath(const std::string& path)
	{
		m_attackPath = path;
	}

	void SetSEStartFrame(const std::string& attackSEName, float frame, int attackSENum)
	{
		m_attackSEName = attackSEName;
		m_SEStartFrame = frame;
		m_attackSENum = attackSENum;
	}

	void SetTarget(const std::shared_ptr<KdGameObject>& target)
	{
		m_wpSpecificTarget = target;
	}

	void SetHitType(const KdCollider::Type hitType)
	{
		m_hitType = hitType;
	}

	bool IsExpired()const { return m_isExpired; }

private:

	void SphereCheck();
	void BoxCheck();
	void OnHit(const std::shared_ptr<KdGameObject>& obj);

	// この攻撃インスタンスで既にヒットさせた相手を記録する
	// (同じ振りの間、同じ敵に何度も当たらないようにするため)
	std::unordered_set<KdGameObject*> m_hitObjects;

	// 当たり判定クラス
	std::unique_ptr<KdCollider> m_pCollider = nullptr;

	// デバッグ情報クラス
	std::unique_ptr<KdDebugWireFrame> m_pDebugWire = nullptr;

	std::weak_ptr<Sword> m_wpSword;
	std::weak_ptr<TPSCamera> m_wpCamera;

	std::weak_ptr<KdEffekseerObject> m_wpSpecialEffect;
	std::weak_ptr<KdEffekseerObject> m_wpHeavyAttackGroundEffect;

	// 指定されていればそのターゲットにのみ攻撃する
	std::weak_ptr<KdGameObject> m_wpSpecificTarget;

	// エフェクトのパス
	std::string m_effectPath = "";
	std::string m_attackPath = "";

	// 座標
	Math::Vector3 m_pos = {};
	Math::Vector3 m_offsetPos = {};

	// プレイヤーの座標
	Math::Vector3 m_playerPos = {};

	// ボックス当たり判定のサイズ
	Math::Vector3 m_boxSize = {};

	Math::Matrix m_mBoxWorld = Math::Matrix::Identity;
	Math::Matrix m_mPlayerWorld = Math::Matrix::Identity;
	float m_angle = 0.0f;

	// 攻撃タイプ
	AttackType m_type = light;

	// 通常はボックス
	ColliderType m_colliderType = box;

	KdCollider::Type m_hitType = KdCollider::TypeDamage;

	// 半径の設定
	float m_radius = 1.0f;

	// 攻撃の回数（コンボ数）
	int m_attackCnt = 0;
	// 攻撃の回数（コンボ最大数）
	int m_attackCntMax = 0;

	// 攻撃有効時間
	float m_enableCnt = 0;

	// 攻撃開始からの経過フレーム
	float m_elapsedFrame = 0.0f;
	// 攻撃判定が出現するフレーム
	float m_hitStartFrame = 0.0f;
	// 攻撃判定が出続けるフレーム数
	float m_hitFrame = 0.0f;

	float m_effectAngleY = 0.0f;

	// ヒットストップフラグ
	bool m_isHitStop = false;
	// ヒットカウントのキャッシュ
	int m_hitCntCache = -1;

	// エフェクトが出ているか
	bool m_isEffect = false;

	// 有効期限フラグ
	bool m_isExpired = false;

	float m_SEStartFrame = 0.0f;
	bool m_isAttackSE = false;
	std::string m_attackSEName = "";

	int m_attackSENum = 0;
	float m_attackSEFrame = 0.0f;

	int m_dmg = 0;
};