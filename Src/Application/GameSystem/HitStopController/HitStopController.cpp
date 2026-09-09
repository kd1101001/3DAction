#include "HitStopController.h"

void HitStopController::Update(const float deltaTime)
{
	// ヒットストップタイマーが0より大きい場合、ヒットストップ中とみなす
	if (m_hitStopTimer > 0.0f)
	{
		// ヒットストップタイマーを減算する
		m_hitStopTimer -= deltaTime;

		// ヒットストップ中はデルタタイムを0にする
		m_DeltaTime = 0.0f;

		return;
	}

	// ヒットストップが終了した場合、通常のデルタタイムを使用する
	m_DeltaTime = deltaTime;

	if (m_slowScale < kSlowScaleMax)
	{
		// 経過時間(実時間)で進行度を計算し、0~1にクランプしてからイージングに渡す
		m_slowElapsed += deltaTime;
		float t = std::min(m_slowElapsed / m_hitStopTimer, 1.0f);
		float eased = KdEase::OutSine(t);   // 0~1の範囲で使う(本来の用途通り)

		m_slowScale = kSlowScaleMin + (kSlowScaleMax - kSlowScaleMin) * eased;
	}
}

void HitStopController::SetSlowMotion(const float slowScale)
{
	// スローの値が最小値より小さい場合は最小値を代入する
	if (slowScale < kSlowScaleMin)
	{
		m_slowScale = kSlowScaleMin;
	}
	// 最大値より大きい場合は最大値を代入する
	else if (slowScale > kSlowScaleMax)
	{
		m_slowScale = kSlowScaleMax;
	}
	else
	{
		// スロースケールを代入
		m_slowScale = slowScale;
	}
}
