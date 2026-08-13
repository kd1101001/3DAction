#pragma once

class KnockBackBase
{
public:
	KnockBackBase() { Init(); }
	~KnockBackBase(){}

	virtual void Init();

	virtual void Update() {}

	virtual void SetPos(Math::Vector3& _spPos)
	{
		m_spPos = std::shared_ptr<Math::Vector3>(&_spPos, [](Math::Vector3*) {});
	}

	virtual void SetPlayerPos(const Math::Vector3& _playerPos)
	{
		m_playerPos = _playerPos;
	}

	void SetPlayerForWardDir(const Math::Vector3& _dir)
	{
		m_playerForWardDir = _dir;
	}

	// 攻撃側が計算した方向を直接指定する(以後DicideDir側での上書きをスキップさせる)
	void SetKnockBackDir(const Math::Vector3& dir)
	{
		m_dir = dir;
		m_isExplicitDir = true;
	}

	// ノックバック速度の設定
	void SetSpeed(const float _InitSpeed = 0.0f, const float _speedAdd = 0.0f, const float _speedMax = 0.0f);

	// 期限フラグのセット
	inline void SetExpired(const bool _isExpired) { m_isExpired = _isExpired; }

	// 期限フラグの取得
	inline bool IsExpired()const { return m_isExpired; }

	// 発動フラグ
	inline bool isAction()const { return m_isAction; }

protected:

	// ノックバック対象の座標
	std::shared_ptr<Math::Vector3> m_spPos = nullptr;

	// 攻撃座標をセットする
	Math::Vector3 m_playerPos = {};

	// プレイヤーの前方方向をセットする
	Math::Vector3 m_playerForWardDir = {};

	// 方向ベクトル
	Math::Vector3 m_dir = {};

	// 明示的に方向が指定済みかどうか
	bool m_isExplicitDir = false;

	// 期限フラグ
	bool m_isExpired = false;

	// 発動フラグ
	bool m_isAction = false;

	// ノックバックのオフセット
	float m_offset = 1.0f;

	// ノックバック速度
	float m_knockBackSpeed = 0.0f;

	// ノックバック速度の加算
	float m_knockBackSpeedAdd = 0.0f;

	// ノックバック速度の最大値
	float m_knockBackSpeedMax = 0.0f;

private:

};