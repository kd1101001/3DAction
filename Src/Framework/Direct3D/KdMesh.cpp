#include "Framework/KdFramework.h"

#include "KdMesh.h"

#include "KdGLTFLoader.h"

//=============================================================
//
// Mesh
//
//=============================================================

void KdMesh::SetToDevice() const
{
	// 頂点バッファセット
	UINT stride = sizeof(KdMeshVertex);	// 1頂点のサイズ
	UINT offset = 0;					// オフセット
	KdDirect3D::Instance().WorkDevContext()->IASetVertexBuffers(0, 1, m_vertBuf.GetAddress(), &stride, &offset);

	// インデックスバッファセット
	KdDirect3D::Instance().WorkDevContext()->IASetIndexBuffer(m_indxBuf.GetBuffer(), DXGI_FORMAT_R32_UINT, 0);

	//プリミティブ・トポロジーをセット
	KdDirect3D::Instance().WorkDevContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// インスタンシング描画用の頂点バッファセット
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// IASetVertexBuffers() は「複数のスロットに同時にバッファをセットできる」関数。
// 通常描画では Slot 0(モデルの頂点データ)だけを渡しているが、
// インスタンシングでは Slot 1 に「インスタンスごとのデータ」も同時に渡す。
//
// GPUの頂点シェーダーは、この2つのバッファを入力レイアウト(D3D11_INPUT_ELEMENT_DESC)の
// 設定に従って自動的に組み合わせて読んでくれる。
// 具体的には、
//   Slot 0側は D3D11_INPUT_PER_VERTEX_DATA   … 頂点ごとに1つ進む
//   Slot 1側は D3D11_INPUT_PER_INSTANCE_DATA … インスタンスごとに1つ進む(頂点が進んでも変わらない)
// という違いをGPU側が自動でやってくれる。これがインスタンシングの仕組みの中核。
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdMesh::SetToDeviceInstanced(ID3D11Buffer* const* pInstanceBuffer, UINT instanceByteStride) const
{
	// Slot 0 = 通常の頂点データ(座標・UV・法線など、モデル1個分)
	// Slot 1 = インスタンスデータ(ワールド行列・ボーンオフセットなど、敵の数だけ)
	ID3D11Buffer* buffers[2] = { m_vertBuf.GetBuffer(), *pInstanceBuffer };
	UINT strides[2] = { sizeof(KdMeshVertex), instanceByteStride };
	UINT offsets[2] = { 0, 0 };

	// 第1引数の0は「Slot 0から」の意味。2本まとめてセットしている
	KdDirect3D::Instance().WorkDevContext()->IASetVertexBuffers(0, 2, buffers, strides, offsets);

	// インデックスバッファはインスタンス間で共通(同じモデルの形なので)
	KdDirect3D::Instance().WorkDevContext()->IASetIndexBuffer(m_indxBuf.GetBuffer(), DXGI_FORMAT_R32_UINT, 0);

	KdDirect3D::Instance().WorkDevContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

//=============================================================
// 生成
// 頂点配列、インデックス配列、サブセット配列（マテリアルなど）の生成
//=============================================================
bool KdMesh::Create(const std::vector<KdMeshVertex>& vertices, const std::vector<KdMeshFace>& faces, const std::vector<KdMeshSubset>& subsets, bool isSkinMesh)
{
	Release();

	//------------------------------
	// サブセット情報
	//------------------------------
	m_subsets = subsets;

	//------------------------------
	// 頂点バッファ作成
	//------------------------------
	if(vertices.size() > 0)
	{
		// 書き込むデータ
		D3D11_SUBRESOURCE_DATA initData;
		initData.pSysMem = &vertices[0];				// バッファに書き込む頂点配列の先頭アドレス
		initData.SysMemPitch = 0;
		initData.SysMemSlicePitch = 0;

		// 頂点バッファ作成
		if (FAILED(m_vertBuf.Create(D3D11_BIND_VERTEX_BUFFER, sizeof(KdMeshVertex) * (UINT)vertices.size(), D3D11_USAGE_DEFAULT, &initData)))
		{
			Release();
			return false;
		}

		// 座標のみの配列
		m_positions.resize(vertices.size());
		for (UINT i = 0; i < m_positions.size(); i++)
		{
			m_positions[i] = vertices[i].Pos;
		}

		// AA境界データ作成
		DirectX::BoundingBox::CreateFromPoints(m_aabb, m_positions.size(), &m_positions[0], sizeof(Math::Vector3));
		// 境界球データ作成
		DirectX::BoundingSphere::CreateFromPoints(m_bs, m_positions.size(), &m_positions[0], sizeof(Math::Vector3));
	}	

	//------------------------------
	// インデックスバッファ作成
	//------------------------------
	if(faces.size() > 0)
	{
		// 書き込むデータ
		D3D11_SUBRESOURCE_DATA initData;
		initData.pSysMem = &faces[0];				// バッファに書き込む頂点配列の先頭アドレス
		initData.SysMemPitch = 0;
		initData.SysMemSlicePitch = 0;

		// バッファ作成
		if (FAILED(m_indxBuf.Create(D3D11_BIND_INDEX_BUFFER, (UINT)faces.size() * sizeof(KdMeshFace), D3D11_USAGE_DEFAULT, &initData)))
		{
			Release();
			return false;
		}

		// 面情報コピー
		m_faces = faces;
	}


	m_isSkinMesh = isSkinMesh;

	return true;
}


void KdMesh::DrawSubset(int subsetNo) const
{
	// 範囲外のサブセットはスキップ
	if (subsetNo >= (int)m_subsets.size())return;
	// 面数が0なら描画スキップ
	if (m_subsets[subsetNo].FaceCount == 0)return;

	// 描画
	KdDirect3D::Instance().WorkDevContext()->DrawIndexed(m_subsets[subsetNo].FaceCount * 3, m_subsets[subsetNo].FaceStart * 3, 0);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// インスタンシング描画
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// DrawIndexed() との違いは「1回の呼び出しでinstanceCount体分描画される」こと。
//
// DrawIndexed()の場合、10体描画したければCPU側で
//   for (10体分) { DrawIndexed(...); }
// と10回GPUに命令を送る必要があった(＝DrawCall 10回)。
//
// DrawIndexedInstanced()なら、GPUに「これを10個分描画して」と1回頼むだけで済む。
// CPU→GPUへの命令送信コスト(DrawCallオーバーヘッド)が1回分になるのが最大のメリット。
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdMesh::DrawSubsetInstanced(int subsetNo, UINT instanceCount) const
{
	if (subsetNo >= (int)m_subsets.size())return;
	if (m_subsets[subsetNo].FaceCount == 0)return;
	if (instanceCount == 0)return;

	KdDirect3D::Instance().WorkDevContext()->DrawIndexedInstanced(
		m_subsets[subsetNo].FaceCount * 3,	// IndexCountPerInstance … 1インスタンスあたりのインデックス数(=普段のDrawIndexedと同じ)
		instanceCount,						// InstanceCount		 … 何体分まとめて描画するか
		m_subsets[subsetNo].FaceStart * 3,	// StartIndexLocation	 … インデックスバッファ内の開始位置
		0,									// BaseVertexLocation	 … 頂点バッファ内のオフセット(通常0)
		0);									// StartInstanceLocation … インスタンスバッファ内の開始位置(通常0)
}
