#pragma once

#include "../EnemyBase.h"

class KnockBackBase;

enum
{
	eNone,
	eAttack,
	eForwardAttack,
	eRotationAttack
};

class Boss : public EnemyBase
{
public:
	Boss() {}
	~Boss() {}

	void Init()			override;
	void Update()		override;
	void PostUpdate()	override;
	void Clear()		override;

	void ChaseTarget();
	void PushOther(const std::shared_ptr<KdGameObject>& _target, KdCollider::CollisionResult& _ret);
	void CheckEnemyAhead();

	void ClearColorShape();

private:

	void Attack();
	void ForwardAttack();
	void RotationAttack();
	void AttackManager();

	static constexpr float	kAttackFrame = 180.0f;	// 攻撃を発生させる最大フレーム
	static constexpr float	kRotationAttackDistance = 7.0f;	// 回転攻撃発生距離
	static constexpr float	kForwardAttackDistance = 20.0f;	// 前方攻撃発生距離
	float					m_attackFrame = 0.0f;		// 攻撃を発生させるためのフレーム
	float					m_targetDistance = 0.0f;// ターゲットまでの距離
	int						m_attackCnt = 0;		// 攻撃のカウント
	UINT					m_attackType = eNone;

	// 突進距離用の変数
	static constexpr float	kDashMinDistance = 5.0f;
	static constexpr float	kDashMaxDistance = 20.0f;
	Math::Vector3			m_dashStartPos = {};
	float					m_dashDistance = 0.0f;
	float					m_baseDepth = 0.0f;
	float					m_forwardAttackElapsed = 0.0f;

	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float m_StopDistance = 2.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float m_SlowDownDistance = 2.5f;

	static constexpr float kFrontCheckDistance = 3.0f;
	static constexpr float kFrontCheckDotThreshold = 0.7f;

	bool m_isPushingEnemy = false;
	bool m_isPlayerAhead = false;

	std::shared_ptr<KdTexture>		m_spTex = nullptr;

	std::weak_ptr<KdEffekseerObject> m_wpAttackEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpForwardAttackEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpForwardAttackBumpEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpRotationAttackEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpRotationAttackRainEfk = {};
	bool							 m_isAttackEfk  = false;
	bool							 m_isAtkBumpEfk = false;
	bool							 m_isAtkRainEfk = false;

	// カラースフィアのID
	int m_colorShapeID = -1;

	// 
	bool m_isSound = false;
};