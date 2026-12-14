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

	if (m_slowDuration <= 0.0f) return;

	// スロー中: 経過時間(実時間)から進み具合(0〜1)を求め、始めの速さから元の速さへ戻していく
	// (ヒットストップ中は、ここへ来ないので、スローも進まない)
	m_slowElapsed += deltaTime;
	const float _progress = std::min(m_slowElapsed / m_slowDuration, 1.0f);

	// InSine … 始めはゆっくりのまま、後半で一気に元の速さへ戻る
	const float _eased = KdEase::InSine(_progress);
	const float _scale = m_slowStartScale + (kSlowScaleMax - m_slowStartScale) * _eased;

	m_DeltaTime = deltaTime * _scale;

	// 戻りきったら、スローを終える
	if (_progress >= 1.0f)
	{
		m_slowDuration = 0.0f;
	}
}

void HitStopController::SetSlowMotion(float duration, float slowScale)
{
	if (duration <= 0.0f) return;

	// スロー中は、新しく始めない(連続ヒットで、スローが延びたり、やり直しになったりしないように)
	if (m_slowDuration > 0.0f) return;

	m_slowDuration = duration;
	m_slowStartScale = std::clamp(slowScale, kSlowScaleMin, kSlowScaleMax);
	m_slowElapsed = 0.0f;
}
