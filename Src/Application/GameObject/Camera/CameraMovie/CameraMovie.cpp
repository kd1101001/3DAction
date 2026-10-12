#include "CameraMovie.h"

void CameraMovie::Start(const Pose& from, const Pose& to, float duration)
{
	m_fromPose = from;
	m_toPose = to;
	m_nowPose = from;

	m_duration = std::max(duration, 0.001f);
	m_elapsed = 0.0f;

	m_isPlaying = true;
	m_isFinished = false;
}

void CameraMovie::Update(float deltaTime)
{
	if (!m_isPlaying) return;

	m_elapsed += deltaTime;

	float _t = std::clamp(m_elapsed / m_duration, 0.0f, 1.0f);

	// 緩やかに始まり緩やかに終わる補間(smoothstep)
	float _rate = _t * _t * (3.0f - 2.0f * _t);

	m_nowPose.localPos = Math::Vector3::Lerp(m_fromPose.localPos, m_toPose.localPos, _rate);
	m_nowPose.degAng = Math::Vector3::Lerp(m_fromPose.degAng, m_toPose.degAng, _rate);

	if (_t >= 1.0f)
	{
		m_isPlaying = false;
		m_isFinished = true;
	}
}