#pragma once

enum class FormationType
{
	Line,			// 一列
	Circle,			// 円形
	Sparse,			// まばら
};

// 配置情報
struct FormationPlacement
{
	int				id			=	0;
	FormationType	type		=	FormationType::Circle;
	Math::Vector3	pos			=	Math::Vector3::Zero;
	float			angY		=	0.0f;
	int				spawnNum	=	1;
	int				seed		=	0;
	int				wave		=	0;
};

// Json
void to_json(nlohmann::json& json, const FormationPlacement& placement);
void from_json(const nlohmann::json& json, FormationPlacement& placement);