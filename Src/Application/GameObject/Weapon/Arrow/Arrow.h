#pragma once

class Arrow : public KdGameObject
{
public:

	Arrow();
	~Arrow();

	void Init()override;
	void Update()override;

	void Shot(const Math::Vector3& startPos, const Math::Vector3& targetPos);

	void SetGroupId(int groupId) { m_groupId = groupId; }
	int GetGroupId() const { return m_groupId; }

	void SetEffect(bool isEffect = false);

	Math::Matrix GetMatrix() const { return m_mWorld; }

private:

	std::weak_ptr<KdEffekseerObject> m_wpEffect;

	Math::Vector3 m_pos = {};
	Math::Vector3 m_move = {};
	Math::Vector3 m_dir = {};
	static constexpr float kGravity = 0.005f;
	static constexpr float kSpeed = 1.0f;

	// グループ内のID
	int m_groupId = -1;
};