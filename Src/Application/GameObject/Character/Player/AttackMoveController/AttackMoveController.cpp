#include "AttackMoveController.h"

void AttackMoveController::Start(const std::vector<MoveSegment>& moves, const Math::Vector3& forwardDir)
{
	// 技が変わるたびに作り直す
	m_attackMoves.clear();

	// 方向は技の開始時点の向きで固定する
	Math::Vector3 _forward = forwardDir;
	_forward.y = 0.0f;
	_forward.Normalize();

	for (const MoveSegment& _seg : moves)
	{
		ActiveMove _move;
		_move.distance	 = _seg.distance;
		_move.startFrame = _seg.startFrame;
		_move.endFrame	 = _seg.endFrame;
		_move.ease		 = ToEase(_seg.ease);

		// Angle(度)だけ、正面から左右へずらす
		_move.dir = (_seg.angle == 0.0f)
			? _forward
			: Math::Vector3::TransformNormal(_forward, Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(_seg.angle)));

		m_attackMoves.push_back(_move);
	}
}

Math::Vector3 AttackMoveController::Update(float elapsedFrame)
{
	// 今フレームの移動量(区間ごとの移動をまとめる)
	Math::Vector3 _moveVec = Math::Vector3::Zero;

	for (ActiveMove& _move : m_attackMoves)
	{
		// 開始〜終了フレームの間の進行度(0〜1)
		float _progress;
		if (_move.endFrame <= _move.startFrame)
		{
			_progress = (elapsedFrame >= _move.endFrame) ? 1.0f : 0.0f;
		}
		else
		{
			_progress = (elapsedFrame - _move.startFrame) / (_move.endFrame - _move.startFrame);
		}
		_progress = std::clamp(_progress, 0.0f, 1.0f);

		const float _eased = ApplyEase(_move.ease, _progress);

		// 差分だけ動かす(壁に押し戻された位置から続きを動けるよう、絶対座標は上書きしない)
		_moveVec += _move.dir * _move.distance * (_eased - _move.prevEased);
		_move.prevEased = _eased;
	}

	return _moveVec;
}

void AttackMoveController::Clear()
{
	m_attackMoves.clear();
}

AttackMoveController::Ease AttackMoveController::ToEase(const std::string& name)
{
	if		(name == "InSine")		return Ease::InSine;
	else if (name == "OutSine")		return Ease::OutSine;
	else if (name == "InOutSine")	return Ease::InOutSine;
	else if (name == "OutBounce")	return Ease::OutBounce;
	else							return Ease::Linear;
}

float AttackMoveController::ApplyEase(Ease ease, float progress)
{
	switch (ease)
	{
	case Ease::InSine:		return KdEase::InSine(progress);
	case Ease::OutSine:		return KdEase::OutSine(progress);
	case Ease::InOutSine:	return KdEase::InOutSine(progress);
	case Ease::OutBounce:	return KdEase::OutBounce(progress);
	default:				return progress;
	}
}
