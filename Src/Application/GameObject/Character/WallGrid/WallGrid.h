#pragma once

class MapObject;

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 壁(マップオブジェクト)の当たり判定の絞り込み用グリッド
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// マップをXZ平面上でkCellSize四方のマス目に分けて、壁を「触れるマス全部」に登録する。
// 敵やプレイヤーは、自分のいるマス1つ分だけを判定すればよく、マップが広くなっても重くならない。
// 壁は、扉のように原点まわりに回ることがあるので、
// 「原点を中心に、モデルの一番遠い角まで届く円」を基準に登録する(回っても、はみ出さない)。
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
class WallGrid
{
public:

	// 壁を登録し直す(マップが変わったときだけ呼ぶ。毎フレームは呼ばない)
	void Build(const std::vector<std::shared_ptr<MapObject>>& wallList);

	// 球(足元の座標と半径)を壁から押し出して、pos に反映する
	//   resolveRatio … 1回でどれだけ解決するか(1.0で完全に押し出す)
	void Resolve(Math::Vector3& pos, float radius, float resolveRatio) const;

	// 登録した壁の数(マップが変わったかの確認用)
	int GetObjectNum() const { return m_objectNum; }

private:

	// 1マスの一辺(m)
	static constexpr float kCellSize = 8.0f;

	// 判定する球の半径より大きくしておく余裕(m)。登録するときに、壁の範囲へ足す
	static constexpr float kQueryMargin = 3.0f;

	// 1つの壁がこれより多くのマスにまたがるなら、マス目に入れず、いつも判定する(地面など)
	static constexpr int64_t kMaxCellsPerObject = 64;

	// これより小さいめり込みは、押し出さない
	static constexpr float kMinOverlap = 0.01f;

	static int32_t ToCellIndex(float value);
	static int64_t MakeCellKey(int32_t cx, int32_t cz);

	// 指定座標のマスにある壁と、いつも判定する壁を集める
	void Query(const Math::Vector3& pos, std::vector<MapObject*>& outList) const;

	std::unordered_map<int64_t, std::vector<std::shared_ptr<MapObject>>> m_cells;
	std::vector<std::shared_ptr<MapObject>> m_largeObjects;
	int m_objectNum = 0;

	// 毎回メモリを確保しないための作業用(Resolveの中だけで使う)
	mutable std::vector<MapObject*> m_queryScratch;
	mutable std::list<KdCollider::CollisionResult> m_resultScratch;
};
