#pragma once

#include "../Formation/FormationPlacement.h"

// ---------------------------------------------
// 
// 敵の管理クラス
//
// ★このクラスで扱うこと
// ・敵、ボスの生成
// ・インスタンシング描画
// 
// ---------------------------------------------

class EnemyBase;
class Player;
class Sword;
class Shogun;

class EnemyManager : public KdGameObject
{
public:

	enum DrawType
	{
		eLod1 = 0,
		eLod2,
		eLod3,
		eBoss,
		eGatekeeper,
		eDrawTypeCount
	};

	enum waveType
	{
		wave1,
		wave2,
		wave3,
		waveClear
	};

	EnemyManager() = default;
	~EnemyManager() = default;

	void Init()			override;
	void PreUpdate()	override;
	void Update()		override;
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
	void SetPlayer(const std::shared_ptr<Player>& spPlayer) { m_wpPlayer = spPlayer; }

	// -----------------------------------
	// 
	// 取得
	// 
	// -----------------------------------

	// 敵のリストを取得
	const std::vector<std::shared_ptr<EnemyBase>>& GetEnemyList()const { return m_enemyList; }

	int GetWave()const { return m_waveCnt; }

	// ノックアウトした数
	int GetKnockOutNum() const { return m_knockOutNum; }

	bool IsBossFindPlayer()const;

	bool IsSpawnBoss()const { return m_isBossSpawn; }
	const Math::Vector3& GetBossPos()const;
	float GetBossDegAngY()const;

	int GetBossHP()const;

	bool IsBossKnockDown() const { return m_isAllKnockDown; }

	// 門番が全員、完全に消えたか(死亡演出が終わるまでは false。まだ1体も出ていない間も false)
	bool IsGatekeeperDefeated() const;

	// 最後のエリアの敵とボスを出す(門が開くタイミングで呼ぶ)。出した敵は、WakeFinalWave()まで動かない
	// すでに出していれば何もしない
	void SpawnFinalWave();

	// 最後のエリアの敵を動けるようにする(ボス登場演出を始めるときに呼ぶ)
	void WakeFinalWave();

	// ムービー中は true にして、全ての敵に攻撃・移動をさせない(あとから出る敵にも反映する)
	void SetEventHold(bool isHold);

	// 指定した範囲(XZ平面の箱)の外にいる敵を、K.O.に数えずに消す(ボスは消さない)
	//   center, extents … 範囲の中心と、各軸の「半分」の大きさ(TriggerBoxと同じ)
	void RemoveEnemiesOutside(const Math::Vector3& center, const Math::Vector3& extents);

	// ---------------------------------
	// 
	// 攻撃権の管理
	// 
	// ---------------------------------
	// 攻撃権を持っているか
	bool HasAttackToken(EnemyBase* enemy);
	bool TryAcquireAttackToken(EnemyBase* enemy);
	void AttackTokenRelease(EnemyBase* enemy);

	// ジャンプ攻撃の権利(同時に1体まで。終わってから、しばらく次の人は取れない)
	// 先に、通常の攻撃権(TryAcquireAttackToken)を取ってから呼ぶ
	bool TryAcquireJumpToken(EnemyBase* enemy);

private:

	// 配置データ1件ぶんの敵を出す(敵の種類で、出す敵が変わる)
	void SpawnEnemy(const FormationPlacement& placement);
	void SpawnWave(int wave);

	void SpawnAshigaru(const Math::Vector3& pos, float angY);
	void SpawnGatekeeper(const Math::Vector3& pos, float angY);
	void SpawnShogun(const Math::Vector3& pos, float angY);

	// 敵の共通の設定を行い、リストとシーンへ登録する
	void RegisterEnemy(const std::shared_ptr<EnemyBase>& spEnemy, const std::string& assetName,
		const Math::Vector3& pos, float angY, int hp);
	waveType m_waveCnt = wave1;

	// 描画候補(プレイヤーからの距離つき)
	struct DrawCandidate
	{
		float						m_distSq = 0.0f;
		std::shared_ptr<EnemyBase>	m_spEnemy = nullptr;
	};
	std::vector<DrawCandidate> m_candidates;

	static constexpr int kEnemyShadowMax = 150;	// 影を描く敵の最大数
	static constexpr int kSwordDrawMax = 100;	// 描く刀の最大数
	static constexpr int kSwordShadowMax = 80;	// 影を描く刀の最大数

	// 敵のリスト(仮：実際のEnemy型ができたら差し替える)
	std::vector<std::shared_ptr<EnemyBase>> m_enemyList = {};

	// プレイヤーのポインタ取得用変数
	std::weak_ptr<Player> m_wpPlayer = {};

	std::shared_ptr<Sword>			m_spSword = nullptr;
	std::shared_ptr<Shogun>			m_spBoss = nullptr;

