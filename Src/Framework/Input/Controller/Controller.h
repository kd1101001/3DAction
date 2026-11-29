#pragma once
#pragma comment(lib, "Xinput.lib")
#include <xinput.h>

enum InputBit : uint32_t
{
	INPUT_LEFT           = 1 << 0,
	INPUT_RIGHT          = 1 << 1,
	INPUT_UP             = 1 << 2,
	INPUT_DOWN           = 1 << 3,
	INPUT_CROSS          = 1 << 4,
	INPUT_CIRCLE         = 1 << 5,
	INPUT_SQUARE         = 1 << 6,
	INPUT_TRIANGLE       = 1 << 7,
	INPUT_LEFT_SHOULDER  = 1 << 8,
	INPUT_RIGHT_SHOULDER = 1 << 9,
};

class Controller
{
public:

	Controller() {}
	~Controller(){}

	void Init(){}
	void Update();

	void KeyBoard();
	void LPad();
	void RPad();
	void KeyPad();

	// 押されている間ずっとtrue
	bool IsPress(uint32_t _bit)   const { return (m_currentInput & _bit) != 0; }
	// 押した瞬間のフレームだけtrue
	bool IsTrigger(uint32_t _bit) const { return (m_currentInput & _bit) != 0 && (m_previousInput & _bit) == 0; }
	// 離した瞬間のフレームだけtrue
	bool IsRelease(uint32_t _bit) const { return (m_currentInput & _bit) == 0 && (m_previousInput & _bit) != 0; }

	// 既存呼び出し元との互換用(中身はIsPress呼び出しのみ)
	bool GetLeft()		const	{ return IsPress(INPUT_LEFT); }
	bool GetRight()		const	{ return IsPress(INPUT_RIGHT); }
	bool GetUp()		const	{ return IsPress(INPUT_UP); }
	bool GetDown()		const	{ return IsPress(INPUT_DOWN); }
	bool GetCross()		const	{ return IsPress(INPUT_CROSS); }
	bool GetCircle()	const	{ return IsPress(INPUT_CIRCLE); }
	bool GetSquare()	const	{ return IsPress(INPUT_SQUARE); }
	bool GetTriangle()	const	{ return IsPress(INPUT_TRIANGLE); }
	Math::Vector2 GetRightCursor()const { return m_rightCursorPos; }

private:

	XINPUT_STATE m_state = {};

	// XInputGetState() が失敗した(コントローラー未接続)フレームかどうか
	bool m_isPadConnected = false;

	uint32_t m_currentInput = 0;
	uint32_t m_previousInput = 0;

	Math::Vector2 m_rightCursorPos = {};

public:

	static Controller& Instance()
	{
		static Controller instance;
		return instance;
	}
};
