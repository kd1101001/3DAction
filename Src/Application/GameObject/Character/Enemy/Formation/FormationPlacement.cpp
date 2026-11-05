#include "FormationPlacement.h"

namespace
{
	const char* ToString(FormationType type)
	{
		switch (type)
		{
		case FormationType::Line:   return "Line";
		case FormationType::Circle: return "Circle";
		case FormationType::Sparse: return "Sparse";
		}
		return "Circle";
	}

	FormationType ToFormationType(const std::string& name)
	{
		if (name == "Line")   return FormationType::Line;
		if (name == "Sparse") return FormationType::Sparse;
		return FormationType::Circle;	// 未知の文字列は円にする
	}
}

void to_json(nlohmann::json& json, const FormationPlacement& placement)
{
	json =
	{
		{ "Id",    placement.id },
		{ "Type",  ToString(placement.type) },
		{ "Pos",   { placement.pos.x, placement.pos.y, placement.pos.z } },
		{ "AngY",  placement.angY },
		{ "Count", placement.spawnNum },
		{ "Seed",  placement.seed },
		{ "Wave",  placement.wave }
	};
}

void from_json(const nlohmann::json & json, FormationPlacement & placement)
{
	placement.id		= json.value("Id", 0);
	placement.type		= ToFormationType(json.value("Type", std::string("Circle")));
	placement.angY		= json.value("AngY", 0.0f);
	placement.spawnNum	= json.value("Count", 1);
	placement.seed		= json.value("Seed", 0);
	placement.wave		= json.value("Wave", 0);

	if (json.contains("Pos") && json["Pos"].size() == 3)
	{
		placement.pos = { json["Pos"][0], json["Pos"][1], json["Pos"][2] };
	}
}
