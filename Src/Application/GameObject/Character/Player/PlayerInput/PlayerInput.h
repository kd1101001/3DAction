#pragma once

class PlayerInput
{
public:
	PlayerInput() = default;
	~PlayerInput() = default;

	// プレイヤーの操作(ボタン)の種類
	enum class Action
	{
		Weak,		// 弱攻撃
		Strong,		// 強攻撃
		Special,	// 必殺技
		Count
	};

	// 1フレームに1回、入力を読み込む
	void Update();

	// 移動入力(x=左右、z=前後。長さは0〜1)
	const Math::Vector3& GetMoveDir() const { return m_moveDir; }

	// 押した瞬間か(離すまで無視している操作はfalse)
	bool IsPressed(Action action) const;
	// 押している間か
	bool IsHeld(Action action) const;

	// 今押している操作を、一度離すまで「押した瞬間」として扱わない
	void IgnoreUntilRelease();

private:

	static constexpr int kActionCount = static_cast<int>(Action::Count);

	Math::Vector3 m_moveDir = Math::Vector3::Zero;

	bool m_isHeld[kActionCount]		= {};	// 今フレーム押しているか
	bool m_isPrevHeld[kActionCount] = {};	// 前フレーム押していたか
	bool m_isIgnore[kActionCount]	= {};	// 離すまで無視するか
};