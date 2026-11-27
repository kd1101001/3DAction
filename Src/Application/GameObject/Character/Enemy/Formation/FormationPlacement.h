#pragma once

// 敵の種類
enum class EnemyType
{
	Ashigaru,		// 足軽(雑魚)
	Gatekeeper,		// 門番(中ボス)
	Shogun,			// 将軍(ボス)
};

// 敵の種類ごとの体の大きさの倍率(足軽=1.0)
constexpr float GetEnemyBodyScale(EnemyType type)
{
	switch (type)
	{
	case EnemyType::Gatekeeper:	return 2.0f;
	case EnemyType::Shogun:		return 2.5f;
	default:					return 1.0f;
	}
}

// 敵同士の距離(足軽1体ぶんの基準。大きい敵は体の大きさに合わせて広がる)
constexpr float kDefaultFormationSpacing = 2.0f;
constexpr float kMinFormationSpacing = 0.5f;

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
	int				id = 0;
	FormationType	type = FormationType::Circle;
	EnemyType		enemyType = EnemyType::Ashigaru;	// 出す敵の種類
	Math::Vector3	pos = Math::Vector3::Zero;
	float			angY = 0.0f;	// 隊形の回転角度
	int				spawnNum = 1;
	int				seed = 0;
	int				wave = 0;
	int				columns = 5;		// 四角形の横の数
	FacingMode		facingMode = FacingMode::Formation;
	float			enemyAngY = 0.0f;	// 敵の向き(Fixed のとき)
	float			sparseRadius = 10.0f;	// まばらに散らばる範囲の半径
	float			spacing = kDefaultFormationSpacing;	// 敵同士の距離(足軽基準)
};

// Json
void to_json(nlohmann::json& json, const FormationPlacement& placement);
void from_json(const nlohmann::json& json, FormationPlacement& placement);
