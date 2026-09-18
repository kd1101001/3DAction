#include "ColorSphereManager.h"

int ColorSphereManager::AddSphere(const Math::Vector3& _pos, float radius)
{
	ColorSphereParam param;
	param.pos = _pos;
	param.radius = radius;
	param.id = m_nextId++;

	m_spheres.push_back(param);

	return param.id;
}

void ColorSphereManager::RemoveSphere(int _id)
{
	auto itr = std::find_if(m_spheres.begin(), m_spheres.end(),
		[_id](const ColorSphereParam& _p) { return _p.id == _id; });

	if (itr != m_spheres.end())
	{
		m_spheres.erase(itr);
	}
}

void ColorSphereManager::Update()
{
	std::vector<KdShaderManager::ColorSphereData> data;
	data.reserve(m_spheres.size());

	for (const auto& sphere : m_spheres)
	{
		data.emplace_back(sphere.pos, sphere.radius);
	}

	KdShaderManager::Instance().WriteCBColorSphereNum(m_spheres.size());
	KdShaderManager::Instance().WriteCBColorSpheres(data);
}

void ColorSphereManager::SetRadius(int id, float radius)
{
	auto itr = m_spheres.begin();

	while (itr != m_spheres.end())
	{
		if (itr->id == id)
		{
			itr->radius = radius;
			break;
		}
		++itr;
	}
}
