#include "ColorShapeManager.h"

int ColorShapeManager::AddSphere(const Math::Vector3& pos, float baseRadius)
{
	// 座標、IDの設定
	ColorShapeData	data;
	data.pos			= pos;
	data.id				= m_nextId++;

	// 球のデータを設定
	SphereData		sphere;
	sphere.baseRadius	= baseRadius;
	sphere.radius		= 0.0f;

	// 球データを代入
	data.shapeData		= sphere;

	// 球の全情報を設定
	m_shapes.push_back(data);

	return data.id;
}

int ColorShapeManager::AddBox(const Math::Vector3& pos, float width, float baseDepth, const Math::Matrix& mRotYMat)
{
	// 座標、IDの設定
	ColorShapeData	data;
	data.pos			= pos;
	data.id				= m_nextId++;

	// ボックスデータを代入
	BoxData			box;
	box.width			= width;
	box.baseDepth		= baseDepth;
	box.depth			= 0.0f;
	box.mRotYMat		= mRotYMat;

	// ボックスのデータを代入
	data.shapeData		= box;
	
	// ボックスの全情報を設定
	m_shapes.push_back(data);

	return data.id;
}

void ColorShapeManager::RemoveShape(int id)
{
	auto itr = m_shapes.begin();

	while (itr != m_shapes.end())
	{
		if (itr->id == id)
		{
			itr = m_shapes.erase(itr);
		}
		else
		{
			++itr;
		}
	}
}

void ColorShapeManager::Update()
{
	std::vector<KdShaderManager::ColorSphereData> sphereData;
	std::vector<KdShaderManager::ColorBoxData> boxData;
	sphereData.reserve(m_shapes.size());
	boxData.reserve(m_shapes.size());

	for (const auto& shape : m_shapes)
	{
		if (const SphereData* pSphereData = std::get_if<SphereData>(&shape.shapeData))
		{
			sphereData.emplace_back(
				shape.pos,
				pSphereData->radius,
				pSphereData->baseRadius
			);
		}

		if (const BoxData* pBoxData = std::get_if<BoxData>(&shape.shapeData))
		{
			// このプロジェクトでは m_rotYMat.Forward() が実際のモデルの正面と逆向きになるため、
			// Backward() を使うことで正しい前方向を取得している
			Math::Vector3 forward = pBoxData->mRotYMat.Backward();

			boxData.emplace_back(
				shape.pos,
				pBoxData->width,
				pBoxData->depth,
				pBoxData->baseDepth,
				Math::Vector2(forward.z, forward.x)
			);
		}
	}

	KdShaderManager::Instance().WriteCBColorSphereNum((int)sphereData.size());
	KdShaderManager::Instance().WriteCBColorSpheres(sphereData);

	KdShaderManager::Instance().WriteCBColorBoxNum((int)boxData.size());
	KdShaderManager::Instance().WriteCBColorBoxes(boxData);
}

void ColorShapeManager::SetSphereRadius(int id, float radius)
{
	for (auto& shape : m_shapes)
	{
		// スフィアのIDと異なる場合
		if (shape.id != id) continue;

		// スフィアのデータである場合
		if (SphereData* pSphereData = std::get_if<SphereData>(&shape.shapeData))
		{
			pSphereData->radius = radius;
		}
		break;
	}
}

void ColorShapeManager::SetBoxDepth(int id, float depth)
{
	for (auto& shape : m_shapes)
	{
		// ボックスのIDと異なる場合
		if (shape.id != id) continue;

		// ボックスのデータである場合
		if (BoxData* pBoxData = std::get_if<BoxData>(&shape.shapeData))
		{
			pBoxData->depth = depth;
		}
		break;
	}
}

void ColorShapeManager::Clear()
{
	m_shapes.clear();
}
