#pragma once

// ============================================================================
// EnemyManager (骨子)
//
// ★注意: 敵クラス本体(Enemy)はまだプロジェクトに存在しない前提のため、
// 　　　　ここでは「敵オブジェクトがKdModelWorkとワールド行列を提供してくれる」
// 　　　　という最低限のインターフェースだけを仮定して書いています。
// 　　　　実際の敵クラスの中身(AI・攻撃・当たり判定など)は含めていません。
// 　　　　Enemyクラスができたら、下記の「仮のインターフェース」部分を
// 　　　　実際のEnemyクラスの型・メンバに置き換えてください。
// ============================================================================

// ----------------------------------------------------------------------------
// ★仮のインターフェース: 敵クラスに最低限期待する形
//
// 実際のEnemyクラスがこのメンバを持っていれば、下のEnemyManagerはそのまま使えます。
//   ・KdModelWork& GetModelWork()  … 描画・アニメーション用のモデルワーク
//   ・const Math::Matrix& GetMatrix() … KdGameObjectが標準で持っているワールド行列(そのまま使える)
// ----------------------------------------------------------------------------

class EnemyBase;
class Player;
class Sword;
class Boss;

struct WaveSpawnData
{
	Math::Vector3	pos			= Math::Vector3::Zero;
	int				spawnNum	= 0;
	int				hp			= 0;
};

class EnemyManager : public KdGameObject
{
public:

	enum waveType
	{
		wave1,
		wave2,
		wave3,
		waveClear
	};

	EnemyManager() {}
	~EnemyManager() {}

	void Init()			override;
	void PreUpdate()	override;

	// インスタンシング描画専用のDraw
	// BaseScene::Draw()内、BeginLitInstanced()/EndLitInstanced()の間で呼ばれる
	void DrawLitInstanced() override;

	// 影のインスタンシング描画
	void GenerateDepthMapFromLightInstanced() override;

	// 敵をリストに追加する(仮のインターフェース。実際のEnemy型に合わせて変更)
	void AddEnemy(const std::shared_ptr<EnemyBase>& enemy) { m_enemyList.push_back(enemy); }

	// プレイヤーのポインタを取得する
	void SetPlayer(const std::shared_ptr<Player>& _wpPlayer) { m_wpPlayer = _wpPlayer; }

	// -----------------------------------
	// 
	// 取得
	// 
	// -----------------------------------

	// 敵のリストを取得
	const std::vector<std::shared_ptr<EnemyBase>>& GetEnemyList()const { return m_enemyList; }

	int GetWave()const { return m_waveCnt; }

	// ノックアウトした数
	const int GetKnockOutNum() const { return m_knockOutNum; }

	bool IsStopGameBGM()const;

private:

	void SpawnEnemy(const WaveSpawnData& data);
	void SpawnBoss(const Math::Vector3& _pos);
	int m_waveCnt = 0;

	static constexpr int										kWaveDataNum = 3;
	static constexpr std::array<WaveSpawnData, kWaveDataNum>	kWaveTable =
	{ {
		{ { -10, 0,  52 }, 30,  1 },	// wave1: 数十体
		{ { -54, 0,   0 }, 200, 1 },	// wave2: 200体
		{ {  54, 0, -25 }, 500, 2 },	// wave3: 500体＋ボス
	} };

	// 敵をモデルデータ種類ごとにグループ分けする
	void BuildInstanceBatches(
		std::unordered_map<KdModelData*, std::vector<std::shared_ptr<KdModelWork>>>& outModels,
		std::unordered_map<KdModelData*, std::vector<Math::Matrix>>& outWorlds);

	// 敵のリスト(仮：実際のEnemy型ができたら差し替える)
	std::vector<std::shared_ptr<EnemyBase>> m_enemyList = {};

	// プレイヤーのポインタ取得用変数
	std::weak_ptr<Player> m_wpPlayer = {};

	std::shared_ptr<Sword>		m_spSword = nullptr;
	std::shared_ptr<KdModelWork> m_spModel = nullptr;
	std::shared_ptr<Boss> m_spBoss = nullptr;

	nlohmann::json m_attackJson;
	nlohmann::json m_json;

	// キル数
	int m_knockOutNum = 0;
};
