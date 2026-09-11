#pragma once

class Arrow : public KdGameObject
{
public:

	Arrow();
	~Arrow();

	void Init()override;
	void Update()override;

	void Shot(const Math::Vector3& startPos, const Math::Vector3& targetPos);

	void SetExpired(bool isExpired) { m_isExpired = isExpired; }

	Math::Matrix GetMatrix() const { return m_mWorld; }

private:

	Math::Vector3 m_pos = {};
	Math::Vector3 m_move = {};
	Math::Vector3 m_dir = {};
	static constexpr float kGravity = 0.005f;
	static constexpr float kSpeed = 0.75f;
};