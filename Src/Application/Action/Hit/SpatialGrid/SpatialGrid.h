// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 当たり判定の絞り込み用グリッド
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// マップをXZ平面上でkCellSize四方のマス目に分割し、
// 「同じマス＋隣接8マス」にいるオブジェクトだけを高速に取り出せるようにする。
// 敵の数が増えても、1体あたりの判定相手はほぼ一定に抑えられる。
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////

struct SpatialGrid
{
	// 1マスの一辺のサイズ(m)。押し返し判定の半径(1.2f程度)より
	// 十分大きくしておくことで、隣接マスまで見れば取りこぼしが起きない
	static constexpr float kCellSize = 5.0f;

	std::unordered_map<int64_t, std::vector<std::weak_ptr<KdGameObject>>> m_cells;

	// 座標からマス目のキーを算出(x,zそれぞれのマス番号を64bit整数に詰め込む)
	static int64_t MakeCellKey(int32_t cx, int32_t cz)
	{
		return (static_cast<int64_t>(cx) << 32) | static_cast<uint32_t>(cz);
	}

	void Clear() { m_cells.clear(); }

	void Add(const std::shared_ptr<KdGameObject>& obj)
	{
		Math::Vector3 pos = obj->GetPos();
		int32_t cx = (int32_t)std::floor(pos.x / kCellSize);
		int32_t cz = (int32_t)std::floor(pos.z / kCellSize);

		m_cells[MakeCellKey(cx, cz)].push_back(obj);
	}

	// 指定座標の周囲3x3マス分のオブジェクトをoutListに追加する
	// (outList自体のclear()は呼び出し側の責任)
	void QueryNearby(const Math::Vector3& pos, std::vector<std::weak_ptr<KdGameObject>>& outList) const
	{
		int32_t cx = (int32_t)std::floor(pos.x / kCellSize);
		int32_t cz = (int32_t)std::floor(pos.z / kCellSize);

		for (int32_t dx = -1; dx <= 1; ++dx)
		{
			for (int32_t dz = -1; dz <= 1; ++dz)
			{
				auto it = m_cells.find(MakeCellKey(cx + dx, cz + dz));
				if (it == m_cells.end()) { continue; }

				for (auto& obj : it->second)
				{
					outList.push_back(obj);
				}
			}
		}
	}
};