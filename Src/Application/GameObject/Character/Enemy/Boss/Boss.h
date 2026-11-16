#pragma once

#include "../EnemyBase.h"

class KnockBackBase;
class Sword;
class Attack;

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

	void SetSword(const std::shared_ptr<Sword>& sword)
	{
		m_wpSword = sword;
	}

	bool IsFindPlayer()const { return m_isFindPlayer; }

	int GetHP()const { return m_hp; }

	float GetDegAngY();

	// 攻撃中(予告表示の間を含む)は、プレイヤーに押されない
	bool IsPush() const override { return !m_isAttack; }

private:

	void CancelAttack() override;
	bool IsFloatable() const override { return false; }
	void AttackAction();
	void ForwardAttack();
	void RotationAttack();
	void AttackManager();

	// 攻撃を始める。のけぞり・転倒より攻撃を優先し、それらを打ち切ってから始める
	void BeginAttack(UINT attackType);

	// 黒い靄を出し続ける(生きている間)
	void UpdateMist();
	float m_mistTimer = 0.0f;
	static constexpr float kMistInterval = 6.0f;	// 靄を出す間隔(フレーム)

	void UpdateAttackHit();                 // 攻撃判定を更新し、期限切れなら破棄する
	bool m_isAttackHitCreated = false;      // 現在の攻撃で、判定(m_spAttack)を生成済みか

	static constexpr float kBossScale = 2.5f;

	// 回転攻撃の判定(仮の値)
	static constexpr float kRotationHitStartTime = 20.0f;   // 判定を出すアニメーション時間
	static constexpr float kRotationHitFrame = 20.0f;   // 判定が出続けるフレーム数
	static constexpr int   kRotationDamage = 5;

	// 突進攻撃の判定(仮の値)
	static constexpr float kDashHitWidth = 5.0f;   // 予告ボックスと同じ幅
	static constexpr float kDashHitHeight = 1.5f;   // 判定の高さ(半分)
	static constexpr float kDashHitFrame = 8.0f;   // 判定が出続けるフレーム数
	static constexpr int   kDashDamage = 8;

	static constexpr float	kAttackFrame = 180.0f;	// 攻撃を発生させる最大フレーム
	static constexpr float	kRotationAttackDistance = 9.0f;	// 回転攻撃発生距離
	static constexpr float	kForwardAttackDistance = 30.0f;	// 前方攻撃発生距離
	float					m_attackFrame = 0.0f;		// 攻撃を発生させるためのフレーム
	float					m_targetDistance = 0.0f;// ターゲットまでの距離
	int						m_attackCnt = 0;		// 攻撃のカウント
	UINT					m_attackType = eNone;

	// 突進距離用の変数
	static constexpr float	kDashMinDistance = 5.0f;
	static constexpr float	kDashMaxDistance = 30.0f;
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

	std::shared_ptr<KdTexture>		 m_spTex = nullptr;

	std::shared_ptr<Attack>			 m_spAttack = nullptr;

	std::weak_ptr<Sword>			 m_wpSword = {};

	std::weak_ptr<KdEffekseerObject> m_wpAttackEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpForwardAttackEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpForwardAttackBumpEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpRotationAttackEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpRotationAttackRainEfk = {};
	bool							 m_isAttackEfk = false;
	bool							 m_isAtkBumpEfk = false;
	bool							 m_isAtkRainEfk = false;

	// カラースフィアのID
	int m_colorShapeID = -1;

	// プレイヤーを見つけたか
	bool m_isFindPlayer = false;

	bool IsRemoveOnDead() const override { return false; }	// ボスは倒れたまま残す
};