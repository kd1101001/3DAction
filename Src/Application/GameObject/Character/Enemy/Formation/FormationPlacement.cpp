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
		case FormationType::Rect:   return "Rect";
		}
		return "Circle";
	}

	FormationType ToFormationType(const std::string& name)
	{
		if (name == "Line")   return FormationType::Line;
		if (name == "Sparse") return FormationType::Sparse;
		if (name == "Rect")   return FormationType::Rect;
		return FormationType::Circle;	// 未知の文字列は円にする
	}

	const char* ToString(EnemyType type)
	{
		switch (type)
		{
		case EnemyType::Ashigaru:   return "Ashigaru";
		case EnemyType::Gatekeeper: return "Gatekeeper";
		case EnemyType::Shogun:     return "Shogun";
		}
		return "Ashigaru";
	}

	EnemyType ToEnemyType(const std::string& name)
	{
		if (name == "Gatekeeper") return EnemyType::Gatekeeper;
		if (name == "Shogun")     return EnemyType::Shogun;
		return EnemyType::Ashigaru;	// 未知の文字列、古いJsonは足軽にする
	}

	const char* ToString(FacingMode mode)
	{
		switch (mode)
		{
		case FacingMode::Formation: return "Formation";
		case FacingMode::Fixed:     return "Fixed";
		}
		return "Formation";
	}

	FacingMode ToFacingMode(const std::string& name)
	{
		if (name == "Fixed") return FacingMode::Fixed;
		return FacingMode::Formation;	// 未知の文字列は隊形と同じ向きにする
	}
}

void to_json(nlohmann::json& json, const FormationPlacement& placement)
{
	json =
	{
		{ "Id",         placement.id },
		{ "Type",       ToString(placement.type) },
		{ "EnemyType",  ToString(placement.enemyType) },
		{ "Pos",        { placement.pos.x, placement.pos.y, placement.pos.z } },
		{ "AngY",       placement.angY },
		{ "Count",      placement.spawnNum },
		{ "Seed",       placement.seed },
		{ "Wave",       placement.wave },
		{ "Columns",    placement.columns },
		{ "FacingMode", ToString(placement.facingMode) },
		{ "EnemyAngY",  placement.enemyAngY },
		{ "Radius",     placement.sparseRadius },
		{ "Spacing",    placement.spacing }
	};
}

void from_json(const nlohmann::json& json, FormationPlacement& placement)
{
	placement.id = json.value("Id", 0);
	placement.type = ToFormationType(json.value("Type", std::string("Circle")));
	placement.angY = json.value("AngY", 0.0f);
	placement.spawnNum = json.value("Count", 1);
	placement.seed = json.value("Seed", 0);
	placement.wave = json.value("Wave", 0);

	// 新しい項目は、無い場合(古いJson)でも既定値で読める
	placement.enemyType = ToEnemyType(json.value("EnemyType", std::string("Ashigaru")));
	placement.columns = json.value("Columns", 5);
	placement.facingMode = ToFacingMode(json.value("FacingMode", std::string("Formation")));
	placement.enemyAngY = json.value("EnemyAngY", 0.0f);
	placement.sparseRadius = json.value("Radius", 10.0f);
	placement.spacing = std::max(kMinFormationSpacing, json.value("Spacing", kDefaultFormationSpacing));

	if (json.contains("Pos") && json["Pos"].size() == 3)
	{
		placement.pos = { json["Pos"][0], json["Pos"][1], json["Pos"][2] };
	}
}
