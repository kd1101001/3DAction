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

	void ChaseTarget();
	void CancelAttack() override;

private:

	void UpdateAttackHit();
	void CreateAttackBox();

	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float kStopDistance = 1.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float kSlowDownDistance = 1.5f;
	// プレイヤーを追いかける最大の距離
	static constexpr float kSearchMaxDistance = 15.0f;
	// 追いかけ始めてから、プレイヤーの方向へ動き出すまでの時間(60FPS換算のフレーム)
	static constexpr float kSearchStartFrame = 30.0f;
	// 向きと進行方向の差が、これより小さくなったら、加速を始める
	static constexpr float kTurnDirThreshold = 0.8f;
	// 遠くの敵(Mid / Far)が、待機中に攻撃までの時間を戻す速さ
	static constexpr float kIdleAttackDecay = 0.2f;

	// 攻撃のアニメーション
	static constexpr float kAttackBlend = 15.0f;
	static constexpr float kAttackBoxStartTime = 10.0f;	// 攻撃のアニメーションが、この時間を過ぎたら判定を出す

	// 攻撃の判定(ボックスの半分の大きさ・前へずらす距離。体の大きさを掛けて使う)
	static constexpr float kAttackHalfWidth = 0.5f;
	static constexpr float kAttackHalfHeight = 1.0f;
	static constexpr float kAttackHalfDepth = 0.6f;
	static constexpr float kAttackForwardOffset = 0.25f;
	static constexpr float kAttackHitStartFrame = 12.0f;
	static constexpr float kAttackHitFrame = 10.0f;
	static constexpr int   kAttackDamage = 2;
	static constexpr int   kAttackEnableFrame = 45;

	// 攻撃するまでのフレーム
	float m_attackFrame = 0;
	std::shared_ptr<Attack> m_spAttack = nullptr;

	// 今の攻撃で、判定(m_spAttack)を作ったか
	bool m_isAttackBoxCreated = false;

	// プレイヤーを追いかけ始めてからの時間(60FPS換算のフレーム)
	float m_searchRangeFrame = 0.0f;

	// 攻撃の間隔(フレーム)。攻撃のたびに、この範囲からランダムに決め直す
	static constexpr float kAttackIntervalMin = 120.0f;
	static constexpr float kAttackIntervalMax = 240.0f;
	float m_attackInterval = kAttackIntervalMin;
	void ResetAttackInterval();

	static constexpr float kRetryMinRate = 0.5f;  // 戻した後の最小(上限に対する割合)
	static constexpr float kRetryMaxRate = 0.9f;  // 戻した後の最大

};
