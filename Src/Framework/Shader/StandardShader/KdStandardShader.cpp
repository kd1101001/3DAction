#include "Framework/KdFramework.h"

#include "KdStandardShader.h"


//================================================
// 描画準備
//================================================

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 陰影をつけるオブジェクトの描画の直前処理（不透明な物体やキャラクタの板ポリゴン）
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// シェーダーのパイプライン変更
// LitShaderで使用するリソースのバッファー設定
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::BeginLit()
{
	// 頂点シェーダーのパイプライン変更
	if (KdShaderManager::Instance().SetVertexShader(m_VS_Lit))
	{
		KdShaderManager::Instance().SetInputLayout(m_inputLayout);

		KdShaderManager::Instance().SetVSConstantBuffer(0, m_cb0_Obj.GetAddress());
		KdShaderManager::Instance().SetVSConstantBuffer(1, m_cb1_Mesh.GetAddress());
	}

	// ピクセルシェーダーのパイプライン変更
	if (KdShaderManager::Instance().SetPixelShader(m_PS_Lit))
	{
		KdShaderManager::Instance().SetPSConstantBuffer(0, m_cb0_Obj.GetAddress());
		KdShaderManager::Instance().SetPSConstantBuffer(2, m_cb2_Material.GetAddress());
	}

	// ボーン情報をセット(スキンメッシュ対応)
	KdShaderManager::Instance().SetVSConstantBuffer(3, m_cb3_Bone.GetAddress());

	// シャドウマップのテクスチャをセット
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(10, 1, m_depthMapFromLightRTPack.m_RTTexture->WorkSRViewAddress());

	// 通常テクスチャ用サンプラーのセット
	KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Anisotropic_Wrap, 0);

	// 影ぼかし用の比較機能付きサンプラーのセット
	KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Linear_Clamp_Cmp, 1);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 陰影ありオブジェクトの描画修了
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// 影を書き込む用に使用していたGenDepthFromLightで生成した深度SRVの解放
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::EndLit()
{
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(10, 1, &pNullSRV);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 陰影をつけないオブジェクトの描画の直前処理（エフェクトや半透明物）
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// シェーダーのパイプライン変更
// UnLitShaderで使用するリソースのバッファー設定
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::BeginUnLit()
{
	if (KdShaderManager::Instance().SetVertexShader(m_VS_UnLit))
	{
		KdShaderManager::Instance().SetInputLayout(m_inputLayout);

		KdShaderManager::Instance().SetVSConstantBuffer(0, m_cb0_Obj.GetAddress());
		KdShaderManager::Instance().SetVSConstantBuffer(1, m_cb1_Mesh.GetAddress());
	}

	if (KdShaderManager::Instance().SetPixelShader(m_PS_UnLit))
	{
		KdShaderManager::Instance().SetPSConstantBuffer(0, m_cb0_Obj.GetAddress());
		KdShaderManager::Instance().SetPSConstantBuffer(2, m_cb2_Material.GetAddress());
	}
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 陰影なしオブジェクトの描画終了
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::EndUnLit()
{
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 影を生み出すオブジェクトの情報描画（光を遮る物体）
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// シェーダーのパイプライン変更
// GenDepthMapFromLightShaderで使用するリソースのバッファー設定
// 書き込むテクスチャーを深度用の赤一色のテクスチャに切り替え
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::BeginGenerateDepthMapFromLight()
{
	if (KdShaderManager::Instance().SetVertexShader(m_VS_GenDepthFromLight))
	{
		KdShaderManager::Instance().SetInputLayout(m_inputLayout);

		KdShaderManager::Instance().SetVSConstantBuffer(0, m_cb0_Obj.GetAddress());
		KdShaderManager::Instance().SetVSConstantBuffer(1, m_cb1_Mesh.GetAddress());
	}

	// ボーン情報をセット(スキンメッシュ対応)
	KdShaderManager::Instance().SetVSConstantBuffer(3, m_cb3_Bone.GetAddress());

	if (KdShaderManager::Instance().SetPixelShader(m_PS_GenDepthFromLight))
	{
		KdShaderManager::Instance().SetPSConstantBuffer(0, m_cb0_Obj.GetAddress());
	}

	m_depthMapFromLightRTPack.ClearTexture(kRedColor);
	m_depthMapFromLightRTChanger.ChangeRenderTarget(m_depthMapFromLightRTPack);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 影を生み出すオブジェクトの描画終了
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// レンダーターゲットを元に戻す
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::EndGenerateDepthMapFromLight()
{
	m_depthMapFromLightRTChanger.UndoRenderTarget();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// インスタンシング描画の開始準備
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// 通常のBeginLit()とほぼ同じだが、
// 　・頂点シェーダー/入力レイアウトをインスタンシング専用のものに切り替える
// 　・cb1_Mesh(g_mWorld)・cb3_Bone(g_mBones)は使わないのでセットしない
// という点が違う。ピクセルシェーダーは通常のm_PS_Litをそのまま流用できる
// (ライティング計算はワールド座標・法線さえ正しく渡ってくれば、
//  1体描画かインスタンシングかを気にする必要がないため)。
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::BeginLitInstanced()
{
	if (KdShaderManager::Instance().SetVertexShader(m_VS_LitInstanced))
	{
		KdShaderManager::Instance().SetInputLayout(m_inputLayoutInstanced);

		// cb0_Obj(UVタイリング・スキン有無フラグなど)はバッチ全体で共通の値として引き続き使う
		KdShaderManager::Instance().SetVSConstantBuffer(0, m_cb0_Obj.GetAddress());
	}

	if (KdShaderManager::Instance().SetPixelShader(m_PS_Lit)) // ピクセルシェーダーは通常版を共用
	{
		KdShaderManager::Instance().SetPSConstantBuffer(0, m_cb0_Obj.GetAddress());
		KdShaderManager::Instance().SetPSConstantBuffer(2, m_cb2_Material.GetAddress());
	}

	// シャドウマップテクスチャのセット(通常のBeginLit()と同じ)
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(10, 1, m_depthMapFromLightRTPack.m_RTTexture->WorkSRViewAddress());

	KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Anisotropic_Wrap, 0);
	KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Linear_Clamp_Cmp, 1);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// インスタンシング描画の終了処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::EndLitInstanced()
{
	// VSのt0にバインドしていたボーン用StructuredBufferを解除しておく
	// (解除しないと、次に別の描画でt0を使うシェーダーが動いたときに
	//  古いバッファが残ってしまい、意図しない挙動やD3Dの警告の原因になる)
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	KdDirect3D::Instance().WorkDevContext()->VSSetShaderResources(0, 1, &pNullSRV);

	ID3D11ShaderResourceView* pNullSRV2 = nullptr;
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(10, 1, &pNullSRV2);
}

void KdStandardShader::BeginLitMDInstanced()
{
	if (KdShaderManager::Instance().SetVertexShader(m_VS_LitMDInstanced))
	{
		KdShaderManager::Instance().SetInputLayout(m_inputLayoutInstancedStatic);

		// cb0_Obj(UVタイリング・スキン有無フラグなど)はバッチ全体で共通の値として引き続き使う
		KdShaderManager::Instance().SetVSConstantBuffer(0, m_cb0_Obj.GetAddress());
	}

	if (KdShaderManager::Instance().SetPixelShader(m_PS_Lit)) // ピクセルシェーダーは通常版を共用
	{
		KdShaderManager::Instance().SetPSConstantBuffer(0, m_cb0_Obj.GetAddress());
		KdShaderManager::Instance().SetPSConstantBuffer(2, m_cb2_Material.GetAddress());
	}

	// シャドウマップテクスチャのセット(通常のBeginLit()と同じ)
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(10, 1, m_depthMapFromLightRTPack.m_RTTexture->WorkSRViewAddress());

	KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Anisotropic_Wrap, 0);
	KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Linear_Clamp_Cmp, 1);
}

void KdStandardShader::EndLitMDInstanced()
{
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	KdDirect3D::Instance().WorkDevContext()->VSSetShaderResources(0, 1, &pNullSRV);

	ID3D11ShaderResourceView* pNullSRV2 = nullptr;
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(10, 1, &pNullSRV2);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// インスタンシング描画の開始処理（影）
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::BeginGenerateDepthMapFromLightInstanced()
{
	if (KdShaderManager::Instance().SetVertexShader(m_VS_GenDepthFromLightInstanced))
	{
		KdShaderManager::Instance().SetInputLayout(m_inputLayoutInstanced);
		KdShaderManager::Instance().SetVSConstantBuffer(0, m_cb0_Obj.GetAddress());
	}

	if (KdShaderManager::Instance().SetPixelShader(m_PS_GenDepthFromLight))
	{
		KdShaderManager::Instance().SetPSConstantBuffer(0, m_cb0_Obj.GetAddress());
	}

	// 描画先を影マップテクスチャに切り替える
	// (ClearTextureは呼ばない！非インスタンス版が既にクリア済みの
	// 同じ影マップに追加で描き込むだけなので、ここで赤クリアすると
	// 非インスタンス版で描いた分が消えてしまう)
	m_depthMapFromLightRTChanger.ChangeRenderTarget(m_depthMapFromLightRTPack);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// インスタンシング描画の終了処理（影）
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::EndGenerateDepthMapFromLightInstanced()
{
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	KdDirect3D::Instance().WorkDevContext()->VSSetShaderResources(0, 1, &pNullSRV);

	// レンダーターゲットを元(バックバッファ)に戻す
	m_depthMapFromLightRTChanger.UndoRenderTarget();
}

void KdStandardShader::BeginGenerateDepthMapFromLightMDInstanced()
{
	if (KdShaderManager::Instance().SetVertexShader(m_VS_GenDepthFromLightMDInstanced))
	{
		KdShaderManager::Instance().SetInputLayout(m_inputLayoutInstancedStatic);
		KdShaderManager::Instance().SetVSConstantBuffer(0, m_cb0_Obj.GetAddress());
	}

	if (KdShaderManager::Instance().SetPixelShader(m_PS_GenDepthFromLight))
	{
		KdShaderManager::Instance().SetPSConstantBuffer(0, m_cb0_Obj.GetAddress());
	}

	// 描画先を影マップテクスチャに切り替える
	// (ClearTextureは呼ばない！非インスタンス版が既にクリア済みの
	// 同じ影マップに追加で描き込むだけなので、ここで赤クリアすると
	// 非インスタンス版で描いた分が消えてしまう)
	m_depthMapFromLightRTChanger.ChangeRenderTarget(m_depthMapFromLightRTPack);
}

void KdStandardShader::EndGenerateDepthMapFromLightMDInstanced()
{
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	KdDirect3D::Instance().WorkDevContext()->VSSetShaderResources(0, 1, &pNullSRV);

	// レンダーターゲットを元(バックバッファ)に戻す
	m_depthMapFromLightRTChanger.UndoRenderTarget();
}


//================================================
// 描画関数
//================================================

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// メッシュを描画
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// メッシュの頂点データや3Dワールド情報・マテリアル情報をシェーダー(GPU)に転送する
// サブセットごとに描画命令を呼び出す：サブセットの個数分処理が重くなる
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::DrawMesh(const KdMesh* mesh, const Math::Matrix& mWorld,
	const std::vector<KdMaterial>& materials, const Math::Vector4& colRate, const Math::Vector3& emissive)
{
	if (mesh == nullptr) { return; }

	// メッシュの頂点情報転送
	mesh->SetToDevice();

	// 3Dワールド行列転送
	m_cb1_Mesh.Work().mW = mWorld;
	m_cb1_Mesh.Write();

	const UINT subsetCount = (UINT)mesh->GetSubsets().size();

	// サブセットを並び変えた順に処理する
	for (UINT subi = 0; subi < subsetCount; subi++)
	{
		// 面が１枚も無い場合はスキップ
		if (mesh->GetSubsets()[subi].FaceCount == 0) continue;

		// マテリアルデータの転送
		const KdMaterial& material = materials[mesh->GetSubsets()[subi].MaterialNo];
		WriteMaterial(material, colRate, emissive);

		//-----------------------
		// サブセット描画
		//-----------------------
		mesh->DrawSubset(subi);

		// ラスタライザーを元に戻す
		KdShaderManager::Instance().UndoRasterizerState();

		// 深度ステンシルステートを変更直前のステートに戻す
		KdShaderManager::Instance().UndoDepthStencilState();
	}
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// モデルデータを描画（スタティック(アニメーションをしない)なモデル専用
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// データに所属する全ての描画用メッシュを描画する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::DrawModel(const KdModelData& rModel, const Math::Matrix& mWorld,
	const Math::Color& colRate, const Math::Vector3& emissive)
{
	// オブジェクト単位の情報転送
	if (m_dirtyCBObj)
	{
		m_cb0_Obj.Write();
	}

	auto& dataNodes = rModel.GetOriginalNodes();

	// 全描画用メッシュノードを描画
	for (auto& nodeIdx : rModel.GetDrawMeshNodeIndices())
	{
		// 描画
		DrawMesh(dataNodes[nodeIdx].m_spMesh.get(), dataNodes[nodeIdx].m_worldTransform * mWorld, 
			rModel.GetMaterials(), colRate, emissive);
	}

	// 定数に変更があった場合は自動的に初期状態に戻す
	if(m_dirtyCBObj)
	{
		ResetCBObject();
	}
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// モデルワークを描画（ダイナミック(アニメーションをする)なモデルに対応
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// データに所属する全ての描画用メッシュをワークの3D行列に従って描画する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::DrawModel(KdModelWork& rModel, const Math::Matrix& mWorld,
	const Math::Color& colRate, const Math::Vector3& emissive)
{
	if (!rModel.IsEnable()) { return; }

	const std::shared_ptr<KdModelData>& data = rModel.GetData();

	// データがないときはスキップ
	if (data == nullptr) { return; }

	if (rModel.NeedCalcNodeMatrices())
	{
		rModel.CalcNodeMatrices();
	}

	// オブジェクト単位の情報転送(スキンメッシュ対応)
	SetIsSkinMeshObj(data->IsSkinMesh());
	if (m_dirtyCBObj)
	{
		m_cb0_Obj.Write();
	}

	auto& workNodes = rModel.GetNodes();
	auto& dataNodes = data->GetOriginalNodes();

	// スキンメッシュモデルの場合：ボーン情報を書き込み(スキンメッシュ対応)
	if (data->IsSkinMesh())
	{
		// ノード内からボーン情報を取得
		for (auto&& nodeIdx : data->GetBoneNodeIndices())
		{
			if (nodeIdx >= KdStandardShader::maxBoneBufferSize) { assert(0 && "転送できるボーンの上限数を超えました"); return; }

			auto& dataNode = dataNodes[nodeIdx];
			auto& workNode = workNodes[nodeIdx];

			// ボーン情報からGPUに渡す行列の計算
			m_cb3_Bone.Work().mBones[dataNode.m_boneIndex] = dataNode.m_boneInverseWorldMatrix * workNode.m_worldTransform;

			m_cb3_Bone.Write();
		}
	}
	

	// 全描画用メッシュノードを描画
	for (auto& nodeIdx : data->GetDrawMeshNodeIndices())
	{
		// 描画
		DrawMesh(dataNodes[nodeIdx].m_spMesh.get(), workNodes[nodeIdx].m_worldTransform * mWorld,
			data->GetMaterials(), colRate, emissive);
	}

	// 定数に変更があった場合は自動的に初期状態に戻す
	if (m_dirtyCBObj)
	{
		ResetCBObject();
	}

	KdShaderManager::Instance().UndoRasterizerState();
	KdShaderManager::Instance().UndoDepthStencilState();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// ポリゴンを描画（モデル以外のプログラム上で生成された頂点の集合体
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// データに所属する全ての描画用メッシュをワークの3D行列に従って描画する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::DrawPolygon(const KdPolygon& rPolygon, const Math::Matrix& mWorld,
	const Math::Color& colRate, const Math::Vector3& emissive)
{
	if (!rPolygon.IsEnable()) { return; }

	// ポリゴン描画用の頂点取得
	auto& vertices = rPolygon.GetVertices();

	// 頂点数が3より少なければポリゴンが形成できないので描画不能
	if (vertices.size() < 3) { return; }

	// オブジェクト単位の定数バッファで変更があった場合のみ情報転送
	if (m_dirtyCBObj)
	{
		m_cb0_Obj.Write();
	}

	// 3Dワールド行列転送
	m_cb1_Mesh.Work().mW = mWorld;
	m_cb1_Mesh.Write();

	// マテリアルの転送
	if (rPolygon.GetMaterial())
	{
		WriteMaterial(*rPolygon.GetMaterial(), colRate, emissive);
	}
	else
	{
		WriteMaterial(KdMaterial(), colRate, emissive);
	}

	KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullNone);

	// サンプラーステートの変更:ポリゴンの描画なので、テクスチャの末端が繰り返されると不自然な描画になるため変更が必要
	if (KdShaderManager::Instance().IsPixelArtStyle())
	{
		KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Point_Clamp);
	}
	else
	{
		KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Anisotropic_Clamp);
	}

	// 描画パイプラインのチェック
	ID3D11VertexShader* pNowVS = nullptr;
	KdDirect3D::Instance().WorkDevContext()->VSGetShader(&pNowVS, nullptr, nullptr);
	bool isLitShader = m_VS_Lit == pNowVS;
	KdSafeRelease(pNowVS);

	// 陰影ありのシェーダーで2Dオブジェクトを描画する時
	if (isLitShader && rPolygon.Is2DObject())
	{
		std::vector<KdPolygon::Vertex> _2DVertices = vertices;

		// ポリゴンの法線を光に向ける処理：どの方向に向いていても光の影響を正面からに受けるように変換
		ConvertNormalsFor2D(_2DVertices, mWorld);

		// 2DObject用に変換した頂点配列を描画
		KdDirect3D::Instance().DrawVertices(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP, (signed)_2DVertices.size(), &_2DVertices[0], sizeof(KdPolygon::Vertex));
	}
	else
	{
		// 頂点配列を描画
		KdDirect3D::Instance().DrawVertices(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP, (signed)vertices.size(), &vertices[0], sizeof(KdPolygon::Vertex));
	}

	KdShaderManager::Instance().UndoSamplerState();

	KdShaderManager::Instance().UndoRasterizerState();

	// 定数に変更があった場合は自動的に初期状態に戻す
	if (m_dirtyCBObj)
	{
		ResetCBObject();
	}
}

void KdStandardShader::DrawVertices(const std::vector<KdPolygon::Vertex>& vertices, const Math::Matrix& mWorld,
	const Math::Color& colRate)
{
	// 頂点数が2より少なければポリゴンが形成できないので描画不能
	if (vertices.size() < 2) { return; }

	// オブジェクト単位の定数バッファで変更があった場合のみ情報転送
	if (m_dirtyCBObj)
	{
		m_cb0_Obj.Write();
	}

	// 3Dワールド行列転送
	m_cb1_Mesh.Work().mW = mWorld;
	m_cb1_Mesh.Write();

	// マテリアルの転送
	WriteMaterial(KdMaterial(), colRate, Math::Vector3::Zero);

	KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullNone);
	KdShaderManager::Instance().ChangeDepthStencilState(KdDepthStencilState::ZDisable);

	// サンプラーステートの変更:ポリゴンの描画なので、テクスチャの末端が繰り返されると不自然な描画になるため変更が必要
	if (KdShaderManager::Instance().IsPixelArtStyle())
	{
		KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Point_Clamp);
	}
	else
	{
		KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Anisotropic_Clamp);
	}

	// 描画パイプラインのチェック
	ID3D11VertexShader* pNowVS = nullptr;
	KdDirect3D::Instance().WorkDevContext()->VSGetShader(&pNowVS, nullptr, nullptr);

	KdSafeRelease(pNowVS);

	// 頂点配列を描画
	KdDirect3D::Instance().DrawVertices(D3D_PRIMITIVE_TOPOLOGY_LINELIST, (signed)vertices.size(), &vertices[0], sizeof(KdPolygon::Vertex));

	KdShaderManager::Instance().UndoSamplerState();

	KdShaderManager::Instance().UndoDepthStencilState();

	KdShaderManager::Instance().UndoRasterizerState();
	// 定数に変更があった場合は自動的に初期状態に戻す
	if (m_dirtyCBObj)
	{
		ResetCBObject();
	}
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 同一モデルを複数体まとめて描画する(建物などの静的オブジェクト専用、本体)
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// この関数はKdModelData(アニメーションしない静的モデル)専用です
//
//   instanceWorlds … 建物1体ごとのワールド行列 (サイズ＝出したい数)
//
// 処理の流れ:
//   1. モデルの描画ノードごとに、各インスタンスのワールド行列から
//      InstancedVertexDataを作り、頂点バッファへ転送
//      (静的モデルなのでボーン行列の転送は不要)
//   2. DrawSubsetInstanced()で1回のDrawコールにまとめて描画
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::DrawModelInstanced(
	const std::shared_ptr<KdModelData>& modelData,
	const std::vector<Math::Matrix>& instanceWorlds,
	const Math::Color& colRate,
	const Math::Vector3& emissive,
	const std::vector<float>* pDitherRates)
{
	const UINT instanceCount = (UINT)instanceWorlds.size();
	if (instanceCount == 0) return;
	if (!modelData) return;

	// オブジェクト単位の情報転送
	if (m_dirtyCBObj) { m_cb0_Obj.Write(); }

	auto& dataNodes = modelData->GetOriginalNodes();

	// ==================================================================
	// 
	// メッシュノードごとに描画
	// 
	// ==================================================================
	std::vector<InstancedVertexDataStatic> instanceDataBuffer(instanceCount);

	for (auto& nodeIdx : modelData->GetDrawMeshNodeIndices())
	{
		const KdMesh* pMesh = dataNodes[nodeIdx].m_spMesh.get();
		if (!pMesh) continue;

		// このノードが本来持っている「モデル内でのオフセット行列」を取得する
		const Math::Matrix& nodeOffsetMatrix = dataNodes[nodeIdx].m_worldTransform;

		// ----------------------------------------------------------------
		// 
		// このノードのワールド行列は各インスタンスの行列から取得
		// 
		// ----------------------------------------------------------------
		for (UINT i = 0; i < instanceCount; ++i)
		{
			instanceDataBuffer[i].mWorld	 = nodeOffsetMatrix * instanceWorlds[i];
			instanceDataBuffer[i].ditherRate = pDitherRates ? (*pDitherRates)[i] : 0.0f;
		}

		// per-instance頂点バッファへ転送(こちらも容量が足りていれば作り直さない)
		UINT neededBytes = sizeof(InstancedVertexDataStatic) * instanceCount;
		if (instanceCount > m_instanceVertexBufferStaticCapacity)
		{
			m_instanceVertexBufferStaticCapacity = instanceCount;

			D3D11_SUBRESOURCE_DATA srd = { instanceDataBuffer.data(), 0, 0 };
			m_instanceVertexBufferStatic.Create(D3D11_BIND_VERTEX_BUFFER, sizeof(InstancedVertexDataStatic) * m_instanceVertexBufferStaticCapacity, D3D11_USAGE_DYNAMIC, &srd);
		}
		else
		{
			m_instanceVertexBufferStatic.WriteData(instanceDataBuffer.data(), neededBytes);
		}

		pMesh->SetToDeviceInstanced(m_instanceVertexBufferStatic.GetAddress(), sizeof(InstancedVertexDataStatic));

		for (UINT subi = 0; subi < pMesh->GetSubsets().size(); subi++)
		{
			if (pMesh->GetSubsets()[subi].FaceCount == 0) continue;

			const KdMaterial& material = modelData->GetMaterials()[pMesh->GetSubsets()[subi].MaterialNo];
			WriteMaterial(material, colRate, emissive);

			// N体まとめて1回のDrawコール
			pMesh->DrawSubsetInstanced(subi, instanceCount);
		}
	}

	if (m_dirtyCBObj) { ResetCBObject(); }
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 同一モデルを複数体まとめて描画する(本体)
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// 引数の意味(再掲):
//   instanceWorlds            … 敵1体ごとのワールド行列 (サイズ＝出したい敵の数)
//
// 処理の流れ:
//   1. 全インスタンス分のボーン行列を1本のStructuredBufferに連結して転送
//   2. モデルの描画ノードごとに、
//      「そのノードのモデル内オフセット行列 × 各インスタンスのワールド行列」
//      を計算してInstancedVertexDataを敵の数だけ作り、頂点バッファへ転送
//   3. DrawSubsetInstanced()で1回のDrawコールにまとめて描画
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::DrawModelInstanced(
	const std::vector<std::shared_ptr<KdModelWork>>& instanceModels,
	const std::vector<Math::Matrix>& instanceWorlds,
	const Math::Color& colRate,
	const Math::Vector3& emissive,
	const std::vector<float>* pDitherRates)
{
	if (instanceModels.empty()) { return; }

	DrawModelInstanced(instanceModels[0]->GetData(), instanceModels, instanceWorlds, colRate, emissive, pDitherRates);
}

void KdStandardShader::DrawModelInstanced(
	const std::shared_ptr<KdModelData>& spMeshData,
	const std::vector<std::shared_ptr<KdModelWork>>& instanceModels,
	const std::vector<Math::Matrix>& instanceWorlds,
	const Math::Color& colRate,
	const Math::Vector3& emissive,
	const std::vector<float>* pDitherRates)
{
	const UINT instanceCount = (UINT)instanceModels.size();
	if (instanceCount == 0) { return; }

	// 呼び出し側のミス防止：2つの配列は必ず同じ要素数(＝同じ敵の並び順)でなければならない
	if (instanceWorlds.size() != instanceCount)
	{
		assert(0 && "instanceModelsとinstanceWorldsの要素数が一致しません");
		return;
	}

	// ----------------------------------------------------------------
	// バッチ内の全員が「同じモデルデータ」を共有している前提。
	// (異なるモデルを混在させたい場合は、呼び出し側でモデルごとに
	//  DrawModelInstanced()を分けて呼ぶ必要がある＝EnemyManager側でのグループ分け)
	// ----------------------------------------------------------------
	const std::shared_ptr<KdModelData>& data = spMeshData;
	if (!data) { return; }

	// ポーズはノード番号で引くので、ノード数が違うと範囲外アクセスになる
	if (instanceModels[0]->GetNodes().size() != data->GetOriginalNodes().size())
	{
		assert(0 && "メッシュ用のモデルデータと、敵のモデルワークのノード数が一致しません");
		return;
	}

	// オブジェクト単位の情報転送(スキンメッシュ対応) … DrawModel(KdModelWork&,...)と同じ
	SetIsSkinMeshObj(data->IsSkinMesh());
	if (m_dirtyCBObj) { m_cb0_Obj.Write(); }

	auto& dataNodes = data->GetOriginalNodes();

	// このモデルのボーン数(cb3_Boneの300本固定と違い、実際に必要な本数だけ使う)
	const UINT boneCountPerInstance = (UINT)data->GetBoneNodeIndices().size();

	// ==================================================================
	// ① 各インスタンスのボーン行列を計算し、1本の配列に連結する
	// ==================================================================
	std::vector<Math::Matrix> allBoneMatrices;
	std::vector<UINT> boneOffsets(instanceCount, 0);

	if (data->IsSkinMesh() && boneCountPerInstance > 0)
	{
		allBoneMatrices.resize((size_t)instanceCount * boneCountPerInstance, Math::Matrix::Identity);

		for (UINT i = 0; i < instanceCount; ++i)
		{
			std::shared_ptr<KdModelWork> spWork = instanceModels[i];

			// 汚れている(ノードが動いた)場合だけ再計算 … DrawModel(KdModelWork&,...)と同じ
			if (spWork->NeedCalcNodeMatrices())
			{
				spWork->CalcNodeMatrices();
			}

			// このインスタンスのボーン行列が allBoneMatrices の何番目から始まるか
			boneOffsets[i] = i * boneCountPerInstance;

			auto& workNodes = spWork->GetNodes();

			// ----- ここが254行目の元コードと完全に同じ計算式 -----
			// m_cb3_Bone.Work().mBones[dataNode.m_boneIndex] = dataNode.m_boneInverseWorldMatrix * workNode.m_worldTransform;
			// との違いは、書き込み先が「1体分のcbuffer配列」ではなく
			// 「このインスタンス用にオフセットされたallBoneMatrices」になっている点だけ。
			for (auto&& nodeIdx : data->GetBoneNodeIndices())
			{
				auto& dataNode = dataNodes[nodeIdx];
				auto& workNode = workNodes[nodeIdx];

				allBoneMatrices[boneOffsets[i] + dataNode.m_boneIndex] =
					dataNode.m_boneInverseWorldMatrix * workNode.m_worldTransform;
			}
		}

		// StructuredBufferへ転送(容量が足りていればWriteDataだけで済ませ、作り直しを避ける)
		if (allBoneMatrices.size() > m_instancedBonesBufferCapacity)
		{
			m_instancedBonesBufferCapacity = (UINT)allBoneMatrices.size();

			D3D11_SUBRESOURCE_DATA srd = { allBoneMatrices.data(), 0, 0 };
			m_instancedBonesBuffer.CreateStructured(sizeof(Math::Matrix), m_instancedBonesBufferCapacity, D3D11_USAGE_DYNAMIC, &srd);
		}
		else
		{
			m_instancedBonesBuffer.WriteData(allBoneMatrices.data(), sizeof(Math::Matrix) * (UINT)allBoneMatrices.size());
		}

		// VS_Lit_Instanced.hlsl の StructuredBuffer<BoneMatrix> g_InstancedBones : register(t0) へバインド
		KdDirect3D::Instance().WorkDevContext()->VSSetShaderResources(0, 1, m_instancedBonesBuffer.GetSRVAddress());
	}

	// ==================================================================
	// ② メッシュノードごとに描画
	// ==================================================================
	std::vector<InstancedVertexData> instanceDataBuffer(instanceCount);

	for (auto& nodeIdx : data->GetDrawMeshNodeIndices())
	{
		const KdMesh* pMesh = dataNodes[nodeIdx].m_spMesh.get();
		if (!pMesh) { continue; }

		// ----------------------------------------------------------------
		// ★重要：このノードのワールド行列は「各インスタンス自身のworkNodes」から取る。
		//
		// 以前の版では「ノードのオフセットはモデル内で固定」という前提を置いていましたが、
		// KdModelWorkベースに変えたことで、各敵が持つworkNodes[nodeIdx].m_worldTransformを
		// そのまま使えるようになりました。これは既存の
		//   DrawMesh(mesh, workNodes[nodeIdx].m_worldTransform * mWorld, ...)
		// と全く同じ考え方で、ノードが親ボーンの影響で動くケースにも正しく対応できます。
		// ----------------------------------------------------------------
		for (UINT i = 0; i < instanceCount; ++i)
		{
			auto& workNodes = instanceModels[i]->GetNodes();

			instanceDataBuffer[i].mWorld = workNodes[nodeIdx].m_worldTransform * instanceWorlds[i];
			instanceDataBuffer[i].boneOffset = boneOffsets[i];
			instanceDataBuffer[i].ditherRate = pDitherRates ? (*pDitherRates)[i] : 0.0f;
		}

		// per-instance頂点バッファへ転送(こちらも容量が足りていれば作り直さない)
		UINT neededBytes = sizeof(InstancedVertexData) * instanceCount;
		if (instanceCount > m_instanceVertexBufferCapacity)
		{
			m_instanceVertexBufferCapacity = instanceCount;

			D3D11_SUBRESOURCE_DATA srd = { instanceDataBuffer.data(), 0, 0 };
			m_instanceVertexBuffer.Create(D3D11_BIND_VERTEX_BUFFER, sizeof(InstancedVertexData) * m_instanceVertexBufferCapacity, D3D11_USAGE_DYNAMIC, &srd);
		}
		else
		{
			m_instanceVertexBuffer.WriteData(instanceDataBuffer.data(), neededBytes);
		}

		pMesh->SetToDeviceInstanced(m_instanceVertexBuffer.GetAddress(), sizeof(InstancedVertexData));

		for (UINT subi = 0; subi < pMesh->GetSubsets().size(); subi++)
		{
			if (pMesh->GetSubsets()[subi].FaceCount == 0) { continue; }

			const KdMaterial& material = data->GetMaterials()[pMesh->GetSubsets()[subi].MaterialNo];
			WriteMaterial(material, colRate, emissive);

			// N体まとめて1回のDrawコール
			pMesh->DrawSubsetInstanced(subi, instanceCount);
		}
	}

	if (m_dirtyCBObj) { ResetCBObject(); }
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// KdShaderManagerの初期化時に呼び出される
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// シェーダー本体の生成
// シェーダーで利用する定数バッファの生成
// 影用の光からの深度情報テクスチャを生成
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
bool KdStandardShader::Init()
{
	//-------------------------------------
	// 頂点シェーダ(スキンメッシュ対応)
	//-------------------------------------
	{
		// コンパイル済みのシェーダーヘッダーファイルをインクルード
#include "KdStandardShader_VS_Lit.shaderInc"

		// 頂点シェーダー作成
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS_Lit))) {
			assert(0 && "頂点シェーダー作成失敗");
			Release();
			return false;
		}

		// １頂点の詳細な情報
		std::vector<D3D11_INPUT_ELEMENT_DESC> layoutInstanced = {
			{ "POSITION",	0, DXGI_FORMAT_R32G32B32_FLOAT,	0,  0, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "TEXCOORD",	0, DXGI_FORMAT_R32G32_FLOAT,		0, 12, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "COLOR",		0, DXGI_FORMAT_R8G8B8A8_UNORM,		0, 20, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "NORMAL",		0, DXGI_FORMAT_R32G32B32_FLOAT,		0, 24, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "TANGENT",	0, DXGI_FORMAT_R32G32B32_FLOAT,		0, 36, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "SKININDEX",	0, DXGI_FORMAT_R16G16B16A16_UINT,	0, 48, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "SKINWEIGHT",	0, DXGI_FORMAT_R32G32B32A32_FLOAT,	0, 56, D3D11_INPUT_PER_VERTEX_DATA,   0 }
		};

		// 頂点入力レイアウト作成
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateInputLayout(
			&layoutInstanced[0],			// 入力エレメント先頭アドレス
			(UINT)layoutInstanced.size(),	// 入力エレメント数
			&compiledBuffer[0],				// 頂点バッファのバイナリデータ
			sizeof(compiledBuffer),			// 上記のバッファサイズ
			&m_inputLayout))
			) {
			assert(0 && "CreateInputLayout失敗");
			Release();
			return false;
		}
	}

	//-------------------------------------
	// インスタンシング描画
	// -----
	// 動的モデル
	//-------------------------------------
	{
#include "KdStandardShader_VS_Lit_Instanced.shaderInc"

		// 頂点シェーダーを作成
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS_LitInstanced))) {
			assert(0 && "頂点シェーダー作成失敗(インスタンシング用)");
			Release();
			return false;
		}

		// 配列分の詳細な情報
		std::vector<D3D11_INPUT_ELEMENT_DESC> layoutInstancedBatch = {
			// ----- Slot 0：頂点ごとのデータ(モデル形状。全インスタンス共通) -----
			{ "POSITION",   0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "TEXCOORD",   0, DXGI_FORMAT_R32G32_FLOAT,       0, 12, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "COLOR",      0, DXGI_FORMAT_R8G8B8A8_UNORM,     0, 20, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "NORMAL",     0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 24, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "TANGENT",    0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 36, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "SKININDEX",  0, DXGI_FORMAT_R16G16B16A16_UINT,  0, 48, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "SKINWEIGHT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 56, D3D11_INPUT_PER_VERTEX_DATA,   0 },

			// ----- Slot 1：インスタンスごとのデータ(敵の数だけ存在) -----
			// 4x4行列は1つのセマンティックで渡せないため、WORLD0～WORLD3の4つのfloat4に分割する
			// (InstancedVertexData::mWorld の 0/16/32/48byte目にそれぞれ対応)
			{ "WORLD",      0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1,  0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "WORLD",      1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "WORLD",      2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "WORLD",      3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			// InstancedVertexData::boneOffset (64byte目)
			{ "BONEOFFSET", 0, DXGI_FORMAT_R32_UINT,           1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "DITHERRATE", 0, DXGI_FORMAT_R32_FLOAT,		   1, 68, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		};

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateInputLayout(
			&layoutInstancedBatch[0],
			(UINT)layoutInstancedBatch.size(),
			&compiledBuffer[0],
			sizeof(compiledBuffer),
			&m_inputLayoutInstanced))
			) {
			assert(0 && "CreateInputLayout失敗(インスタンシング用)");
			Release();
			return false;
		}
	}

	//-------------------------------------
	// インスタンシング描画
	// -----
	// 静的モデル
	//-------------------------------------
	{
#include "KdStandardShader_VS_Lit_MDInstanced.shaderInc"

		// 頂点シェーダーを作成
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS_LitMDInstanced))) {
			assert(0 && "頂点シェーダー作成失敗(インスタンシング用)");
			Release();
			return false;
		}

		// 配列分の詳細な情報
		std::vector<D3D11_INPUT_ELEMENT_DESC> layoutInstancedBatch = {
			// ----- Slot 0：頂点ごとのデータ(モデル形状。全インスタンス共通) -----
			{ "POSITION",   0, DXGI_FORMAT_R32G32B32_FLOAT,    0,  0, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "TEXCOORD",   0, DXGI_FORMAT_R32G32_FLOAT,       0, 12, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "COLOR",      0, DXGI_FORMAT_R8G8B8A8_UNORM,     0, 20, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "NORMAL",     0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 24, D3D11_INPUT_PER_VERTEX_DATA,   0 },
			{ "TANGENT",    0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 36, D3D11_INPUT_PER_VERTEX_DATA,   0 },

			// ----- Slot 1：インスタンスごとのデータ(敵の数だけ存在) -----
			// 4x4行列は1つのセマンティックで渡せないため、WORLD0～WORLD3の4つのfloat4に分割する
			// (InstancedVertexData::mWorld の 0/16/32/48byte目にそれぞれ対応)
			{ "WORLD",      0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1,  0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "WORLD",      1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "WORLD",      2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "WORLD",      3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
			{ "DITHERRATE", 0, DXGI_FORMAT_R32_FLOAT,          1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
		};

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateInputLayout(
			&layoutInstancedBatch[0],
			(UINT)layoutInstancedBatch.size(),
			&compiledBuffer[0],
			sizeof(compiledBuffer),
			&m_inputLayoutInstancedStatic))
			) {
			assert(0 && "CreateInputLayout失敗(インスタンシング用)");
			Release();
			return false;
		}
	}

	//-------------------------------------
	// インスタンシング描画（影）
	// -----
	// 動的モデル用：キャラクター
	//-------------------------------------
	{
#include "KdStandardShader_VS_GenDepthMapFromLight_Instanced.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS_GenDepthFromLightInstanced)))
		{
			assert(0 && "頂点シェーダー作成失敗(影・インスタンシング用)");
			Release();
			return false;
		}
	}

	//-------------------------------------
	// インスタンシング描画（影）
	// -----
	// 静的モデル用：建物
	//-------------------------------------
	{
#include "KdStandardShader_VS_GenDepthMapFromLight_MDInstanced.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS_GenDepthFromLightMDInstanced)))
		{
			assert(0 && "頂点シェーダー作成失敗(影・インスタンシング用)");
			Release();
			return false;
		}
	}

	{
#include "KdStandardShader_VS_GenDepthMapFromLight.shaderInc"

		// 頂点シェーダー作成
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS_GenDepthFromLight))) {
			assert(0 && "頂点シェーダー作成失敗");
			Release();
			return false;
		}
	}

	{
#include "KdStandardShader_VS_UnLit.shaderInc"

		// 頂点シェーダー作成
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS_UnLit))) {
			assert(0 && "頂点シェーダー作成失敗");
			Release();
			return false;
		}
	}

	//-------------------------------------
	// ピクセルシェーダ
	//-------------------------------------
	{
#include "KdStandardShader_PS_Lit.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreatePixelShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_PS_Lit))) {
			assert(0 && "ピクセルシェーダー作成失敗");
			Release();
			return false;
		}
	}

	{
#include "KdStandardShader_PS_GenDepthMapFromLight.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreatePixelShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_PS_GenDepthFromLight))) {
			assert(0 && "ピクセルシェーダー作成失敗");
			Release();
			return false;
		}
	} 
	
	{
#include "KdStandardShader_PS_UnLit.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreatePixelShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_PS_UnLit))) {
			assert(0 && "ピクセルシェーダー作成失敗");
			Release();
			return false;
		}
	}
	//-------------------------------------
	// 定数バッファ作成
	//-------------------------------------
	m_cb0_Obj.Create();
	m_cb1_Mesh.Create();
	m_cb2_Material.Create();
	m_cb3_Bone.Create();

	//std::shared_ptr<KdTexture> ds = std::make_shared<KdTexture>();
	//ds->CreateDepthStencil(1024, 1024);
	//D3D11_VIEWPORT vp = {
	//	0.0f, 0.0f,
	//	static_cast<float>(ds->GetWidth()),
	//	static_cast<float>(ds->GetHeight()),
	//	0.0f, 1.0f };

	m_depthMapFromLightRTPack.CreateRenderTarget(kShadowMapSize, kShadowMapSize, true, DXGI_FORMAT_R32_FLOAT);
	m_depthMapFromLightRTPack.ClearTexture(kRedColor);

	SetDissolveTexture(*KdAssets::Instance().m_textures.GetData("Asset/Textures/System/WhiteNoise.png"));


	return true;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// シェーダー本体の解放
