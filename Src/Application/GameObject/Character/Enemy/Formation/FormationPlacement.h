#pragma once

enum class FormationType
{
	Line,			// 一列
	Circle,			// 円形
	Sparse,			// まばら
	Rect,			// 四角形
};

enum class FacingMode
{
	Formation,	// 隊形の向きと同じ（従来どおり）
	Fixed,		// enemyAngY で固定
};

// 配置情報
struct FormationPlacement
{
	int				id			=	0;
	FormationType	type		=	FormationType::Circle;
	Math::Vector3	pos			=	Math::Vector3::Zero;
	float			angY		=	0.0f;	// 隊形の回転角度
	int				spawnNum	=	1;
	int				seed		=	0;
	int				wave		=	0;
	int				columns		=	5;		// 四角形の横の数
	FacingMode		facingMode	=	FacingMode::Formation;
	float			enemyAngY	=	0.0f;	// 敵の向き(Fixed のとき)
	float			sparseRadius =	10.0f;	// まばらに散らばる範囲の半径
};

// Json
void to_json(nlohmann::json& json, const FormationPlacement& placement);
void from_json(const nlohmann::json& json, FormationPlacement& placement);
