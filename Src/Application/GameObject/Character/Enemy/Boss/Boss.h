#pragma once

#include "../EnemyBase.h"

class KnockBackBase;

class Boss : public EnemyBase
{
public:
	Boss() {}
	~Boss() {}

	void Init()			override;
	void Update()		override;
	void PostUpdate()	override;

	void SetModel(const std::shared_ptr<KdModelWork>& _spModel)
	{
		m_spModel = _spModel;
	}

	void ChaseTarget();
	void PushOther(const std::shared_ptr<KdGameObject>& _target, KdCollider::CollisionResult& _ret);
	void CheckEnemyAhead();

private:

	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float m_StopDistance = 2.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float m_SlowDownDistance = 2.5f;

	static constexpr float kFrontCheckDistance = 3.0f;
	static constexpr float kFrontCheckDotThreshold = 0.7f;

	bool m_isPushingEnemy = false;
	bool m_isPlayerAhead = false;
	
	// 攻撃をしているか
	bool m_isAttack = false;
};