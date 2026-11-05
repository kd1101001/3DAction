#pragma once

#include "FormationPlacement.h"

class FormationGenerator
{
public:

	static std::vector<Math::Vector3> CreatePositions(const FormationPlacement& placement);

private:

	FormationGenerator() = delete;
	~FormationGenerator() = delete;

	static std::vector<Math::Vector3> CreateCircleFormation(int spawnNum, float space = 1.0f);
	static std::vector<Math::Vector3> CreateLineFormation(int spawnNum, float space = 1.0f);

};