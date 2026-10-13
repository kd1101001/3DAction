#pragma once

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 視錐台カリング
// ----- ----- ----- ----- ----- ----- ----- ----- ----- -----
// 現在シェーダーに設定されているカメラの視錐台を作り、
// 「球・ボックス・モデルが画面に少しでもかかっているか」を判定する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
class FrustumCuller
{
public:

	static FrustumCuller& Instance()
	{
		static FrustumCuller instance;
		return instance;
	}

	// 毎フレーム、描画の最初に1回呼ぶ(カメラがシェーダーに設定された後)
	void Update();

	// 形状が視錐台に少しでもかかっているか(完全に内側も true)
	bool IsVisible(const DirectX::BoundingSphere& _sphere) const;
	bool IsVisible(const DirectX::BoundingBox& _box) const;
	bool IsVisible(const DirectX::BoundingOrientedBox& _obb) const;

	// モデルをワールド行列に置いたとき、視錐台に少しでもかかっているか(球で判定)
	// 動くキャラクター向け。バウンディングは初回だけ計算してキャッシュする
	// ・_mWorld  … モデルを置くワールド行列(拡大率も考慮する)
	// ・_margin  … 球の半径に掛ける余裕(アニメーションで伸びる分など)
	// ・戻り値   … バウンディングが取れないモデルは true(安全側)
	bool IsModelVisible(const std::shared_ptr<KdModelData>& _spModelData, const Math::Matrix& _mWorld, float _margin = 1.0f);

	// モデルをワールド行列に置いたとき、視錐台に少しでもかかっているか(OBBで判定)
	// 動かない建物など向け。回転や細長い形にも密着する
	bool IsModelVisibleOBB(const std::shared_ptr<KdModelData>& _spModelData, const Math::Matrix& _mWorld);

	// 影の範囲(ライトから見た箱)に少しでもかかっているか
	bool IsShadowVisible(const DirectX::BoundingSphere& sphere) const;

	// モデルを置いたとき、影の範囲に少しでもかかっているか(球で判定。動くキャラクター向け)
	bool IsModelShadowVisible(const std::shared_ptr<KdModelData>& spModelData, const Math::Matrix& mWorld, float margin = 1.0f);

	// モデルを置いたとき、影の範囲に少しでもかかっているか(OBBで判定。動かない建物向け)
	bool IsModelShadowVisibleOBB(const std::shared_ptr<KdModelData>& spModelData, const Math::Matrix& mWorld);

	// モデル全体(描画メッシュ全て)を包むAABBを、モデル空間で計算する
	static bool CalcModelBoundingBox(const std::shared_ptr<KdModelData>& _spModelData, DirectX::BoundingBox& _outBox);

private:

	FrustumCuller() {}

	// モデルごとのバウンディング(モデル空間)
	struct ModelBounds
	{
		DirectX::BoundingBox		m_box;
		DirectX::BoundingSphere		m_sphere;
		std::weak_ptr<KdModelData>	m_wpModel;			// 同じアドレスに別のモデルが来た時の見分け用
		bool						m_isValid = false;
	};

	// バウンディングの取得(初回だけ計算してキャッシュする)
	const ModelBounds& GetModelBounds(const std::shared_ptr<KdModelData>& _spModelData);

	// ワールド空間での視錐台
	DirectX::BoundingFrustum m_frustum;

	// Updateが呼ばれて視錐台が作られているか
	bool m_isValid = false;

	std::unordered_map<KdModelData*, ModelBounds> m_modelBoundsCache;

	// モデルをワールドに置いた時の球を作る(バウンディングが取れなければ false)
	bool CalcWorldSphere(const std::shared_ptr<KdModelData>& spModelData, const Math::Matrix& mWorld, float margin, DirectX::BoundingSphere& outSphere);

	// 影の範囲：ライトのVP行列(GPUが影の描画に使っているものと同じ)
	Math::Matrix m_shadowVP;

	// ワールド1mがNDC上で何に相当するか(正射影なので場所によらず一定)
	float m_shadowScaleX = 1.0f;
	float m_shadowScaleY = 1.0f;

	// 影の範囲が使える状態か
	bool m_isShadowValid = false;
};