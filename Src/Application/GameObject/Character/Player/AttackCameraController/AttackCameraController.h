#pragma once

#include "../../../Camera/CameraMovie/CameraMovie.h"
#include "../../../../Action/Combo/ComboController.h"

class TPSCamera;

class AttackCameraController
{
public:

	struct PlayerPose
	{
		Math::Vector3 pos		 = Math::Vector3::Zero;
		Math::Vector3 forwardDir = Math::Vector3::Zero;
		Math::Vector3 rightDir	 = Math::Vector3::Zero;
	};

	AttackCameraController() = default;
	~AttackCameraController() = default;

	// 技のカメラ固定を始める
	void Start(const CameraFixData& data, const PlayerPose& pose);

	// elapsedFrame … 技が始まってからの経過フレーム（周回の進み具合に使う）
	void Update(const Math::Vector3& playerPos, float elapsedFrame);

	// 技が終わったとき、通常のカメラ位置へ戻し始める
	void Release(const Math::Vector3& forwardDir);

	// 戻さずに手放す(この後、ムービーなどがカメラを引き継ぐとき)
	void Detach();

	void SetCamera(const std::shared_ptr<TPSCamera>& spCamera)
	{
		m_wpCamera = spCamera;
	}

	// 技でカメラが固定されている間(必殺技の演出中。戻っている間も含む)
	bool IsCameraFixed() const { return m_isCameraFix; }

	bool IsEnemyFade() const { return m_isCameraFix && m_isEnemyFade; }

private:

	std::weak_ptr<TPSCamera> m_wpCamera;

	CameraMovie		m_cameraMovie		= {};
	bool			m_isCameraFix		= false;	// カメラを固定している(戻っている間も含む)
	bool			m_isCameraLookFixed	= false;	// 注視点がワールド座標で指定されているか
	float			m_cameraLookHeight	= 1.0f;
	Math::Vector3	m_cameraDegAng		= {};		// 開始時のカメラ角度(ムービー中は変えない)

	CameraFixData	m_orbitData			= {};
	bool			m_isCameraOrbit		= false;
	float			m_orbitStartAngle	= 0.0f;
	float			m_orbitStartRadius	= 0.0f;
	float			m_orbitStartHeight	= 0.0f;

	bool			m_isEnemyFade		= true;	// 固定中、カメラ前の敵を透けさせるか

	// 周回を始める(startPos の位置から、centerPos を中心に回る)
	void StartOrbit(const CameraFixData& data, const Math::Vector3& startPos, const Math::Vector3& centerPos);
};