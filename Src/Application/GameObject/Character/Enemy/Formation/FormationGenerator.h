#pragma once

#include "FormationPlacement.h"

class FormationGenerator
{
public:

	static std::vector<Math::Vector3> CreatePositions(const FormationPlacement& placement);
	static float GetEnemyAngY(const FormationPlacement& p);

private:

	FormationGenerator() = delete;
	~FormationGenerator() = delete;

	static std::vector<Math::Vector3> CreateCircleFormation(int spawnNum, float space = 1.0f);
	static std::vector<Math::Vector3> CreateLineFormation(int spawnNum, float space = 1.0f);
	static std::vector<Math::Vector3> CreateRectFormation(int spawnNum, int columns, float space);
	static std::vector<Math::Vector3> CreateSparseFormation(int spawnNum, float space, int seed, float radius);

};