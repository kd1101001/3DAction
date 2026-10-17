#include "CameraMovie.h"

namespace
{
	// 位置も注視点も同じ割合で直線補間する
	CameraMovie::WorldPose LerpPose(const CameraMovie::WorldPose& a, const CameraMovie::WorldPose& b, float t)
	{
		// 緩やかに始まり緩やかに終わる(smoothstep)
		float _rate = t * t * (3.0f - 2.0f * t);

		CameraMovie::WorldPose _result;
		_result.pos = Math::Vector3::Lerp(a.pos, b.pos, _rate);
		_result.lookAt = Math::Vector3::Lerp(a.lookAt, b.lookAt, _rate);
		_result.degAng = Math::Vector3::Lerp(a.degAng, b.degAng, _rate);
		return _result;
	}
}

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

void CameraMovie::StartWorld(const WorldPose& from, const WorldPose& to, float goTime, float holdTime, float backTime)
{
	m_fromWorld = from;
	m_toWorld = to;
	m_nowWorld = from;

	m_goTime = std::max(goTime, 0.001f);
	m_holdTime = std::max(holdTime, 0.0f);
	m_backTime = std::max(backTime, 0.001f);

	m_wayType = WayType::eGo;
	m_elapsed = 0.0f;

	m_isPlaying = true;
	m_isFinished = false;
}

void CameraMovie::UpdateWorld(float deltaTime)
{
	if (!m_isPlaying) return;

	m_elapsed += deltaTime;

	switch (m_wayType)
	{
	case WayType::eGo:
	{
		float _t = std::clamp(m_elapsed / m_goTime, 0.0f, 1.0f);
		m_nowWorld = LerpPose(m_fromWorld, m_toWorld, _t);

		if (_t >= 1.0f)
		{
			m_elapsed = 0.0f;
			m_wayType = WayType::eHold;
		}
		break;
	}

	case WayType::eHold:
		m_nowWorld = m_toWorld;

		if (m_elapsed >= m_holdTime)
		{
			m_elapsed = 0.0f;
			m_wayType = WayType::eBack;
		}
		break;

	case WayType::eBack:
	{
		float _t = std::clamp(m_elapsed / m_backTime, 0.0f, 1.0f);
		m_nowWorld = LerpPose(m_toWorld, m_fromWorld, _t);

		if (_t >= 1.0f)
		{
			m_isPlaying = false;
			m_isFinished = true;
		}
		break;
	}
	}
}

void CameraMovie::BeginBack()
{
	if (!m_isPlaying) return;
	if (m_wayType == WayType::eBack) return;

	// 今いる場所から、from へ戻る
	m_toWorld = m_nowWorld;
	m_elapsed = 0.0f;
	m_wayType = WayType::eBack;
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

bool CameraMovie::IsPlayMovie(const std::shared_ptr<KdGameObject>& spTarget)
{
	if (!spTarget) return false;

	if (!m_pDebugWire)
	{
		m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	}

	// ====================================================
	// ボックスの設定
	// ====================================================
	// center: ボックスの中心(ワールド座標)
	// extents: 各軸の「半分」の大きさ(幅6 x 高さ2 x 奥行6なら 3, 1, 3)
	const Math::Vector3 _center = Math::Vector3(10, 1, -18);
	const Math::Vector3 _extents = Math::Vector3(2.5f, 1.0f, 10.0f);

	KdCollider::BoxInfo _boxInfo(KdCollider::TypeBump, DirectX::BoundingBox(_center, _extents));

	Math::Matrix mWorld = Math::Matrix::CreateTranslation(_center);

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	m_pDebugWire->AddDebugBox(mWorld, _extents);

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	if (spTarget->Intersects(_boxInfo, nullptr))
	{
		// 当たった
		return true;
	}
	else
	{
		return false;
	}
}
