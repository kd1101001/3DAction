#pragma once

class HitStopController
{
public:
	HitStopController() {}
	~HitStopController() {}

	// デルタタイムを更新する
	void Update(const float deltaTime);

	// ヒットストップタイマーを設定する
	void SetHitStopTimer(const float timer) { m_hitStopTimer = timer; }

	// スローモーション(ヒットスロー)を始める
	//   duration  … 元の速さに戻るまでの時間(実時間の秒)
	//   slowScale … 始めの速さ(0.01〜1.0。小さいほど遅い。そこから元の速さへ戻っていく)
	// スロー中に呼んだ場合は無視する(連続ヒットで、スローが延びないように)
	void SetSlowMotion(float duration, float slowScale);

	// デルタタイムを取得する
	float GetDeltaTime() const { return m_DeltaTime; }

private:

	// デルタタイム
	float m_DeltaTime = 0.0f;

	// ヒットストップタイマー
	float m_hitStopTimer = 0.0f;

	// スローモーション(m_slowDurationが0より大きければ、スロー中)
	float m_slowDuration = 0.0f;	// 元の速さに戻るまでの時間(実時間の秒)
	float m_slowStartScale = 1.0f;	// 始めの速さ
	float m_slowElapsed = 0.0f;		// スローを始めてからの経過時間(実時間の秒)

	static constexpr float kSlowScaleMin = 0.01f;
	static constexpr float kSlowScaleMax = 1.0f;

};