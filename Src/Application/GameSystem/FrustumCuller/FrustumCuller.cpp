#include "FrustumCuller.h"

void FrustumCuller::Update()
{
	const auto& cb = KdShaderManager::Instance().GetCameraCB();

	// ① 射影行列から、カメラ空間での視錐台を作る
	DirectX::BoundingFrustum::CreateFromMatrix(m_frustum, cb.mProj);

	// ② カメラのワールド行列(= ビュー行列の逆行列)でワールド空間へ移す
	Math::Matrix mCam = cb.mView.Invert();
	m_frustum.Transform(m_frustum, mCam);

	// 影の範囲：ライトのVP行列を保存する
	m_shadowVP = KdShaderManager::Instance().GetLightCB().DirLight_mVP;

	// 正射影なので、ワールド1mがNDC上で何に相当するかは一定
	m_shadowScaleX = Math::Vector3(m_shadowVP._11, m_shadowVP._21, m_shadowVP._31).Length();
	m_shadowScaleY = Math::Vector3(m_shadowVP._12, m_shadowVP._22, m_shadowVP._32).Length();

	m_isShadowValid = (m_shadowScaleX > 0.0f && m_shadowScaleY > 0.0f && m_shadowVP != Math::Matrix::Identity);

	m_isValid = true;
}

bool FrustumCuller::IsVisible(const DirectX::BoundingSphere& _sphere) const
{
	// 視錐台が未作成なら、安全側(描画する)に倒す
	if (!m_isValid) { return true; }

	return m_frustum.Intersects(_sphere);
}

bool FrustumCuller::IsVisible(const DirectX::BoundingBox& _box) const
{
	if (!m_isValid) { return true; }

	return m_frustum.Intersects(_box);
}

bool FrustumCuller::IsVisible(const DirectX::BoundingOrientedBox& _obb) const
{
	if (!m_isValid) { return true; }

	return m_frustum.Intersects(_obb);
}

bool FrustumCuller::IsModelVisible(const std::shared_ptr<KdModelData>& _spModelData, const Math::Matrix& _mWorld, float _margin)
{
	if (!m_isValid) { return true; }

	DirectX::BoundingSphere _worldSphere;
	if (!CalcWorldSphere(_spModelData, _mWorld, _margin, _worldSphere)) { return true; }

	return m_frustum.Intersects(_worldSphere);
}

bool FrustumCuller::IsModelVisibleOBB(const std::shared_ptr<KdModelData>& _spModelData, const Math::Matrix& _mWorld)
{
	if (!m_isValid || !_spModelData) { return true; }

	const ModelBounds& bounds = GetModelBounds(_spModelData);
	if (!bounds.m_isValid) { return true; }

	// モデル空間のAABBを、回転する箱(OBB)としてワールド空間へ移す
	DirectX::BoundingOrientedBox obb;
	DirectX::BoundingOrientedBox::CreateFromBoundingBox(obb, bounds.m_box);
	obb.Transform(obb, _mWorld);

	return m_frustum.Intersects(obb);
}

bool FrustumCuller::IsShadowVisible(const DirectX::BoundingSphere& sphere) const
{
	if (!m_isShadowValid) { return true; }

	// 球の中心を、ライトから見たNDC(x,yが-1〜1なら影の範囲内)へ移す
	Math::Vector3 _ndc = Math::Vector3::Transform(Math::Vector3(sphere.Center), m_shadowVP);

	// 球の半径も、NDC上での大きさに換算する
	float _rx = sphere.Radius * m_shadowScaleX;
	float _ry = sphere.Radius * m_shadowScaleY;

	// x,y が範囲(-1〜1)から完全にはみ出していれば、影の範囲の外
	// (奥行きzは判定しない：GPUに任せて安全側に倒す)
	if (_ndc.x + _rx < -1.0f || _ndc.x - _rx > 1.0f) { return false; }
	if (_ndc.y + _ry < -1.0f || _ndc.y - _ry > 1.0f) { return false; }

	return true;
}

bool FrustumCuller::IsModelShadowVisible(const std::shared_ptr<KdModelData>& spModelData, const Math::Matrix& mWorld, float margin)
{
	if (!m_isShadowValid) { return true; }

	DirectX::BoundingSphere _worldSphere;
	if (!CalcWorldSphere(spModelData, mWorld, margin, _worldSphere)) { return true; }

	return IsShadowVisible(_worldSphere);
}

