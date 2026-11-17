#include "FormationGenerator.h"

std::vector<Math::Vector3> FormationGenerator::CreateCircleFormation(int spawnNum, float space)
{
	if (spawnNum <= 0) return {};

	const float _spacing = std::max(kMinFormationSpacing, space);	// 敵同士の間隔、および段と段の間隔（間隔の最低値 = kMinFormationSpacing）
	int			_remaining = spawnNum;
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

	const float _spacing = std::max(kMinFormationSpacing, space);	// 敵同士の間隔、および段と段の間隔（間隔の最低値 = kMinFormationSpacing）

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

std::vector<Math::Vector3> FormationGenerator::CreateRectFormation(int spawnNum, int columns, float space)
{
	if (spawnNum <= 0) return {};

	const float _spacing = std::max(kMinFormationSpacing, space);
	const int   _cols = std::clamp(columns, 1, spawnNum);
	const int   _rows = (spawnNum + _cols - 1) / _cols;

	std::vector<Math::Vector3> _formationPos;
	_formationPos.reserve(spawnNum);

	for (int i = 0; i < spawnNum; ++i)
	{
		const int _r = i / _cols;
		const int _c = i % _cols;

		// 最後の列だけ体数が少ないので、その列の中で中央に寄せる
		const int _inRow = (_r == _rows - 1) ? (spawnNum - _r * _cols) : _cols;

		const float _x = (_c - (_inRow - 1) * 0.5f) * _spacing;
		const float _z = (_r - (_rows - 1) * 0.5f) * _spacing;	// 中心が原点になる
		_formationPos.push_back(Math::Vector3(_x, 0.0f, _z));
	}
	return _formationPos;
}

std::vector<Math::Vector3> FormationGenerator::CreateSparseFormation(int spawnNum, float space, int seed, float radius)
{
	if (spawnNum <= 0) return {};

	// 敵同士が最低でもこの距離は離れる
	const float _minDist = std::max(kMinFormationSpacing, space) * 1.5f;

	// 散らばる範囲の半径(狭すぎて置けない場合は、下で自動的に広げる)
	float _radius = std::max(radius, _minDist);

	// 同じSeedなら、いつ呼んでも同じ結果になる(エディタの表示とゲームの出現位置を一致させるため)
	std::mt19937 _rng(static_cast<unsigned int>(seed));
	std::uniform_real_distribution<float> _dist01(0.0f, 1.0f);

	std::vector<Math::Vector3> _formationPos;
	_formationPos.reserve(spawnNum);

	constexpr int kMaxTry = 30;	// 1体を置く試行回数

	while ((int)_formationPos.size() < spawnNum)
	{
		bool _isPlaced = false;

		for (int n = 0; n < kMaxTry && !_isPlaced; ++n)
		{
			// 円の中で偏りなく選ぶ(半径は平方根をとる)
			const float _r = _radius * std::sqrt(_dist01(_rng));
			const float _a = _dist01(_rng) * DirectX::XM_2PI;
			const Math::Vector3 _pos(cosf(_a) * _r, 0.0f, sinf(_a) * _r);

			// 既に置いた敵に近すぎるなら、やり直し
			bool _isTooClose = false;
			for (const auto& placed : _formationPos)
			{
				if (Math::Vector3::DistanceSquared(placed, _pos) < _minDist * _minDist)
				{
					_isTooClose = true;
					break;
				}
			}

			if (!_isTooClose)
			{
				_formationPos.push_back(_pos);
				_isPlaced = true;
			}
		}

		// 置けなかったら範囲を少し広げる(必ず終わらせるため)
		if (!_isPlaced) { _radius *= 1.05f; }
	}

	return _formationPos;
}

std::vector<Math::Vector3> FormationGenerator::CreatePositions(const FormationPlacement& placement)
{
	std::vector<Math::Vector3> _offsets{};

	// 敵同士の間隔は、配置ごとの設定(足軽基準)を、体の大きさに合わせて広げる
	const float _space = placement.spacing * GetEnemyBodyScale(placement.enemyType);

	if (placement.enemyType != EnemyType::Ashigaru && placement.spawnNum == 1)
	{
		// 門番・将軍が1体だけのときは、隊形に関係なく配置の座標に置く
		_offsets.push_back(Math::Vector3::Zero);
	}
	else
	{
		switch (placement.type)
		{
			// 線形
		case FormationType::Line:
			_offsets = CreateLineFormation(placement.spawnNum, _space);
			break;

			// 円形
		case FormationType::Circle:
			_offsets = CreateCircleFormation(placement.spawnNum, _space);
			break;

			// まばら(Seed で配置が決まる)
		case FormationType::Sparse:
			_offsets = CreateSparseFormation(placement.spawnNum, _space, placement.seed, placement.sparseRadius);
			break;

			// 四角形
		case FormationType::Rect:
			_offsets = CreateRectFormation(placement.spawnNum, placement.columns, _space);
			break;

			// 通常は円形
		default:
			_offsets = CreateCircleFormation(placement.spawnNum, _space);
			break;
		}
	}

	// 全種別共通：Y軸回転と平行移動を反映
	const Math::Matrix _rot = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(placement.angY));
	for (auto& offset : _offsets)
	{
		offset = Math::Vector3::Transform(offset, _rot) + placement.pos;
	}
	return _offsets;
}

float FormationGenerator::GetEnemyAngY(const FormationPlacement& p)
{
	return (p.facingMode == FacingMode::Fixed) ? p.enemyAngY : p.angY;
}
