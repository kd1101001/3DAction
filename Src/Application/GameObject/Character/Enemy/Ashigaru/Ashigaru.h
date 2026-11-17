#pragma once

#include "../EnemyBase.h"

class KnockBackBase;
class Attack;

class Ashigaru : public EnemyBase
{
public:
	Ashigaru() {}
	~Ashigaru() {}

	void Init()			override;
	void Update()		override;

	void SetModel(const std::shared_ptr<KdModelWork>& _spModel)
	{
		m_spModel = _spModel;
	}

	void ChaseTarget();
	void CancelAttack() override;

private:

	// 大きさ(m_bodyScale)を含めて、ワールド行列を作る
	void UpdateWorldMatrix();

	void UpdateAttackHit();
	void CreateAttackBox();

	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float m_StopDistance = 1.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float m_SlowDownDistance = 1.5f;

	// 攻撃するまでのフレーム
	float m_attackFrame = 0;
	std::shared_ptr<Attack> m_spAttack = nullptr;

	// 攻撃の間隔(フレーム)。攻撃のたびに、この範囲からランダムに決め直す
	static constexpr float kAttackIntervalMin = 120.0f;
	static constexpr float kAttackIntervalMax = 240.0f;
	float m_attackInterval = kAttackIntervalMin;
	void ResetAttackInterval();

	static constexpr float kRetryMinRate = 0.5f;  // 戻した後の最小(上限に対する割合)
	static constexpr float kRetryMaxRate = 0.9f;  // 戻した後の最大

};