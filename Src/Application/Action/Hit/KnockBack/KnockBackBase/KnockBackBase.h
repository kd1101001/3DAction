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

	virtual void SetAttackPos(const Math::Vector3& _attackPos)
	{
		m_attackPos = _attackPos;
	}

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
	Math::Vector3 m_attackPos = {};

	// 期限フラグ
	bool m_isExpired = false;

	// 発動フラグ
	bool m_isAction = false;

private:

};