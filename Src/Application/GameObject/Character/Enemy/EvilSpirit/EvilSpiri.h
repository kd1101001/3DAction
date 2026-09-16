#pragma once

#include "../EnemyBase.h"

class KnockBackBase;

class EvilSpirit : public EnemyBase
{
public:
	EvilSpirit(){}
	~EvilSpirit(){}

	void Init()			override;
	void Update()		override;

	void SetModel(const std::shared_ptr<KdModelWork>& _spModel)
	{
		m_spModel = _spModel;
	}

	void SetIsLeader(bool isLeader) { m_isLeader = isLeader; }
	bool IsLeader() const { return m_isLeader; }
	void SetLeader(const std::shared_ptr<EvilSpirit>& leader) { m_wpLeader = leader; }
	void SetFormationOffset(const Math::Vector3& offset) { m_formationOffset = offset; }


	void ChaseTarget();

private:

	// リーダーを中心とした簡易追従(索敵・当たり判定回避なし)
	void FollowLeader();

	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float m_StopDistance = 1.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float m_SlowDownDistance = 1.5f;

	bool m_isLeader = false;
	std::weak_ptr<EvilSpirit> m_wpLeader;
	Math::Vector3 m_formationOffset = {};

};