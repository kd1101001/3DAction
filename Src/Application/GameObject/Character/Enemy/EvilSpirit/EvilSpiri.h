#pragma once

#include "../EnemyBase.h"

class KnockBackBase;
class Attack;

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

	void ChaseTarget();
	void CancelAttack() override;

private:

	void UpdateAttackHit();
	void CreateAttackBox();

	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float m_StopDistance = 1.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float m_SlowDownDistance = 1.5f;

	// 攻撃するまでのフレーム
	float m_attackFrame = 0;
	std::shared_ptr<Attack> m_spAttack = nullptr;
	static constexpr float kAttackFrame = 60;

	static constexpr float kRetryMinRate = 0.5f;  // 戻した後の最小(上限に対する割合)
	static constexpr float kRetryMaxRate = 0.9f;  // 戻した後の最大

};