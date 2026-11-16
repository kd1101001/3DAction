#pragma once

#include "../../../../Action/Combo/ComboData.h"

class AttackMoveController
{
public:
	AttackMoveController() = default;
	~AttackMoveController() = default;

	// 技の開始時に呼ぶ。移動区間を作り直す
	void Start(const std::vector<MoveSegment>& moves, const Math::Vector3& forwardDir);

	// このフレームの移動量を返す（壁判定は呼び出し側で行う）
	[[nodiscard]] Math::Vector3 Update(float elapsedFrame);

	// 移動を打ち切る
	void Clear();

private:

	// 攻撃ごとの移動(JSONで設定)
	enum class Ease { Linear, InSine, OutSine, InOutSine, OutBounce };

	// 今の技の移動(区間ごと)。技が始まるたびに作り直す
	struct ActiveMove
	{
		Ease			ease		= Ease::Linear;
		float			distance	= 0.0f;
		float			startFrame	= 0.0f;
		float			endFrame	= 0.0f;
		float			prevEased	= 0.0f;		// 前フレームまでのイージング値(差分移動用)
		Math::Vector3	dir			= {};		// 移動方向(技の開始時に固定)
	};
	std::vector<ActiveMove> m_attackMoves;

	// JSON の文字列からイージングの種類へ変換する(知らない名前は Linear)
	static Ease ToEase(const std::string& name);

	// 進行度(0〜1)にイージングをかけた値を返す
	static float ApplyEase(Ease ease, float progress);

};