bool FrustumCuller::IsModelShadowVisibleOBB(const std::shared_ptr<KdModelData>& spModelData, const Math::Matrix& mWorld)
{
	if (!m_isShadowValid || !spModelData) { return true; }

	const ModelBounds& _bounds = GetModelBounds(spModelData);
	if (!_bounds.m_isValid) { return true; }

	// モデル空間のAABBを、ワールド空間のOBBへ
	DirectX::BoundingOrientedBox _obb;
	DirectX::BoundingOrientedBox::CreateFromBoundingBox(_obb, _bounds.m_box);
	_obb.Transform(_obb, mWorld);

	DirectX::XMFLOAT3 _corners[DirectX::BoundingOrientedBox::CORNER_COUNT];
	_obb.GetCorners(_corners);

	// 8つの角を、ライトから見たNDCへ移す
	// 全ての角が同じ側にはみ出していれば、影の範囲の外
	bool _isOutLeft = true, _isOutRight = true, _isOutBottom = true, _isOutTop = true;

	for (const auto& _corner : _corners)
	{
		Math::Vector3 _ndc = Math::Vector3::Transform(Math::Vector3(_corner), m_shadowVP);

		if (_ndc.x >= -1.0f) { _isOutLeft = false; }
		if (_ndc.x <= 1.0f) { _isOutRight = false; }
		if (_ndc.y >= -1.0f) { _isOutBottom = false; }
		if (_ndc.y <= 1.0f) { _isOutTop = false; }
	}

	return !(_isOutLeft || _isOutRight || _isOutBottom || _isOutTop);
}

bool FrustumCuller::CalcModelBoundingBox(const std::shared_ptr<KdModelData>& _spModelData, DirectX::BoundingBox& _outBox)
{
	if (!_spModelData) { return false; }

	bool isFirst = true;

	// 描画するメッシュだけを見る(当たり判定用のCOLは使わない)
	for (int nodeIdx : _spModelData->GetDrawMeshNodeIndices())
	{
		const auto& node = _spModelData->GetOriginalNodes()[nodeIdx];
		if (!node.m_spMesh) { continue; }

		// メッシュのAABBをノードの行列でモデル空間へ移す
		DirectX::BoundingBox worldBox;
		node.m_spMesh->GetBoundingBox().Transform(worldBox, node.m_worldTransform);

		if (isFirst)
		{
			_outBox = worldBox;
			isFirst = false;
		}
		else
		{
			DirectX::BoundingBox::CreateMerged(_outBox, _outBox, worldBox);
		}
	}

	return !isFirst;
}

const FrustumCuller::ModelBounds& FrustumCuller::GetModelBounds(const std::shared_ptr<KdModelData>& _spModelData)
{
	KdModelData* pKey = _spModelData.get();

	// キャッシュにあり、かつ同じモデルが生きていればそれを返す
	auto it = m_modelBoundsCache.find(pKey);
	if (it != m_modelBoundsCache.end() && !it->second.m_wpModel.expired())
	{
		return it->second;
	}

	// 初回(または別のモデルに入れ替わった時)：計算してキャッシュする
	ModelBounds& bounds = m_modelBoundsCache[pKey];
	bounds.m_wpModel = _spModelData;
	bounds.m_isValid = CalcModelBoundingBox(_spModelData, bounds.m_box);

	if (bounds.m_isValid)
	{
		DirectX::BoundingSphere::CreateFromBoundingBox(bounds.m_sphere, bounds.m_box);
	}

	return bounds;
}

bool FrustumCuller::CalcWorldSphere(const std::shared_ptr<KdModelData>& spModelData, const Math::Matrix& mWorld, float margin, DirectX::BoundingSphere& outSphere)
{
	if (!spModelData) { return false; }

	const ModelBounds& _bounds = GetModelBounds(spModelData);
	if (!_bounds.m_isValid) { return false; }

	// 拡大率(各軸の長さ)の最大値
	float _maxScale = (std::max)({ mWorld.Right().Length(), mWorld.Up().Length(), mWorld.Backward().Length() });

	// モデル空間の球を、ワールド空間へ移す
	outSphere.Center = Math::Vector3::Transform(Math::Vector3(_bounds.m_sphere.Center), mWorld);
	outSphere.Radius = _bounds.m_sphere.Radius * _maxScale * margin;

	return true;
}
