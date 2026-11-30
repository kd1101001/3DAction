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
	INPUT_WEAK           = 1 << 10,	// 弱攻撃(マウス左 / X)
	INPUT_STRONG         = 1 << 11,	// 強攻撃(マウス右 / Y)
	INPUT_SPECIAL        = 1 << 12,	// 必殺技(F / B)
};

class Controller
{
public:

	static Controller& Instance()
	{
		static Controller instance;
		return instance;
	}

	// 1フレームに1回、メインループから呼ぶ
	//   isDetectMouseMove : マウスの移動も「マウスを触った」とみなすか(カーソルを出している画面だけtrue)
	void Update(bool isDetectMouseMove = false);

	// 押されている間ずっとtrue
	bool IsPress(uint32_t bit)   const { return (m_currentInput & bit) != 0; }
	// 押した瞬間のフレームだけtrue
	bool IsTrigger(uint32_t bit) const { return (m_currentInput & bit) != 0 && (m_previousInput & bit) == 0; }
	// 離した瞬間のフレームだけtrue
	bool IsRelease(uint32_t bit) const { return (m_currentInput & bit) == 0 && (m_previousInput & bit) != 0; }

	// 移動入力(キーボードWASD + 左スティック。長さは0〜1。x=右、y=前)
	const Math::Vector2& GetLeftStick()  const { return m_leftStick; }
	// カメラ入力(右スティック。長さは0〜1。x=右、y=上)
	const Math::Vector2& GetRightStick() const { return m_rightStick; }

	// パッドの左スティックだけ(キーボードを含まない)
	const Math::Vector2& GetPadLeftStick() const { return m_padLeftStick; }
	// パッドのボタン(XINPUT_GAMEPAD_～ のビット)
	WORD GetPadButtons() const { return m_state.Gamepad.wButtons; }

	bool IsPadConnected() const { return m_isPadConnected; }

	// 最後に触ったのがパッドか(false ならキーボード・マウス)
	bool IsPadActive() const { return m_isPadActive; }

	// パッドでカーソルを動かしたあとに呼ぶ。今のカーソル位置を「前のフレームの位置」にして、マウスの移動に数えない
	void SyncCursorPos();

private:

	Controller() {}

	static constexpr float kStickMax = 32767.0f;
	static constexpr float kStickLimit = 1.0f;			// 移動入力の長さの上限
	static constexpr float kKeyAxisValue = 1.0f;		// キー1つ分の軸入力
	static constexpr int   kPadIndex = 0;
	static constexpr int   kReconnectIntervalFrames = 120;	// 未接続のとき、接続を調べ直す間隔

	// 「キーボード・マウスを触った」とみなすキー(LBUTTONは別に調べる)
	static constexpr int kKeyboardKeys[] = { 'W', 'A', 'S', 'D', 'F', VK_SHIFT, VK_SPACE, VK_RBUTTON };

	void UpdatePadState();
	void KeyBoard();
	void LPad();
	void RPad();
	void KeyPad();

	// 最後に触った入力機器を更新する
	void UpdateActiveDevice(bool isDetectMouseMove);

	// スティックの値を、円形のデッドゾーンを引いて0〜1にそろえる
	Math::Vector2 NormalizeStick(SHORT x, SHORT y, SHORT deadZone) const;

	XINPUT_STATE m_state = {};
	bool m_isPadConnected = false;
	int  m_reconnectWait = 0;

	uint32_t m_currentInput = 0;
	uint32_t m_previousInput = 0;
	WORD m_prevPadButtons = 0;

	Math::Vector2 m_leftStick = {};
	Math::Vector2 m_rightStick = {};
	Math::Vector2 m_padLeftStick = {};

	POINT m_prevCursorPos = {};
	bool m_isPadActive = false;
};