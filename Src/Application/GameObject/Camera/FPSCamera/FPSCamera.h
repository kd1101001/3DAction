#pragma once
#include "../CameraBase.h"

class FPSCamera : public CameraBase
{
public:
	FPSCamera()							{}
	~FPSCamera()			override	{}

	void Init()				override;
	void PostUpdate()		override;
	void PreDraw()			override;

	void SetPos(const Math::Vector3& _pos) override
	{
		m_mLocalPos.Translation(_pos);
	}

	void SetAngle(const Math::Vector3& _ang)
	{
		m_DegAng = _ang;
	}

	void CreateMatrix();

private:

	void UpdatePanByMouse();		// 右クリックドラッグでの平行移動
	void UpdateDollyByWheel();		// ホイールでの前後移動

	// マウスの○○が押された時、一度だけ処理するフラグ
	bool	m_isMButtonOnce = false;	// 真ん中
	bool	m_isRButtonOnce = false;	// 右クリック
};