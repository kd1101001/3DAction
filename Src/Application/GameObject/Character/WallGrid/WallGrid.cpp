#include "WallGrid.h"

#include "../../../Editor/MapObject/MapObject.h"

#include "../../../GameSystem/FrustumCuller/FrustumCuller.h"

void WallGrid::Build(const std::vector<std::shared_ptr<MapObject>>& wallList)
{
	m_cells.clear();
	m_largeObjects.clear();
	m_objectNum = static_cast<int>(wallList.size());

	for (const auto& spWall : wallList)
	{
		if (!spWall) continue;

		// 大きさが分からない壁は、安全のため、いつも判定する
		DirectX::BoundingBox _box;
		if (!FrustumCuller::CalcModelBoundingBox(spWall->GetModel(), _box))
		{
			m_largeObjects.push_back(spWall);
			continue;
		}

		// モデルの原点から、箱の一番遠い角までの距離(拡大率を掛ける)
		const Math::Matrix& _mWorld = spWall->GetMatrix();
		const float _maxScale = std::max({ _mWorld.Right().Length(), _mWorld.Up().Length(), _mWorld.Forward().Length() });
		const float _modelRadius = Math::Vector3(_box.Center).Length() + Math::Vector3(_box.Extents).Length();
		const float _radius = _modelRadius * _maxScale + kQueryMargin;

		const Math::Vector3 _center = _mWorld.Translation();
		const int32_t _minX = ToCellIndex(_center.x - _radius);
		const int32_t _maxX = ToCellIndex(_center.x + _radius);
		const int32_t _minZ = ToCellIndex(_center.z - _radius);
		const int32_t _maxZ = ToCellIndex(_center.z + _radius);

		const int64_t _cellNum = static_cast<int64_t>(_maxX - _minX + 1) * (_maxZ - _minZ + 1);
		if (_cellNum > kMaxCellsPerObject)
		{
			m_largeObjects.push_back(spWall);
			continue;
		}

		for (int32_t cx = _minX; cx <= _maxX; ++cx)
		{
			for (int32_t cz = _minZ; cz <= _maxZ; ++cz)
			{
				m_cells[MakeCellKey(cx, cz)].push_back(spWall);
			}
		}
	}
}

void WallGrid::Resolve(Math::Vector3& pos, float radius, float resolveRatio) const
{
	// 球の中心は、足元から半径ぶん上
	KdCollider::SphereInfo _sphere;
	_sphere.m_sphere.Center = pos;
	_sphere.m_sphere.Center.y += radius;
	_sphere.m_sphere.Radius = radius;
	_sphere.m_type = KdCollider::TypeBumpObject;

	Query(pos, m_queryScratch);

	m_resultScratch.clear();
	for (MapObject* pWall : m_queryScratch)
	{
		pWall->Intersects(_sphere, &m_resultScratch);
	}

	for (const auto& ret : m_resultScratch)
	{
		// 少しのめり込みは処理しない
		if (ret.m_overlapDistance < kMinOverlap) continue;

		// 当たった面から押し返す
		pos += ret.m_hitNDir * (ret.m_overlapDistance * resolveRatio);
	}
}

void WallGrid::Query(const Math::Vector3& pos, std::vector<MapObject*>& outList) const
{
	outList.clear();

	const auto _it = m_cells.find(MakeCellKey(ToCellIndex(pos.x), ToCellIndex(pos.z)));
	if (_it != m_cells.end())
	{
		for (const auto& spWall : _it->second)
		{
			outList.push_back(spWall.get());
		}
	}

	for (const auto& spWall : m_largeObjects)
	{
		outList.push_back(spWall.get());
	}
}

int32_t WallGrid::ToCellIndex(float value)
{
	return static_cast<int32_t>(std::floor(value / kCellSize));
}

int64_t WallGrid::MakeCellKey(int32_t cx, int32_t cz)
{
	return (static_cast<int64_t>(cx) << 32) | static_cast<uint32_t>(cz);
}
