#pragma once
//============================================================
//
// 基本シェーダー
//
//============================================================
class KdStandardShader
{
public:
	// スキンメッシュ対応
	static const int maxBoneBufferSize = 300;

	// シャドウマップの解像度
	static constexpr int kShadowMapSize = 2048;

	// インスタンシングのバッチ上限数
	static constexpr int kMaxInstancedBatch = 8;

	// 定数バッファ(オブジェクト単位更新)
	struct cbObject
	{
		// UV操作
		Math::Vector2	UVOffset = { 0.0f, 0.0f };
		Math::Vector2	UVTiling = { 1.0f, 1.0f };

		// フォグ有効
		int				FogEnable = 1;

		// エミッシブのみの描画
		int				OnlyEmissie = 0;

		// スキンメッシュオブジェクトかどうか(スキンメッシュ対応)
		int				IsSkinMeshObj = 0;

		// ディゾルブ関連
		float			DissolveThreshold = 0.0f;	// 0 ～ 1
		float			DissolveEdgeRange = 0.03f;	// 0 ～ 1

		Math::Vector3	DissolveEmissive = { 0.0f, 1.0f, 1.0f };

		// リムライト関連
		int				RimEnable = 0;					// 有効フラグ
		Math::Vector3	RimColor = { 1.0f,1.0f,1.0f };	// 縁取りの色
		float			RimPower = 2.0f;				// 輪郭の鋭さ
		float			RimIntensity = 1.0f;			// 強さ
		float			_blank[2] = {};
	};

	// 定数バッファ(メッシュ単位更新)
	struct cbMesh
	{
		Math::Matrix	mW;
	};

	// 定数バッファ(マテリアル単位更新)
	struct cbMaterial
	{
		Math::Vector4	BaseColor = { 1.0f, 1.0f, 1.0f, 1.0f };

		Math::Vector3	Emissive = { 1.0f, 1.0f, 1.0f };
		float			Metallic = 0.0f;

		float			Roughness = 1.0f;
		float			AlphaCutoff = 0.5f;
		int				IsMask = 0;
		float			_blank = 0.0f;
	};

	// 定数バッファ(ボーン単位更新：スキンメッシュ対応)
	struct cbBone {
		Math::Matrix mBones[300];
	};

	//================================================
	// 設定・取得
	//================================================

	// UVタイリング設定
	void SetUVTiling(const Math::Vector2& tiling)
	{
		m_cb0_Obj.Work().UVTiling = tiling;

		m_dirtyCBObj = true;
	}

	// UVオフセット設定
	void SetUVOffset(const Math::Vector2& offset)
	{
		m_cb0_Obj.Work().UVOffset = offset;

		m_dirtyCBObj = true;
	}

	// フォグ有効/無効
	void SetFogEnable(bool enable)
	{
		m_cb0_Obj.Work().FogEnable = enable;

		m_dirtyCBObj = true;
	}

	// ディゾルブ設定
	void SetDissolve(float threshold, const float* range = nullptr, const Math::Vector3* edgeColor = nullptr)
	{
		auto& cbObj = m_cb0_Obj.Work();

		cbObj.DissolveThreshold = threshold;

		if (range)
		{
			cbObj.DissolveEdgeRange = *range;
		}

		if (edgeColor)
		{
			cbObj.DissolveEmissive = *edgeColor;
		}

		m_dirtyCBObj = true;
	}

	void SetRimLightEnable(bool enable)
	{
		auto& cbObj = m_cb0_Obj.Work();

		cbObj.RimEnable = enable;

		m_dirtyCBObj = true;
	}

	void SetRimLight(const Math::Vector3& color, float power = 2.0f, float intensity = 1.0f)
	{
		auto& cbObj = m_cb0_Obj.Work();

		cbObj.RimColor = color;
		cbObj.RimPower = power;
		cbObj.RimIntensity = intensity;

		m_dirtyCBObj = true;
	}

	// ディゾルブテクスチャ設定
	void SetDissolveTexture(KdTexture& dissolveMask)
	{
		KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(11, 1, dissolveMask.WorkSRViewAddress());
	}

	// デフォルトディゾルブテクスチャ設定
	void SetDefaultDissolveTexture(std::shared_ptr<KdTexture>& spDissolveMask)
	{
		if (!spDissolveMask) { return; }

		m_dissolveTex = spDissolveMask;

		SetDissolveTexture(*spDissolveMask);
	}

	// デフォルトのディゾルブテクスチャに戻す
	void ResetDissolveTexture()
	{
		if (!m_dissolveTex) { return; }

		SetDissolveTexture(*m_dissolveTex);
	}

	//================================================
	// 各定数バッファの取得
	//================================================
	const cbObject& GetObjectCB() const { return m_cb0_Obj.Get(); }

	const cbMesh& MeshCB() const { return m_cb1_Mesh.Get(); }

	const cbMaterial& WorkMaterialCB() const { return m_cb2_Material.Get(); }

	// スキンメッシュ対応
	const cbBone& WorkBoneCB() const { return m_cb3_Bone.Get(); }

