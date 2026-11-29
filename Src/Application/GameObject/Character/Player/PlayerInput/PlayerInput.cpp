#include "PlayerInput.h"

#include "../../../../../Framework/Input/Controller/Controller.h"

void PlayerInput::Update()
{
	const Controller& _pad = Controller::Instance();

	// 移動(キーボードWASD + 左スティック。長さは0〜1)
	const Math::Vector2& _move = _pad.GetLeftStick();
	m_moveDir = { _move.x, 0.0f, _move.y };

	for (int i = 0; i < kActionCount; ++i)
	{
		m_isPrevHeld[i] = m_isHeld[i];
	}

	// 論理入力へ変換する(キーボード・コントローラー共通)
	m_isHeld[static_cast<int>(Action::Weak)] = _pad.IsPress(INPUT_WEAK);
	m_isHeld[static_cast<int>(Action::Strong)] = _pad.IsPress(INPUT_STRONG);
	m_isHeld[static_cast<int>(Action::Special)] = _pad.IsPress(INPUT_SPECIAL);

	//m_moveDir = Math::Vector3::Zero;
	//if (GetAsyncKeyState('W') & 0x8000)
	//{
	//	// 前
	//	m_moveDir += { 0, 0, 1 };
	//}
	//if (GetAsyncKeyState('S') & 0x8000)
	//{
	//	// 後ろ
	//	m_moveDir += { 0, 0, -1 };
	//}
	//if (GetAsyncKeyState('D') & 0x8000)
	//{
	//	// 右
	//	m_moveDir += { 1, 0, 0 };
	//}
	//if (GetAsyncKeyState('A') & 0x8000)
	//{
	//	// 左
	//	m_moveDir += { -1, 0, 0 };
	//}

	//m_moveDir.Normalize();

	//for (int i = 0; i < kActionCount; ++i)
	//{
	//	m_isPrevHeld[i] = m_isHeld[i];
	//}

	//// 論理入力へ変換する(キーボード。コントローラーは後で追加する)
	//// TODO: コントローラー X=弱 / Y=強 / 必殺ボタンは未定
	//m_isHeld[static_cast<int>(Action::Weak)]	= (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	//m_isHeld[static_cast<int>(Action::Strong)]	= (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
	//m_isHeld[static_cast<int>(Action::Special)]	= (GetAsyncKeyState('F') & 0x8000) != 0;

	for (int i = 0; i < kActionCount; ++i)
	{
		if (!m_isHeld[i])
		{
			m_isIgnore[i] = false;
		}
	}
}

bool PlayerInput::IsPressed(Action action) const
{
	const int _index = static_cast<int>(action);
	return m_isHeld[_index] && !m_isPrevHeld[_index] && !m_isIgnore[_index];
}

bool PlayerInput::IsHeld(Action action) const
{
	const int _index = static_cast<int>(action);
	return m_isHeld[_index];
}

void PlayerInput::IgnoreUntilRelease()
{
	for (int i = 0; i < kActionCount; ++i)
	{
		m_isIgnore[i] = IsHeld(static_cast<Action>(i));
	}
}
