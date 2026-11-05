#include "FormationGenerator.h"

std::vector<Math::Vector3> FormationGenerator::CreateCircleFormation(int spawnNum, float space)
{
	if (spawnNum <= 0) return {};

	const float _spacing	= std::max(1.0f, space);	// 敵同士の間隔、および段と段の間隔（間隔の最低値 = 1.0f）
	int			_remaining	= spawnNum;
	int			_ring = 0;

	// 座標をベクター配列で返す
	std::vector<Math::Vector3> _formationPos;
	_formationPos.reserve(spawnNum);

	while (_remaining > 0)
	{
		float _radius = _spacing * (_ring + 1);

		// この段(リング)に入る体数を、円周÷間隔で求める
		int _countInRing = (int)(2.0f * DirectX::XM_PI * _radius / _spacing);
		if (_countInRing < 1) _countInRing = 1;

		// 残り体数がそれより少なければ、残りの数だけで打ち切る
		_countInRing = std::min(_countInRing, _remaining);

		for (int n = 0; n < _countInRing; ++n)
		{
			float _angle = (360.0f / _countInRing) * n;

			Math::Vector3 _pos = {};
			_pos.x += cosf(DirectX::XMConvertToRadians(_angle)) * _radius;
			_pos.z += sinf(DirectX::XMConvertToRadians(_angle)) * _radius;

			_formationPos.push_back(_pos);
		}

		_remaining -= _countInRing;
		++_ring;
	}

	return _formationPos;
}

std::vector<Math::Vector3> FormationGenerator::CreateLineFormation(int spawnNum, float space)
{
	if (spawnNum <= 0) return {};

	const float _spacing = std::max(1.0f, space);	// 敵同士の間隔、および段と段の間隔（間隔の最低値 = 1.0f）

	// 座標をベクター配列で返す
	std::vector<Math::Vector3> _formationPos;
	_formationPos.reserve(spawnNum);

	for (int i = 0; i < spawnNum; ++i)
	{
		const float _x = (i - (spawnNum - 1) * 0.5f) * _spacing;
		_formationPos.push_back(Math::Vector3(_x, 0.0f, 0.0f));
	}

	return _formationPos;
}

std::vector<Math::Vector3> FormationGenerator::CreatePositions(const FormationPlacement& placement)
{
	std::vector<Math::Vector3> _offsets{};

	switch (placement.type)
	{
	// 線形
	case FormationType::Line:
		_offsets = CreateLineFormation(placement.spawnNum, 2.0f);
		break;

	// 円形
	case FormationType::Circle:
		_offsets = CreateCircleFormation(placement.spawnNum, 2.0f);
		break;

	// 通常は円形
	default:
		_offsets = CreateCircleFormation(placement.spawnNum, 2.0f);
		break;
	}

	// 全種別共通：Y軸回転と平行移動を反映
	const Math::Matrix _rot = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(placement.angY));
	for (auto& offset : _offsets)
	{
		offset = Math::Vector3::Transform(offset, _rot) + placement.pos;
	}
	return _offsets;
}