	//================================================
	// 描画準備
	//================================================
	// 陰影をつけるオブジェクト等を描画する前後に行う
	void BeginLit();
	void EndLit();

	// 陰影をつけないオブジェクト等を描画する前後に行う
	void BeginUnLit();
	void EndUnLit();

	// 最も初めに行う、光を遮るオブジェクトを描画する前後に行う
	void BeginGenerateDepthMapFromLight();
	void EndGenerateDepthMapFromLight();

	// インスタンシング描画の開始処理
	// BeginLit()のインスタンシング版。専用の頂点シェーダー・入力レイアウトに切り替える
	void BeginLitInstanced();

	// インスタンシング描画の終了処理
	// VSにバインドしたボーン用StructuredBufferの解除などを行う
	void EndLitInstanced();

	// インスタンシング描画：静的
	void BeginLitMDInstanced();		// 描画開始処理
	void EndLitMDInstanced();		// 描画終了処理

	// 影のインスタンシング描画：動的
	void BeginGenerateDepthMapFromLightInstanced();
	void EndGenerateDepthMapFromLightInstanced();

	// 影のインスタンシング描画：静的
	void BeginGenerateDepthMapFromLightMDInstanced();
	void EndGenerateDepthMapFromLightMDInstanced();

	//================================================
	// 描画関数
	//================================================
	// メッシュ描画
	void DrawMesh(const KdMesh* mesh, const Math::Matrix& mWorld, const std::vector<KdMaterial>& materials,
		const Math::Vector4& col, const Math::Vector3& emissive);

	// モデルデータ描画：アニメーションに非対応
	void DrawModel(const KdModelData& rModel, const Math::Matrix& mWorld = Math::Matrix::Identity, 
		const Math::Color& colRate = kWhiteColor, const Math::Vector3& emissive = Math::Vector3::Zero);

	// モデルワーク描画：アニメーションに対応
	void DrawModel(KdModelWork& rModel, const Math::Matrix& mWorld = Math::Matrix::Identity,
		const Math::Color& colRate = kWhiteColor, const Math::Vector3& emissive = Math::Vector3::Zero);

	// 任意の頂点群からなるポリゴン描画
	void DrawPolygon(const KdPolygon& poly, const Math::Matrix& mWorld = Math::Matrix::Identity,
		const Math::Color& colRate = kWhiteColor, const Math::Vector3& emissive = Math::Vector3::Zero);

	// 任意の頂点群からなるポリゴンライン描画
	void DrawVertices(const std::vector<KdPolygon::Vertex>& vertices, const Math::Matrix& mWorld = Math::Matrix::Identity,
		const Math::Color& colRate = kWhiteColor);

	// 同一モデルを複数体まとめて描画する
	//
	// ・instanceModels  … 描画するモデルデータ
	// ・instanceWorlds  … 敵1体ごとのワールド行列(何体出すか＝この配列のサイズ)
	// ・colRate / emissive … 通常のDrawModelと同じ、色補正パラメータ
	void DrawStaticModelInstanced(
		const std::shared_ptr<KdModelData>& modelData,
		const std::vector<Math::Matrix>& instanceWorlds,
		const Math::Color& colRate = kWhiteColor,
		const Math::Vector3& emissive = Math::Vector3::Zero,
		const std::vector<float>* pDitherRates = nullptr,
		UINT maxDrawCount = UINT_MAX);

	// 同一モデルを複数体まとめて描画する(描画に使うモデルデータを指定する版)
	//
	// ・spMeshData      … メッシュ・マテリアル・逆バインド行列に使うモデルデータ(LOD用)
	// ・instanceModels  … 敵ごとのモデルワーク(ポーズだけをここから取る)
	//                      ※ノードの数と並びが、spMeshDataと同じである必要がある
	void DrawSkinModelInstanced(
		const std::shared_ptr<KdModelData>& spMeshData,
		const std::vector<std::shared_ptr<KdModelWork>>& instanceModels,
		const std::vector<Math::Matrix>& instanceWorlds,
		UINT batchIndex,
		const Math::Color& colRate = kWhiteColor,
		const Math::Vector3& emissive = Math::Vector3::Zero,
		const std::vector<float>* pDitherRates = nullptr,
		UINT maxDrawCount = UINT_MAX);

	// ボーン計算と転送の関数
	// 描画の前に、バッチごとに呼ぶ
	void PrepareInstancedBones(
		const std::shared_ptr<KdModelData>& data,
		const std::vector<std::shared_ptr<KdModelWork>>& instanceModels,
		UINT batchIndex);

	//================================================
	// 初期化・解放
	//================================================

	// 初期化
	bool Init();
	// 解放
	void Release();

	~KdStandardShader()
	{
		Release();
	}

	std::shared_ptr<KdTexture>& GetDepthTex() { return m_depthMapFromLightRTPack.m_RTTexture; }

private:

	// マテリアルのセット
	void WriteMaterial(const KdMaterial& material, const Math::Vector4& colRate, const Math::Vector3& emiRate);

