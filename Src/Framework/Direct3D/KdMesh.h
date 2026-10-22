#pragma once

//==========================================================
// メッシュ用 頂点情報
//==========================================================
struct KdMeshVertex
{
	Math::Vector3	Pos;		// 座標
	Math::Vector2	UV;			// UV
	unsigned int	Color = 0xFFFFFFFF;			// RGBA色(容量削減のため、各色0～255のUINT型)
	Math::Vector3	Normal;		// 法線
	Math::Vector3	Tangent;	// 接線

	std::array<short, 4>	SkinIndexList;		// スキニングIndexリスト
	std::array<float, 4>	SkinWeightList;		// スキニングウェイトリスト
};

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// インスタンシング用の「1インスタンス分」のデータ構造
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// これは KdMeshVertex とは別に、敵1体ごとに変化するデータをまとめたもの。
// 頂点バッファのSlot 1にバインドし、
// D3D11_INPUT_PER_INSTANCE_DATA として頂点シェーダーへ渡す。
//
// 【なぜ分けるのか？】
// KdMeshVertex(Slot 0)は「モデル1個分」で、全インスタンス共通。
// これに対しInstancedVertexDataは「インスタンスの数だけ」存在するデータ。
// GPUはこの2つのバッファを自動的に組み合わせて
// 「頂点A × インスタンス1」「頂点A × インスタンス2」…と描画してくれる。
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
struct InstancedVertexData
{
	// このインスタンス(このメッシュノード×この敵)の最終ワールド行列
	// = メッシュノードのモデル内オフセット行列 × 敵自身のワールド行列
	Math::Matrix	mWorld;

	// StructuredBuffer<float4x4> g_InstancedBones 内での、
	// このインスタンスのボーン行列が始まる位置(添字)
	// 例：敵0のボーンが0～299番、敵1のボーンが300～599番…という並びなら
	//     敵1のboneOffsetは300になる
	unsigned int	boneOffset = 0;

	// このインスタンスのアルファディザ割合
	float			ditherRate = 0.0f;

	// 16byteアライメント調整用(HLSL側のレジスタ境界に合わせるため)
	unsigned int	_pad[2] = { 0, 0 };
};

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// インスタンシング用の「1インスタンス分」のデータ構造（静的モデル）
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
struct InstancedVertexDataStatic
{
	Math::Matrix	mWorld;
	float			ditherRate	= 0.0f;	// アルファディザの割合(0=不透明、1=消える)
	float			_pad[3]		= {};
};

//==========================================================
// メッシュ用 面情報
//==========================================================
struct KdMeshFace
{
	UINT Idx[3];				// 三角形を構成する頂点のIndex
};

//==========================================================
// メッシュ用 サブセット情報
//==========================================================
struct KdMeshSubset
{
	UINT		MaterialNo = 0;		// マテリアルNo

	UINT		FaceStart = 0;		// 面Index　このマテリアルで使用されている最初の面のIndex
	UINT		FaceCount = 0;		// 面数　FaceStartから、何枚の面が使用されているかの
};

//==========================================================
//
// メッシュクラス
//
//==========================================================
class KdMesh
{
public:

	//=================================================
	// 取得・設定
	//=================================================

	// サブセット情報配列を取得
	const std::vector<KdMeshSubset>&	GetSubsets() const { return m_subsets; }

	// 頂点の座標配列を取得
	const std::vector<Math::Vector3>&	GetVertexPositions() const { return m_positions; }
	// 面の配列を取得
	const std::vector<KdMeshFace>&		GetFaces() const { return m_faces; }

	// 軸平行境界ボックス取得
	const DirectX::BoundingBox&			GetBoundingBox() const { return m_aabb; }
	// 境界球取得
	const DirectX::BoundingSphere&		GetBoundingSphere() const { return m_bs; }

	// メッシュデータをデバイスへセットする
	void SetToDevice() const;

	// メッシュデータ＋インスタンス用バッファをデバイスへセットする(インスタンシング描画用)
	//
	// ・pInstanceBuffer   … InstancedVertexData の配列が入った頂点バッファのアドレス
	// ・instanceByteStride… InstancedVertexData 1個分のバイトサイズ(=sizeof(InstancedVertexData))
	//
	// 通常のSetToDevice()との違いは、頂点バッファを「Slot 0(通常頂点)」と
	// 「Slot 1(インスタンスデータ)」の2本同時にバインドする点。
	void SetToDeviceInstanced(ID3D11Buffer* const* pInstanceBuffer, UINT instanceByteStride) const;

	// スキンメッシュ？
	bool IsSkinMesh() const { return m_isSkinMesh; }

	//=================================================
	// 作成・解放
	//=================================================

	// メッシュ作成
	// ・vertices		… 頂点配列
	// ・faces			… 面インデックス情報配列
	// ・subsets		… サブセット情報配列
	// 戻り値			… 成功：true
	bool Create(const std::vector<KdMeshVertex>& vertices, const std::vector<KdMeshFace>& faces, const std::vector<KdMeshSubset>& subsets, bool isSkinMesh);

	// 解放
	void Release()
	{
		m_vertBuf.Release();
		m_indxBuf.Release();
		m_subsets.clear();
		m_positions.clear();
		m_faces.clear();
	}

	~KdMesh()
	{
		Release();
	}

	//=================================================
	// 処理
	//=================================================

	// 指定サブセットを描画
	void DrawSubset(int subsetNo) const;

	// 指定サブセットをインスタンシング描画する
	//
	// ・subsetNo      … 描画するサブセット番号(マテリアルごとの区切り)
	// ・instanceCount … 同時に描画するインスタンス数(＝同時に出す敵の数)
	//
	// 内部では DrawIndexed の代わりに DrawIndexedInstanced を呼ぶ。
	// これが「1回のDrawコールでN体まとめて描画する」ための本体。
	void DrawSubsetInstanced(int subsetNo, UINT instanceCount) const;

	// 
	KdMesh() {}

public:

	// サブセットのインデックスセッター・ゲッター
	UINT GetBlendSubsetStartIndex() const { return m_blendSubsetStartIndex; }
	void SetBlendSubsetStartIndex(UINT idx) { m_blendSubsetStartIndex = idx; }

private:

	// 頂点バッファ
	KdBuffer					m_vertBuf;
	// インデックスバッファ
	KdBuffer					m_indxBuf;

	// サブセット情報
	std::vector<KdMeshSubset>	m_subsets;

	// 境界データ
	DirectX::BoundingBox		m_aabb;	// 軸平行境界ボックス
	DirectX::BoundingSphere		m_bs;	// 境界球

	// 座標のみの配列(複製)
	std::vector<Math::Vector3>	m_positions;
	// 面情報のみの配列(複製)
	std::vector<KdMeshFace>		m_faces;

	bool						m_isSkinMesh = false;

	// サブセットの並び替え用インデックス
	UINT						m_blendSubsetStartIndex = 0;

private:
	// コピー禁止用
	KdMesh(const KdMesh& src) = delete;
	void operator=(const KdMesh& src) = delete;
};
