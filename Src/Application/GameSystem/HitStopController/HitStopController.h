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

	// デルタタイムを取得する
	float GetDeltaTime() const { return m_DeltaTime; }

private:

	// デルタタイム
	float m_DeltaTime = 0.0f;

	// ヒットストップタイマー
	float m_hitStopTimer = 0.0f;

};