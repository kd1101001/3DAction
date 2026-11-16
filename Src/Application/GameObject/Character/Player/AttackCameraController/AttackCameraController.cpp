#include "AttackCameraController.h"

#include "../../../Camera/TPSCamera/TPSCamera.h"

#include "../../../../main.h"

void AttackCameraController::Start(const CameraFixData& data, const PlayerPose& pose)
{
	const auto _spCamera = m_wpCamera.lock();
	if (!_spCamera) return;

	if (m_isCameraFix)
	{
		if (data.isOrbit)
		{
			StartOrbit(data, _spCamera->GetPos(), pose.pos);
		}
		return;
	}

	// 開始: 今のカメラ位置と向き
	CameraMovie::WorldPose _from;
	_from.pos = _spCamera->GetPos();
	_from.lookAt = _from.pos + _spCamera->GetMatrix().Backward() * 10.0f;
	_from.degAng = _spCamera->GetDegAng();

	m_cameraDegAng = _from.degAng;
	m_cameraLookHeight = data.lookHeight;
	m_isCameraLookFixed = data.isLookAt || data.isKeepLook || data.isFixedLook;

	// 固定する位置(ワールド座標、またはプレイヤー基準の相対)
	CameraMovie::WorldPose _to;
	_to.degAng = _from.degAng;

	switch (data.space)
	{
	case CameraFixData::Space::Player:
	{
		Math::Vector3 _forward = pose.forwardDir;
		_forward.y = 0.0f;
		_forward.Normalize();

		_to.pos = pose.pos + pose.rightDir * data.pos.x + Math::Vector3::Up * data.pos.y + _forward * data.pos.z;
		break;
	}
	case CameraFixData::Space::Camera:
		// 今のカメラ位置から、指定した量だけ動かす
		_to.pos = _from.pos + data.pos;
		break;
	default:
		_to.pos = data.pos;
		break;
	}

	if (data.isLookAt)
	{
		_to.lookAt = data.lookAt;
	}
	else if (data.isKeepLook)
	{
		// 向きは変えず、位置だけ平行に動かす(Pitch があれば、その分だけ下を向く)
		Math::Vector3 _dir = _from.lookAt - _from.pos;
		const float _length = _dir.Length();
		_dir.Normalize();

		// 今の上下の角度から、Pitch(度)だけ下げる
		const float _newPitch = asinf(std::clamp(_dir.y, -1.0f, 1.0f)) - DirectX::XMConvertToRadians(data.pitch);

		Math::Vector3 _horizontal(_dir.x, 0.0f, _dir.z);
		if (_horizontal.LengthSquared() > 0.0f) _horizontal.Normalize();

		_dir = _horizontal * cosf(_newPitch) + Math::Vector3::Up * sinf(_newPitch);

		_to.lookAt = _to.pos + _dir * _length;
	}
	else
	{
		_to.lookAt = pose.pos + Math::Vector3(0.0f, data.lookHeight, 0.0f);
	}

	// 止まっている時間は、技が終わるまで(Release で戻りへ移る)
	constexpr float kHoldForever = 1.0e9f;
	m_cameraMovie.StartWorld(_from, _to, data.goTime, kHoldForever, data.backTime);

	_spCamera->SetRotateByMouse(false);
	_spCamera->SetMovieWorld(_from.pos, _from.lookAt, m_cameraDegAng);

	m_isCameraFix = true;
	m_isEnemyFade = data.isEnemyFade;
	m_isCameraOrbit = false;
	if (data.isOrbit) StartOrbit(data, _to.pos, pose.pos);   // 切り替え先から周回を始める
}

void AttackCameraController::StartOrbit(const CameraFixData& data, const Math::Vector3& startPos, const Math::Vector3& centerPos)
{
	const Math::Vector3 _rel = startPos - centerPos;
	m_orbitStartAngle = atan2f(_rel.x, _rel.z);
	m_orbitStartRadius = sqrtf(_rel.x * _rel.x + _rel.z * _rel.z);
	m_orbitStartHeight = _rel.y;

	m_orbitData = data;
	m_isCameraOrbit = true;
}

void AttackCameraController::Update(const Math::Vector3& playerPos, float elapsedFrame)
{
	if (!m_isCameraFix) return;

	auto _spCamera = m_wpCamera.lock();
	if (!_spCamera)
	{
		m_isCameraFix = false;
		return;
	}

	if (m_cameraMovie.IsGoing())
	{
		if (m_isCameraOrbit)
		{
			// 技の経過フレームから、周回の進み具合(0〜1)を出す。終わったら、その位置で止まる
			const float _end = std::max(m_orbitData.orbitEndFrame, 0.001f);
			const float _t	 = std::clamp(elapsedFrame / _end, 0.0f, 1.0f);
			const float _e	 = KdEase::InOutSine(_t);

			const float _angle  = m_orbitStartAngle + DirectX::XMConvertToRadians(m_orbitData.orbitDegrees) * _e;
			const float _radius = m_orbitStartRadius + (m_orbitData.orbitRadius - m_orbitStartRadius) * _e;
			const float _height = m_orbitStartHeight + (m_orbitData.orbitHeight - m_orbitStartHeight) * _e;

			CameraMovie::WorldPose _pose;
			_pose.pos	 = playerPos + Math::Vector3(sinf(_angle) * _radius, _height, cosf(_angle) * _radius);
			_pose.lookAt = playerPos + Math::Vector3(0.0f, m_cameraLookHeight, 0.0f);
			_pose.degAng = m_cameraDegAng;
			m_cameraMovie.SetHoldPose(_pose);
		}
		else if (!m_isCameraLookFixed)
		{
			m_cameraMovie.SetTargetLookAt(playerPos + Math::Vector3(0.0f, m_cameraLookHeight, 0.0f));
		}
	}
	else
	{
		// 戻っている間: 動いたプレイヤーの、通常のカメラ位置へ向かう
		CameraMovie::WorldPose _return;
		_spCamera->GetNormalPose(_return.pos, _return.lookAt);
		_return.degAng = m_cameraDegAng;
		m_cameraMovie.SetReturnPose(_return);
	}

	m_cameraMovie.UpdateWorld(Application::Instance().GetDeltaTime());

	const CameraMovie::WorldPose& _pose = m_cameraMovie.GetWorldPose();
	_spCamera->SetMovieWorld(_pose.pos, _pose.lookAt, m_cameraDegAng);

	if (m_cameraMovie.IsFinished())
	{
		_spCamera->EndMovie();
		_spCamera->SetRotateByMouse(true);
		m_isCameraOrbit = false;
		m_isCameraFix = false;
	}
}

void AttackCameraController::Release(const Math::Vector3& forwardDir)
{
	if (!m_isCameraFix) return;

	m_isCameraOrbit = false;

	// 通常カメラの向きを、プレイヤーの正面に揃える(= 背後に戻る)
	Math::Vector3 _forward = forwardDir;
	_forward.y = 0.0f;
	if (_forward.LengthSquared() > 0.0001f)
	{
		_forward.Normalize();
		m_cameraDegAng.y = DirectX::XMConvertToDegrees(atan2f(_forward.x, _forward.z));
	}

	m_cameraMovie.BeginBack();
}

void AttackCameraController::Detach()
{
	// カメラはこの後ムービーが引き継ぐため、
	// 通常カメラへの切り替え(EndMovie・マウス操作の再開)はここでは行わない
	m_isCameraFix	= false;
	m_isCameraOrbit = false;
}
