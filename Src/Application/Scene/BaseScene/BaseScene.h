#pragma once

struct SpatialGrid;

class BaseScene
{
public :

	BaseScene()			 { Init(); }
	virtual ~BaseScene() {}

	void PreUpdate();
	void Update();
	void PostUpdate();

	void PreDraw();
	void Draw();
	void DrawSprite();
	void DrawDebug();

	// シーン変更時に実行される
	virtual void Enter();
	virtual void Exit();

	// オブジェクトリストを取得
	const std::list<std::shared_ptr<KdGameObject>>& GetObjList()
	{
		return m_objList;
	}
	
	// オブジェクトリストに追加
	void AddObject(const std::shared_ptr<KdGameObject>& _obj)
	{
		m_objList.push_back(_obj);
	}

	// 種類別にフィルタリング済みのリストを取得
	const std::vector<std::shared_ptr<KdGameObject>>& GetGroundObjList()const { return m_groundObjList; }
	const std::vector<std::shared_ptr<KdGameObject>>& GetBumpObjList()const { return m_bumpObjList; }
	const std::vector<std::shared_ptr<KdGameObject>>& GetDamageObjList()const { return m_damageObjList; }

	// 指定座標の周囲(3x3マス)にいるBumpオブジェクトだけを取得する
	// outListは呼び出し側で使い回してもらう想定(clearはこの関数内で行う)
	void GetNearbyBumpObjList(const Math::Vector3& pos, std::vector<std::weak_ptr<KdGameObject>>& outList) const;
	

protected :

	// 継承先シーンで必要ならオーバーライドする
	virtual void Event();
	virtual void Init();

	// m_objListを一回だけ走査し、種類別リストを構築する
	void RebuildCollisionCache();

	// 全オブジェクトのアドレスをリストで管理
	std::list<std::shared_ptr<KdGameObject>> m_objList;

	// 当たり判定用キャッシュ
	std::vector<std::shared_ptr<KdGameObject>> m_groundObjList	= {};	// TypeGroundを持つオブジェクト
	std::vector<std::shared_ptr<KdGameObject>> m_bumpObjList	= {};	// TypeBumpを持つオブジェクト
	std::vector<std::shared_ptr<KdGameObject>> m_damageObjList	= {};	// TypeDamageを持つオブジェクト

	// Bumpタイプのオブジェクトをグリッドに登録したもの
	std::shared_ptr<SpatialGrid> m_spBumpGrid = nullptr;
};