	// ポリゴンの法線情報を2Dように書き換える
	void ConvertNormalsFor2D(std::vector<KdPolygon::Vertex>& target, const Math::Matrix& mWorld);

	// 定数バッファを初期状態に戻す
	void ResetCBObject();

	// スキンメッシュ有効かどうか(スキンメッシュ対応)
	void SetIsSkinMeshObj(bool isSkinMEshObj)
	{
		if (m_cb0_Obj.Work().IsSkinMeshObj != (int)isSkinMEshObj)
		{
			m_cb0_Obj.Work().IsSkinMeshObj = isSkinMEshObj;
			m_dirtyCBObj = true;
		}
	}

	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
	// Lit：陰影をつけるオブジェクトの描画用（不透明な物体やキャラクタの板ポリなど
	// 平行光・点光源などの影響を受け角度によって色を変化させるオブジェクトを描画するシェーダー
	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// UnLit：陰影のつかないオブジェクトの描画用（エフェクトや透明な物体など
	// 光の計算を行わずマテリアルの色をそのまま出力するシェーダー
	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// GenDepthFromLight：光から見たオブジェクトの距離を赤で出力用
	// Litシェーダーで影の描画を行うために必要な情報テクスチャを作成するシェーダー
	// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////

	// 頂点シェーダー
	ID3D11VertexShader* m_VS_Lit = nullptr;					// 陰影あり
	ID3D11VertexShader* m_VS_UnLit = nullptr;				// 陰影なし
	ID3D11VertexShader* m_VS_GenDepthFromLight = nullptr;	// 光からの深度

	// =============================
	// インスタンシング
	// =============================
	// 動的
	ID3D11VertexShader* m_VS_LitInstanced = nullptr;
	ID3D11VertexShader* m_VS_GenDepthFromLightInstanced = nullptr;

	// 静的
	ID3D11VertexShader* m_VS_LitMDInstanced = nullptr;
	ID3D11VertexShader* m_VS_GenDepthFromLightMDInstanced = nullptr;

	// 頂点入力レイアウト
	ID3D11InputLayout* m_inputLayout = nullptr;
	// インスタンシング専用の入力レイアウト
	//        (per-instance要素であるWORLD・BONEOFFSETが追加されているため専用に用意する)
	ID3D11InputLayout* m_inputLayoutInstanced = nullptr;

	// インスタンシングレイアウト：静的
	ID3D11InputLayout* m_inputLayoutInstancedStatic = nullptr;
	
	// ピクセルシェーダー
	ID3D11PixelShader* m_PS_Lit = nullptr;					// 陰影あり
	ID3D11PixelShader* m_PS_UnLit = nullptr;				// 陰影なし
	ID3D11PixelShader* m_PS_GenDepthFromLight = nullptr;	// 光からの深度

	// テクスチャ
	std::shared_ptr<KdTexture>	m_dissolveTex = nullptr;	// ディゾルブで使用するデフォルトテクスチャ

	// 定数バッファ
	KdConstantBuffer<cbObject>		m_cb0_Obj;				// オブジェクト単位で更新
	KdConstantBuffer<cbMesh>		m_cb1_Mesh;				// メッシュ毎に更新
	KdConstantBuffer<cbMaterial>	m_cb2_Material;			// マテリアル毎に更新
	KdConstantBuffer<cbBone>		m_cb3_Bone;				// ボーン事に更新(スキンメッシュ対応「)

	KdRenderTargetPack	m_depthMapFromLightRTPack;
	KdRenderTargetChanger m_depthMapFromLightRTChanger;

	// インスタンスごとのワールド行列・ボーンオフセットを転送するための頂点バッファ
	//        (毎フレーム内容を書き換えて使い回すため、メンバとして保持する)
	KdBuffer			m_instanceVertexBuffer;

	// 静的インスタンス毎のデータを転送するための頂点バッファ
	KdBuffer			m_instanceVertexBufferStatic;

	// 静的バッファの要素数
	UINT				m_instanceVertexBufferStaticCapacity = 0;

	// 上記の動的バッファが現在何要素分の大きさで作られているか
	//        (次フレームで必要な要素数がこれ以下なら、バッファを作り直さずWriteDataだけで済ませる)
	UINT				m_instanceVertexBufferCapacity = 0;

	bool		m_dirtyCBObj = false;						// 定数バッファのオブジェクトに変更があったかどうか

	
	// インスタンシング描画でのデータバッファ
	std::vector<InstancedVertexData>		m_instanceDataBuffer;			// 動的
	std::vector<InstancedVertexDataStatic>	m_instanceDataStaticBuffer;		// 静的

	struct BoneData
	{
		std::vector<Math::Matrix>				m_allBoneMatrices;					// インスタンシング描画での行列配列
		std::vector<UINT>						m_boneOffsets;						// 各インスタンスのボーン開始位置(要素数単位)
		KdBuffer								m_instancedBonesBuffer;				// 全インスタンス分のボーン行列を転送するための構造化バッファ
		UINT									m_instancedBonesBufferCapacity = 0;	// ボーンの容量
	};
	std::array<BoneData, kMaxInstancedBatch> m_boneDatas;
};
