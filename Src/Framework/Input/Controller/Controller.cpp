#include "Controller.h"
#include "../../main.h"

void Controller::Update()
{
	m_previousInput = m_currentInput;
	m_currentInput = 0;
	m_rightCursorPos = {};

	//ゲームパッドの状態を取得
	//未接続の場合、XInputGetStateはm_stateを更新しないため、
	//前フレームの入力が残ってしまう。未接続時は明示的にゼロクリアする。
	m_isPadConnected = (XInputGetState(0, &m_state) == ERROR_SUCCESS);
	if (!m_isPadConnected)
	{
		m_state = {};
	}

	KeyBoard();

	LPad();

	RPad();

	KeyPad();
}

void Controller::KeyBoard()
{
	//キーボード ◦ マウス → 対応するセマンティックビットへ直接OR
	//(ゲームパッドと同じビットに立てることで、後段のマージ処理が不要になる)
	if (GetAsyncKeyState('A') & 0x8000)        m_currentInput |= INPUT_LEFT;
	if (GetAsyncKeyState('D') & 0x8000)        m_currentInput |= INPUT_RIGHT;
	if (GetAsyncKeyState('W') & 0x8000)        m_currentInput |= INPUT_UP;
	if (GetAsyncKeyState('S') & 0x8000)        m_currentInput |= INPUT_DOWN;
	if (GetAsyncKeyState('F') & 0x8000)        m_currentInput |= INPUT_SQUARE;
	if (GetAsyncKeyState(VK_SHIFT) & 0x8000)   m_currentInput |= INPUT_CROSS;
	if (GetAsyncKeyState(VK_SPACE) & 0x8000)   m_currentInput |= INPUT_TRIANGLE;
	if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) m_currentInput |= INPUT_CIRCLE;
}

void Controller::LPad()
{
	if (!m_isPadConnected) return;

	//ゲームパッドLアナログスティックのデッドゾーン処理(軸ごとに独立して判定)
	if (m_state.Gamepad.sThumbLX < XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE &&
		m_state.Gamepad.sThumbLX > -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
	{
		m_state.Gamepad.sThumbLX = 0;
	}
	if (m_state.Gamepad.sThumbLY < XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE &&
		m_state.Gamepad.sThumbLY > -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
	{
		m_state.Gamepad.sThumbLY = 0;
	}

	//ゲームパッドLアナログスティック入力時処理
	if (m_state.Gamepad.sThumbLX != 0 || m_state.Gamepad.sThumbLY != 0)
	{
		//正規化
		float normLX = (float)m_state.Gamepad.sThumbLX / 32767.0f;
		float normLY = (float)m_state.Gamepad.sThumbLY / 32767.0f;

		if (normLX < 0) m_currentInput |= INPUT_LEFT;
		if (normLX > 0) m_currentInput |= INPUT_RIGHT;
		if (normLY < 0) m_currentInput |= INPUT_DOWN;
		if (normLY > 0) m_currentInput |= INPUT_UP;
	}
}

void Controller::RPad()
{
	if (!m_isPadConnected) return;

	//ゲームパッドRアナログスティックのデッドゾーン処理(軸ごとに独立して判定)
	if (m_state.Gamepad.sThumbRX < XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE &&
		m_state.Gamepad.sThumbRX > -XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE)
	{
		m_state.Gamepad.sThumbRX = 0;
	}
	if (m_state.Gamepad.sThumbRY < XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE &&
		m_state.Gamepad.sThumbRY > -XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE)
	{
		m_state.Gamepad.sThumbRY = 0;
	}

	//ゲームパッドRアナログスティック入力時処理
	if (m_state.Gamepad.sThumbRX != 0 || m_state.Gamepad.sThumbRY != 0)
	{
		//正規化
		float normRX = (float)m_state.Gamepad.sThumbRX / 32767.0f;
		float normRY = (float)m_state.Gamepad.sThumbRY / 32767.0f;

		if (normRX < 0) m_rightCursorPos.x -= 1;
		if (normRX > 0) m_rightCursorPos.x += 1;
		if (normRY < 0) m_rightCursorPos.y += 1;
		if (normRY > 0) m_rightCursorPos.y -= 1;
	}
}

void Controller::KeyPad()
{
	if (!m_isPadConnected) return;

	//ゲームパッド十字キー左
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT)      m_currentInput |= INPUT_LEFT;
	//ゲームパッド十字キー右
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT)     m_currentInput |= INPUT_RIGHT;
	//ゲームパッド十字キー上
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP)        m_currentInput |= INPUT_UP;
	//ゲームパッド十字キー下
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN)      m_currentInput |= INPUT_DOWN;
	//ゲームパッドL
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER)  m_currentInput |= INPUT_LEFT_SHOULDER;
	//ゲームパッドR
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) m_currentInput |= INPUT_RIGHT_SHOULDER;
	//ゲームパッドA
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_A)              m_currentInput |= INPUT_CROSS;
	//ゲームパッドB
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_B)              m_currentInput |= INPUT_CIRCLE;
	//ゲームパッドX
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_X)              m_currentInput |= INPUT_SQUARE;
	//ゲームパッドY
	if (m_state.Gamepad.wButtons & XINPUT_GAMEPAD_Y)              m_currentInput |= INPUT_TRIANGLE;
}