// 利用していたコンスタントバッファの解放
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::Release()
{
	if (ID3D11DeviceContext* pDevCon = KdDirect3D::Instance().WorkDevContext())
	{
		ID3D11Buffer* pNullBuffer = nullptr;
		UINT nullStride = 0, nullOffset = 0;
		pDevCon->IASetVertexBuffers(1, 1, &pNullBuffer, &nullStride, &nullOffset);

		ID3D11ShaderResourceView* pNullSRV = nullptr;
		pDevCon->VSSetShaderResources(0, 1, &pNullSRV);
	}

	KdSafeRelease(m_VS_Lit);
	KdSafeRelease(m_VS_GenDepthFromLight);
	KdSafeRelease(m_VS_UnLit);
	KdSafeRelease(m_VS_LitInstanced);
	KdSafeRelease(m_VS_GenDepthFromLightInstanced);
	KdSafeRelease(m_VS_LitMDInstanced);
	KdSafeRelease(m_VS_GenDepthFromLightMDInstanced);

	KdSafeRelease(m_inputLayout);
	KdSafeRelease(m_inputLayoutInstanced);
	KdSafeRelease(m_inputLayoutInstancedStatic);
	
	KdSafeRelease(m_PS_Lit);
	KdSafeRelease(m_PS_GenDepthFromLight);
	KdSafeRelease(m_PS_UnLit);

	m_cb0_Obj.Release();
	m_cb1_Mesh.Release();
	m_cb2_Material.Release();
	// スキンメッシュ対応
	m_cb3_Bone.Release();

	m_instanceVertexBufferStatic.Release();
	m_instanceVertexBuffer.Release();
	m_instancedBonesBuffer.Release();

	m_depthMapFromLightRTPack.m_RTTexture = nullptr;
	m_depthMapFromLightRTPack.m_ZBuffer = nullptr;

	m_depthMapFromLightRTChanger.Release();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 描画用マテリアル情報の転送
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// それぞれのマテリアルの影響倍率値とテクスチャを設定
// BaseColor：基本色 / Emissive：自己発光色 / Metalic：金属性(テカテカ) / Roughness：粗さ(材質の色の反映度)
// テクスチャは法線マップ以外は未設定なら白1ピクセルのシステムテクスチャを指定
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::WriteMaterial(const KdMaterial& material, const Math::Vector4& colRate, const Math::Vector3& emiRate)
{
	//-----------------------
	// マテリアル情報を定数バッファへ書き込む
	//-----------------------
	m_cb2_Material.Work().BaseColor = material.m_baseColorRate * colRate;
	m_cb2_Material.Work().Emissive = material.m_emissiveRate * emiRate;
	m_cb2_Material.Work().Metallic = material.m_metallicRate;
	m_cb2_Material.Work().Roughness = material.m_roughnessRate;
	int alphaModeEnum = 2; // デフォルトBLEND
	if (material.m_alphaMode == "OPAQUE") alphaModeEnum = 0;
	else if (material.m_alphaMode == "MASK") alphaModeEnum = 1;

	m_cb2_Material.Work().AlphaCutoff = material.m_alphaCutoff;
	m_cb2_Material.Work().IsMask = alphaModeEnum;
	m_cb2_Material.Write();

	// アルファモードに応じて深度書き込みを切り替え
	KdShaderManager::Instance().ChangeDepthStencilState(
		material.m_alphaMode == "BLEND" ? KdDepthStencilState::ZWriteDisable : KdDepthStencilState::ZEnable);

	// 両面表示の切り替え
	KdShaderManager::Instance().ChangeRasterizerState(
		material.m_doubleSided ? KdRasterizerState::CullNone : KdRasterizerState::CullBack);

	//-----------------------
	// テクスチャセット
	//-----------------------
	ID3D11ShaderResourceView* srvs[4];

	srvs[0] = material.m_baseColorTex ? material.m_baseColorTex->WorkSRView() : KdDirect3D::Instance().GetWhiteTex()->WorkSRView();
	srvs[1] = material.m_metallicRoughnessTex ? material.m_metallicRoughnessTex->WorkSRView() : KdDirect3D::Instance().GetWhiteTex()->WorkSRView();
	srvs[2] = material.m_emissiveTex ? material.m_emissiveTex->WorkSRView() : KdDirect3D::Instance().GetWhiteTex()->WorkSRView();
	srvs[3] = material.m_normalTex ? material.m_normalTex->WorkSRView() : KdDirect3D::Instance().GetNormalTex()->WorkSRView();

	// セット
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(0, _countof(srvs), srvs);

	KdShaderManager::Instance().UndoBlendState();
	KdShaderManager::Instance().UndoRasterizerState();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// ポリゴンがどの方向に向いていても光の影響を正面からに受けるように頂点の法線を変換
// 2Dキャラクタを描画する時などは必要
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::ConvertNormalsFor2D(std::vector<KdPolygon::Vertex>& target, const Math::Matrix& mWorld)
{
	// 平行光の向き
	const Math::Vector3& dirLight_Dir = KdShaderManager::Instance().GetLightCB().DirLight_Dir;

	// どの角度を向いていても表面は常に光の方向を向いている状態：横向きの板ポリが暗くならない対策
	Math::Vector3 normal = Math::Vector3::TransformNormal(-dirLight_Dir, mWorld.Invert());
	Math::Vector3 tangent = (normal != Math::Vector3::Up) ?
		normal.Cross(Math::Vector3::Up) : normal.Cross(Math::Vector3::Right);

	for (size_t i = 0; i < target.size(); ++i)
	{
		target[i].normal = normal;
		target[i].tangent = tangent;
	}
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// オブジェクト定数バッファを初期状態に戻す
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdStandardShader::ResetCBObject()
{
	m_cb0_Obj.Work() = cbObject();

	m_cb0_Obj.Write();

	m_dirtyCBObj = false;
}