	nlohmann::json m_json;
	std::vector<FormationPlacement> m_placements{};

	// キル数
	int m_knockOutNum = 0;

	// 同じモデルデータで描くインスタンスのまとまり
	struct InstanceBatch
	{
		std::shared_ptr<KdModelData>				m_spMeshData = nullptr;	// 描画に使うモデルデータ(LOD)
		std::vector<std::shared_ptr<KdModelWork>>	m_models = {};		// ポーズを持つ、敵のモデルワーク
		std::vector<Math::Matrix>					m_worlds = {};		// 敵のワールド行列
		bool										m_isBoss = false;	// ボスのバッチか
		std::vector<float>							m_ditherRates = {};		// アルファディザ割合のベクター配列
		UINT										m_batchIndex = 0;		// バッチ番号
		int											m_shadowCount = 0;		// 影を描く敵の数
		void										Clear();
	};
	using BatchMap = std::unordered_map<UINT, InstanceBatch>;	// キーは DrawType(バッチ番号)

	std::shared_ptr<KdModelData> m_spFullMeshData = nullptr;	// 高精細モデルのメッシュ(ボスと、近くの門番が使う)

	// 敵を、描画に使うモデルデータごとにグループ分けする
	void BuildInstanceBatches();
	BatchMap m_batches;

	// LODごとのモデルデータ(添字がLODの段階。0が最も高精細)
	std::vector<std::shared_ptr<KdModelData>> m_lodModelDatas;

	bool m_isBossSpawn = false;
	bool m_isEventHold = false;	// ムービー中の待機中か

	// 最後のエリアの敵(ボス含む)。登場演出が始まるまで、ムービー中でなくても動かさない
	bool m_isFinalWaveDormant = false;
	std::unordered_set<EnemyBase*> m_dormantEnemies = {};

	std::shared_ptr<KdModelData> m_spEnemySwordData = nullptr;	// 雑魚の刀のモデル(全員共通)
	std::vector<float> m_swordDitherRates;	// 刀ごとのアルファディザ割合(m_swordWorldsと同じ並び)

	void BuildSwordWorlds();
	std::vector<Math::Matrix> m_swordWorlds;	// 今フレームの雑魚の刀の行列(カメラ・影で共通)

	// 最も遠いLOD(LOD4)の敵は、板ポリ(ビルボード)で描く(ボーン計算も影も要らない)
	struct BillboardInstance
	{
		EnemyBase* m_pEnemy = nullptr;				// 板ポリで描く敵(向きを合わせるために持つ。同じフレーム内だけ有効)
		Math::Vector3	m_pos = Math::Vector3::Zero;	// 足元の位置
		float			m_scale = 1.0f;					// 敵の大きさの倍率
		float			m_ditherRate = 0.0f;			// アルファディザ割合
	};
	void DrawBillboards();	// 今のカメラの方を向けて、まとめて描く(敵の向きも、板ポリと同じ角度にする)
	std::shared_ptr<KdModelData> m_spBillboardData = nullptr;	// 板ポリのモデル(敵の画像を貼った平面)
	std::vector<BillboardInstance> m_billboards;				// 今フレームの、板ポリで描く敵
	std::vector<Math::Matrix> m_billboardWorlds;				// 板ポリの行列(描画時のカメラの向きで作る)
	std::vector<float> m_billboardDitherRates;					// 板ポリごとのアルファディザ割合

	bool m_isAllKnockDown = false;	// ボス撃破による全員ノックダウンを実行済みか

	int m_frameCount = 0;

	// 出した門番(死んで消えても判定できるよう weak_ptr で持つ)
	std::vector<std::weak_ptr<EnemyBase>> m_wpGatekeepers = {};

	// 敵に刀を持たせる
	void EquipSword(const std::shared_ptr<EnemyBase>& spEnemy);

	// -----------------
	// 敵の攻撃権の管理
	// -----------------
	// 権利保持をリストで管理(足軽と門番は枠を分ける)
	std::vector<EnemyBase*> m_pAttackerVec = {};
	std::vector<EnemyBase*> m_pGatekeeperAttackerVec = {};

	// 攻撃者の上限(EnemyData.json の Attack)
	int m_attackTokenMax = 0;
	int m_gatekeeperAttackTokenMax = 0;

	// ジャンプ攻撃をする敵(足軽だけ)と、同時に出せる数・次に出せるまでの時間(60FPS換算のフレーム)
	std::vector<EnemyBase*> m_pJumpAttackerVec = {};
	float m_jumpCooldown = 0.0f;
	size_t m_jumpTokenMax = 0;			// EnemyData.json の Attack
	float m_jumpCooldownFrame = 0.0f;	// EnemyData.json の Attack

	// 門番か(攻撃権の枠を決めるのに使う)
	bool IsGatekeeper(EnemyBase* enemy) const;
};
