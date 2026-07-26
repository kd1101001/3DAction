#pragma once

class KnockBackBase
{
public:
	KnockBackBase(){}
	~KnockBackBase(){}

	virtual void Init();

	virtual void Update() {}

	// 吹き飛ばす対象の座標をセットする
	virtual void OnHit(Math::Vector3& _pos){}

	// ①吹き飛ばす対象の座標
	// ②攻撃者の座標
	virtual void OnHit(Math::Vector3& _pos, const Math::Vector3& _targetPos){}

	virtual void SetPos(Math::Vector3& _spPos)
	{
		m_spPos = std::shared_ptr<Math::Vector3>(&_spPos, [](Math::Vector3*) {});
	}

	// 期限フラグのセット
	inline void SetExpired(const bool _isExpired) { m_isExpired = _isExpired; }

	// 期限フラグの取得
	inline bool IsExpired()const { return m_isExpired; }

protected:

	std::shared_ptr<Math::Vector3> m_spPos = nullptr;

	bool m_isExpired = false;

private:

};