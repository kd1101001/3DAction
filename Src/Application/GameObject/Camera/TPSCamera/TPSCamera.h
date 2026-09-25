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
	void TriggerShake(const float strength = 1.0f);

	// カメラの回転処理をするか
	void SetRotateFlg(const bool isRotate, const float angle)
	{
		m_isRotate = isRotate;
		m_isRotateStop = false;
		m_movieDeg =
		{
			0,
			45 - angle,
			0
		};
		m_localPos = m_LocalPos;
	}
	void SetRoteStop(const bool isRotateStop)
	{
		m_isRotateStop = isRotateStop;
	}

	// マウスでカメラ回転
	// マウスを中央で固定
	// true : 処理中
	void SetRotateByMouse(bool isFlg)
	{
		m_isRoteByMouse = isFlg;
	}

private:
	void ScreenShake();

	// カメラのローカル座標
	Math::Vector3 m_localPos = {};

	// カメラのローカル座標の初期値
	const Math::Vector3 m_LocalPos = { 0.5f, 1.5f, -3.75f };

	// ヒットストップの調整用
	Math::Vector3 m_localOffset = {};

	const Math::Vector3 m_rightUp = { 0.015f,0.015f,0.0f };
	
	bool  m_isShaking = false;
	float m_shakeStrength = 1.0f;
	float m_elapsedTime = 0.0f;

	// 演出中のカメラの回転処理
	Math::Vector3 m_movieDeg = {};

	// 回転するかフラグで管理する
	bool m_isRotate = true;

	// 演出中の回転を止める
	bool m_isRotateStop = false;
};