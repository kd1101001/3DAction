#pragma once

// クールタイムを管理するだけの小さなクラス
class CoolTimer
{
public:

	void Init(float coolTime)
	{
		m_coolTime = coolTime;
		m_remain = 0.0f;			// 最初は使える
	}

	void Start()				 { m_remain = m_coolTime; }
	void Reduce(float time)		 { m_remain = std::max(0.0f, m_remain - time); }
	void Update(float deltaTime) { Reduce(deltaTime); }

	bool  IsReady()  const { return m_remain <= 0.0f; }

	// 残りの割合(1.0 = 使った直後、0.0 = 使える)
	float GetRatio() const { return m_coolTime > 0.0f ? m_remain / m_coolTime : 0.0f; }

private:

	float m_coolTime = 0.0f;	// 秒
	float m_remain = 0.0f;	// 秒
};