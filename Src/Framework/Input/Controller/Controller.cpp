#include "Controller.h"
#include "../../main.h"

void Controller::Update(bool isDetectMouseMove)
{
	m_previousInput = m_currentInput;
	m_prevPadButtons = m_state.Gamepad.wButtons;	// UpdatePadState で消える前に、前のフレームの値を取っておく
	m_currentInput = 0;
	m_leftStick = {};
	m_rightStick = {};
	m_padLeftStick = {};

	UpdatePadState();

	KeyBoard();
	LPad();
	RPad();
	KeyPad();

	// キーボードとパッドを足した結果が1を超えないようにする(斜めで速くならない)
	if (m_leftStick.LengthSquared() > kStickLimit * kStickLimit)
	{
		m_leftStick.Normalize();
	}

	UpdateActiveDevice(isDetectMouseMove);
}

void Controller::SyncCursorPos()
{
	GetCursorPos(&m_prevCursorPos);
}

void Controller::UpdatePadState()
{
	// 未接続だとXInputGetStateは値を更新しないので、前フレームの入力が残らないよう毎回ゼロから始める
	m_state = {};

	// 未接続のまま毎フレーム問い合わせると重くなるため、一定間隔でしか調べない
	if (m_reconnectWait > 0)
	{
		--m_reconnectWait;
		m_isPadConnected = false;
		return;
	}

	m_isPadConnected = (XInputGetState(kPadIndex, &m_state) == ERROR_SUCCESS);
	if (!m_isPadConnected)
	{
		m_state = {};
		m_reconnectWait = kReconnectIntervalFrames;
	}
}

Math::Vector2 Controller::NormalizeStick(SHORT x, SHORT y, SHORT deadZone) const
{
	Math::Vector2 _v(x / kStickMax, y / kStickMax);
	const float _dead = deadZone / kStickMax;
	const float _len = _v.Length();
	if (_len <= _dead) return Math::Vector2::Zero;

	// デッドゾーンの外側を、0〜1に引き伸ばす
	const float _rate = std::min((_len - _dead) / (kStickLimit - _dead), kStickLimit);
	_v.Normalize();
	return _v * _rate;
}

void Controller::KeyBoard()
{
	// 移動キーは、デジタルのビットと軸の両方へ反映する
	if (GetAsyncKeyState('A') & 0x8000) { m_currentInput |= INPUT_LEFT;  m_leftStick.x -= kKeyAxisValue; }
	if (GetAsyncKeyState('D') & 0x8000) { m_currentInput |= INPUT_RIGHT; m_leftStick.x += kKeyAxisValue; }
	if (GetAsyncKeyState('W') & 0x8000) { m_currentInput |= INPUT_UP;    m_leftStick.y += kKeyAxisValue; }
	if (GetAsyncKeyState('S') & 0x8000) { m_currentInput |= INPUT_DOWN;  m_leftStick.y -= kKeyAxisValue; }

	if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) m_currentInput |= INPUT_WEAK;
	if (GetAsyncKeyState(VK_RBUTTON) & 0x8000) m_currentInput |= INPUT_STRONG;
	if (GetAsyncKeyState('F') & 0x8000) m_currentInput |= INPUT_SPECIAL;

	if (GetAsyncKeyState(VK_SHIFT) & 0x8000)   m_currentInput |= INPUT_CROSS;
	if (GetAsyncKeyState(VK_SPACE) & 0x8000)   m_currentInput |= INPUT_TRIANGLE;
}

void Controller::LPad()
{
	if (!m_isPadConnected) return;

	const Math::Vector2 _stick = NormalizeStick(m_state.Gamepad.sThumbLX, m_state.Gamepad.sThumbLY,
		XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);

	if (_stick.x < 0.0f) m_currentInput |= INPUT_LEFT;
	if (_stick.x > 0.0f) m_currentInput |= INPUT_RIGHT;
	if (_stick.y < 0.0f) m_currentInput |= INPUT_DOWN;
	if (_stick.y > 0.0f) m_currentInput |= INPUT_UP;

	m_padLeftStick = _stick;
	m_leftStick += _stick;
}

void Controller::RPad()
{
	if (!m_isPadConnected) return;

	m_rightStick = NormalizeStick(m_state.Gamepad.sThumbRX, m_state.Gamepad.sThumbRY,
		XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
}

void Controller::KeyPad()
{
	if (!m_isPadConnected) return;

	const WORD _buttons = m_state.Gamepad.wButtons;

	if (_buttons & XINPUT_GAMEPAD_DPAD_LEFT)      m_currentInput |= INPUT_LEFT;
	if (_buttons & XINPUT_GAMEPAD_DPAD_RIGHT)     m_currentInput |= INPUT_RIGHT;
	if (_buttons & XINPUT_GAMEPAD_DPAD_UP)        m_currentInput |= INPUT_UP;
	if (_buttons & XINPUT_GAMEPAD_DPAD_DOWN)      m_currentInput |= INPUT_DOWN;
	if (_buttons & XINPUT_GAMEPAD_LEFT_SHOULDER)  m_currentInput |= INPUT_LEFT_SHOULDER;
	if (_buttons & XINPUT_GAMEPAD_RIGHT_SHOULDER) m_currentInput |= INPUT_RIGHT_SHOULDER;
	if (_buttons & XINPUT_GAMEPAD_A)              m_currentInput |= INPUT_CROSS;
	if (_buttons & XINPUT_GAMEPAD_B) { m_currentInput |= INPUT_CIRCLE;   m_currentInput |= INPUT_SPECIAL; }
	if (_buttons & XINPUT_GAMEPAD_X) { m_currentInput |= INPUT_SQUARE;   m_currentInput |= INPUT_WEAK; }
	if (_buttons & XINPUT_GAMEPAD_Y) { m_currentInput |= INPUT_TRIANGLE; m_currentInput |= INPUT_STRONG; }
}

void Controller::UpdateActiveDevice(bool isDetectMouseMove)
{
	// ---- キーボード・マウスを触ったか ----
	bool _isKeyMouse = false;
	for (const int key : kKeyboardKeys)
	{
		if (GetAsyncKeyState(key) & 0x8000)
		{
			_isKeyMouse = true;
			break;
		}
	}

	// パッドのAボタンで送ったクリックは、マウスの操作に数えない(離した次のフレームまで)
	const bool _isPadClick = ((m_state.Gamepad.wButtons | m_prevPadButtons) & XINPUT_GAMEPAD_A) != 0;
	if (!_isPadClick && (GetAsyncKeyState(VK_LBUTTON) & 0x8000))
	{
		_isKeyMouse = true;
	}

	// マウスの移動(ウィンドウが前面のときだけ)
	POINT _cursorPos = {};
	GetCursorPos(&_cursorPos);
	if (isDetectMouseMove && GetActiveWindow() &&
		(_cursorPos.x != m_prevCursorPos.x || _cursorPos.y != m_prevCursorPos.y))
	{
		_isKeyMouse = true;
	}
	m_prevCursorPos = _cursorPos;

	// ---- パッドを触ったか ----
	const XINPUT_GAMEPAD& _pad = m_state.Gamepad;
	const bool _isPad = m_isPadConnected &&
		(_pad.wButtons != 0 ||
			m_padLeftStick.LengthSquared() > 0.0f ||
			m_rightStick.LengthSquared() > 0.0f ||
			_pad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD ||
			_pad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD);

	// 同じフレームに両方を触ったときは、キーボード・マウスを優先する
	if (_isKeyMouse)
	{
		m_isPadActive = false;
	}
	else if (_isPad)
	{
		m_isPadActive = true;
	}
}
