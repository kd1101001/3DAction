#pragma once

// カメラ演出用: 開始姿勢から終了姿勢まで滑らかに補間する
class CameraMovie
{
public:

	// カメラの姿勢(TPSCameraのローカル座標と角度)
	struct Pose
	{
		Math::Vector3 localPos = Math::Vector3::Zero;
		Math::Vector3 degAng = Math::Vector3::Zero;
	};

	// duration: 秒
	void Start(const Pose& from, const Pose& to, float duration);

	// deltaTime: 秒
	void Update(float deltaTime);

	const Pose& GetPose() const { return m_nowPose; }

	bool IsPlaying()  const { return m_isPlaying; }
	bool IsFinished() const { return m_isFinished; }

private:

	Pose m_fromPose = {};
	Pose m_toPose = {};
	Pose m_nowPose = {};

	float m_duration = 1.0f;
	float m_elapsed = 0.0f;

	bool m_isPlaying = false;
	bool m_isFinished = false;
};