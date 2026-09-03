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
	}
}