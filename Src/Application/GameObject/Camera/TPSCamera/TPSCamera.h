#pragma once
#include "../CameraBase.h"

class TPSCamera : public CameraBase
{
public:
	TPSCamera()							{}
	~TPSCamera()			override	{}

	void Init()				override;
	void Update()			override;
	void PostUpdate()		override;
	void PreDraw()			override;
	void SetScreenShake(const bool _isShake) { m_isShaking = _isShake; }
	void TriggerShake(const int durationFrames = 6, const float strength = 1.0f);

private:
	void ScreenShake();

	// カメラのローカル座標
	Math::Vector3 m_localPos = {};

	// カメラのローカル座標の初期値
	const Math::Vector3 m_LocalPos = { 0.5f, 1.25f, -2.5f };


	const Math::Vector3 m_rightUp = { 0.01f,0.01f,0.0f };
	
	bool  m_isShaking = false;
	float m_shakeStrength = 1.0f;
	float m_elapsedTime = 0.0f;

	KdEase m_ease;
};