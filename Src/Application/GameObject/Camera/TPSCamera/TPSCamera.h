#pragma once
#include "../CameraBase.h"

class TPSCamera : public CameraBase
{
public:
	TPSCamera()							{}
	~TPSCamera()			override	{}

	void Init()				override;
	void PostUpdate()		override;
	void PreDraw()			override;

private:
	// カメラのローカル座標
	const Math::Vector3 m_LocalPos = { 0.5f, 1.25f, -2.5f };
};