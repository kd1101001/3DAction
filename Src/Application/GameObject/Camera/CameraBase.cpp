#include "CameraBase.h"

#include "../../../Framework/Input/Controller/Controller.h"

#include "../../main.h"

void CameraBase::Init()
{
	if (!m_spCamera)
	{
		m_spCamera = std::make_shared<KdCamera>();
	}
	// ↓画面中央座標
	m_FixMousePos.x = 640;
	m_FixMousePos.y = 360;
}

void CameraBase::PreDraw()
{
	//if (!m_spCamera) { return; }

	//m_spCamera->SetCameraMatrix(m_mWorld);
	//m_spCamera->SetToShader();
}

void CameraBase::SetTarget(const std::shared_ptr<KdGameObject>& target)
{
	if (!target) { return; }

	m_wpTarget = target;
}

bool CameraBase::IsGameWindowActive()
{
	const HWND _hWnd = GetForegroundWindow();
	if (!_hWnd) { return false; }

	// 一番手前のウィンドウが、このプログラムのものか
	DWORD _processId = 0;
	GetWindowThreadProcessId(_hWnd, &_processId);
	return _processId == GetCurrentProcessId();
}

void CameraBase::UpdateRotateByPad()
{
	if (!m_isRoteByMouse) return;			// カメラ操作を止めている間は、パッドも止める
	if (!IsGameWindowActive()) return;		// XInputは非アクティブ中も入力を拾うため

	const Math::Vector2& _stick = Controller::Instance().GetRightStick();
	const float _deltaFrame = Application::Instance().GetDeltaFrame();

	m_DegAng.y += _stick.x * kPadCameraSpeed * _deltaFrame;
	m_DegAng.x -= _stick.y * kPadCameraSpeed * _deltaFrame;
	m_DegAng.x = std::clamp(m_DegAng.x, -kPitchLimitDeg, kPitchLimitDeg);
}

void CameraBase::LockMouseToCenter()
{
	// デバッグ用(Shiftを押している間は固定しない)
	if (GetAsyncKeyState(VK_SHIFT) & 0x8000) { return; }

	// 別のウィンドウを触っているときは固定しない
	if (!IsGameWindowActive()) { return; }

	SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);
}

void CameraBase::UpdateRotateByMouse()
{
	// ===================================
	// 
	// デバッグ用
	// 
	// ===================================
	if (GetAsyncKeyState(VK_SHIFT) & 0x8000)return;
	if (!m_isRoteByMouse) return;

	// 別のウィンドウを触っているときは、回転もマウス固定もしない
	if (!IsGameWindowActive()) return;

	// マウスでカメラを回転させる処理
	POINT _nowPos;
	GetCursorPos(&_nowPos);

	POINT _mouseMove{};
	_mouseMove.x = _nowPos.x - m_FixMousePos.x;
	_mouseMove.y = _nowPos.y - m_FixMousePos.y;

	LONG moveMin = -35;
	LONG moveMax = 35;
	_mouseMove.x = std::clamp(_mouseMove.x, moveMin, moveMax);
	_mouseMove.y = std::clamp(_mouseMove.y, moveMin, moveMax);

	SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);

	// カメラ回転の補正値
	float value = 0.15f;

	// 実際にカメラを回転させる処理(0.15はただの補正値)
	m_DegAng.x += _mouseMove.y * value;
	m_DegAng.y += _mouseMove.x * value;

	// 回転制御
	m_DegAng.x = std::clamp(m_DegAng.x, -45.f, 45.f);
}