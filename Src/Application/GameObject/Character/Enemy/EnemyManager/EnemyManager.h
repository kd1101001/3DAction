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
	float			angY		= 0;
};

class EnemyManager : public KdGameObject
{
public:

	enum class EnemyType
	{
		eEnemy,
		eBoss
	};

	enum waveType
	{
		wave1,
		wave2,
		wave3,
		waveClear
	};

	// カリングの種類
	enum class CullMode
	{
		None,		// カリングしない
		Camera,		// カメラの視錐台
		Shadow		// 影の範囲
	};

	EnemyManager() {}
	~EnemyManager() {}

	void Init()			override;
	void PreUpdate()	override;
	void PreDraw()		override;

	// インスタンシング描画専用のDraw
	// BaseScene::Draw()内、BeginLitInstanced()/EndLitInstanced()の間で呼ばれる
	void DrawLitInstanced() override;
	// 影のインスタンシング描画
	void GenerateDepthMapFromLightInstanced() override;
	// 刀のインスタンシング描画
	void DrawLitMDInstanced() override;
	void GenerateDepthMapFromLightMDInstanced() override;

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

	bool IsBossFindPlayer()const;

	bool IsSpawnBoss()const { return m_isBossSpawn; }
	const Math::Vector3& GetBossPos()const;
	float GetBossDegAngY()const;

	int GetBossHP()const;

	bool IsBossKnockDwon() { return m_isAllKnockDown; }

	// ---------------------------------
	// 
	// 攻撃権の管理
	// 
	// ---------------------------------
	// 攻撃権を持っているか
	bool HasAttackToken(EnemyBase* enemy);
	bool TryAcquireAttackToken(EnemyBase* enemy);
	void AttackTokenRelease(EnemyBase* enemy);

private:

	WaveSpawnData SpawnData(EnemyType type);
	void SpawnEnemy(const WaveSpawnData& data);
	void SpawnBoss();
	int m_waveCnt = 0;

	// 敵のリスト(仮：実際のEnemy型ができたら差し替える)
	std::vector<std::shared_ptr<EnemyBase>> m_enemyList = {};

	// プレイヤーのポインタ取得用変数
	std::weak_ptr<Player> m_wpPlayer = {};

	std::shared_ptr<Sword>		m_spSword = nullptr;
	std::shared_ptr<KdModelWork> m_spModel = nullptr;
	std::shared_ptr<Boss> m_spBoss = nullptr;

	nlohmann::json m_json;

	// キル数
	int m_knockOutNum = 0;

	// 同じモデルデータで描くインスタンスのまとまり
	struct InstanceBatch
	{
		std::shared_ptr<KdModelData>				m_spMeshData;	// 描画に使うモデルデータ(LOD)
		std::vector<std::shared_ptr<KdModelWork>>	m_models;		// ポーズを持つ、敵のモデルワーク
		std::vector<Math::Matrix>					m_worlds;		// 敵のワールド行列
		bool										m_isBoss;		// ボスのバッチか
		std::vector<float>							m_ditherRates;	// アルファディザ割合のベクター配列
	};
	using BatchMap = std::unordered_map<KdModelData*, InstanceBatch>;

	// 敵を、描画に使うモデルデータごとにグループ分けする
	void BuildInstanceBatches();
	BatchMap m_batches;

	// LODごとのモデルデータ(添字がLODの段階。0が最も高精細)
	std::vector<std::shared_ptr<KdModelData>> m_lodModelDatas;

	bool m_isBossSpawn = false;

	std::shared_ptr<KdModelData> m_spEnemySwordData = nullptr;	// 雑魚の刀のモデル(全員共通)
	std::vector<float> m_swordDitherRates;	// 刀ごとのアルファディザ割合(m_swordWorldsと同じ並び)

	void BuildSwordWorlds();
	std::vector<Math::Matrix> m_swordWorlds;	// 今フレームの雑魚の刀の行列(カメラ・影で共通)

	bool m_isAllKnockDown = false;	// ボス撃破による全員ノックダウンを実行済みか

	// -----------------
	// 敵の攻撃権の管理
	// -----------------
	// 権利保持をリストで管理
	std::vector<EnemyBase*> m_pAttackerVec = {};

	// 攻撃者の上限を設定
	static constexpr int kAttackTokenMax = 3;
};
