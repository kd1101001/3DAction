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
	}
	else
	{
		// ヒットストップが終了した場合、通常のデルタタイムを使用する
		m_DeltaTime = deltaTime;

		if (m_slowScale >= kSlowScaleMax)
		{
			m_slowScale = kSlowScaleMax;
		}
		else
		{
			if (m_slowScale >= kSlowScaleMin)
			{
				// デルタタイムにスローを乗算
				m_DeltaTime *= m_slowScale;

				// スローを徐々に早くする
				m_slowScale += m_slowScaleAdd;

				// 徐々に早くする
				m_slowScaleAdd += KdEase::InSine(m_slowScaleAdd);
			}
		}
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

	// スロー加算値を設定
	m_slowScaleAdd = 0.01f;
}
