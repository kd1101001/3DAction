#pragma once

class HitStopController
{
public:
	HitStopController(){}
	~HitStopController(){}

	// デルタタイムを更新する
	void Update(const float deltaTime);

	// ヒットストップタイマーを設定する
	void SetHitStopTimer(const float timer) { m_hitStopTimer = timer; }

	// スローモーションの強度を設定
	// 0.1 ∼ 0.9 の値を代入する
	void SetSlowMotion(const float slowScale);

	// デルタタイムを取得する
	float GetDeltaTime() const { return m_DeltaTime; }

private:

	// デルタタイム
	float m_DeltaTime = 0.0f;

	// ヒットストップタイマー
	float m_hitStopTimer = 0.0f;

	// スローモーションのフレーム
	float m_slowScale = 0.0f;
	float m_slowScaleAdd = 0.0f;
	const float kSlowScaleMin = 0.01f;
	const float kSlowScaleMax = 1.0f;

};