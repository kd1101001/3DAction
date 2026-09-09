#pragma once

// パーティクルの見た目の形
enum class GpuParticleShape : UINT
{
	Circle = 0,	// 円形(既存のソフトな光の玉)
	Square = 1,	// 四角形
};

#define CREATE_SHADER(CreateFunc, DstVar, ErrMsg)																		\
{																														\
	if (FAILED(KdDirect3D::Instance().WorkDev()->CreateFunc(compiledBuffer, sizeof(compiledBuffer), nullptr, &DstVar)))	\
	{																													\
		assert(0 && ErrMsg);																							\
		Release();																										\
		return false;																									\
	}																													\
}

// ============================================================================
// GPUパーティクル 1粒分のデータ (64byte, 16byteアライメント境界に自然に揃う)
//
// ★重要: このC++構造体と、HLSL側の GpuParticle 構造体は
//        1byte単位でレイアウトを完全一致させる必要があります。
//        どちらか一方だけ変更すると、CPU/GPU間でデータがずれて壊れるので注意。
// ============================================================================
struct GpuParticle
{
	Math::Vector3	Pos;		// 現在座標
	float			Life;		// 残り寿命(秒)。0以下で「死んでいる」扱い
	Math::Vector3	Velocity;	// 速度(m/秒)
	float			LifeMax;	// 発生時の寿命(秒)。フェードアウト計算に使う(Life/LifeMax)
	Math::Vector3	Color;		// 色(RGB, 0～1)
	float			Size;		// ビルボードの大きさ(半径、m)
	UINT			Shape;		// 形状(GpuParticleShape)
	float			_pad[3];	// 16byteアライメント合わせ
};

// ============================================================================
// パーティクル発生依頼 1件分 (64byte)
// ============================================================================
struct GpuParticleSpawnRequest
{
	Math::Vector3	Pos;
	float			Life;
	Math::Vector3	Velocity;
	float			Size;
	Math::Vector3	Color;
	UINT			TargetIndex;	// パーティクルプール内の書き込み先インデックス
	UINT			Shape;			// 形状(GpuParticleShape)
	float			_pad[3];		// 16byteアライメント合わせ
};

// ============================================================================
//
// GPUパーティクルマネージャー
//
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// 固定数(kMaxParticles)のパーティクル枠をリングバッファとして使い回す、
// GPU常駐型のパーティクルシステム。
//
// 使い方:
//   1. キャラクター側が毎フレーム SpawnParticles() を呼んで発生依頼を出す
//   2. BaseScene::Draw() などから Update() → Draw() を1回ずつ呼ぶ
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
class GpuParticleManager
{
public:

	// パーティクル枠の総数(リングバッファのサイズ)
	// 発生ペース × 寿命 が これを超えると、古いパーティクルが上書きされて消える点に注意
	static constexpr UINT kMaxParticles = 65536;

	// 1フレームに受け付けられる発生依頼の上限(この数を超えた分は切り捨てられる)
	static constexpr UINT kMaxSpawnPerFrame = 4096;

	static GpuParticleManager& Instance()
	{
		static GpuParticleManager instance;
		return instance;
	}

	// 初期化(シェーダー・バッファの生成)
	bool Init();

	// 解放
	void Release();

	// -----------------------------------------------------------------
	// パーティクル発生依頼
	// ・pos      … 発生の中心座標
	// ・count    … 今フレーム発生させる数
	// ・velocity … 初速(m/秒)
	// ・color    … 色
	// ・radius   … posを中心にランダムに散布する半径(m)。0なら1点から発生
	// ・life     … 寿命(秒)
	// ・size     … パーティクルの大きさ(半径、m)
	// ・shape    … 形状(円 or 四角。省略時は円)
	// -----------------------------------------------------------------
	void SpawnParticles(
		const Math::Vector3& pos, int count,
		const Math::Vector3& velocity, const Math::Vector3& color,
		float radius, float life, float size,
		GpuParticleShape shape = GpuParticleShape::Circle);

	// 毎フレーム1回: 発生依頼の反映(Spawn CS) → シミュレーション(Simulate CS)
	void Update(float deltaTime);

	// 描画(ビルボード、加算合成)
	void Draw();

private:

	GpuParticleManager() {}
	~GpuParticleManager() { Release(); }

	// パーティクル本体のプール(CSから読み書き、VSから読み取り)
	KdBuffer m_particlePool;

	// 今フレームの発生依頼をCPUで貯めておくバッファ(毎フレームクリア)
	std::vector<GpuParticleSpawnRequest> m_spawnRequests;

	// 発生依頼をGPUへ転送するための構造化バッファ(SRVのみ、毎フレーム書き換え)
	KdBuffer m_spawnRequestBuffer;
	UINT     m_spawnRequestBufferCapacity = 0;

	// リングバッファの次の書き込み位置
	UINT m_nextSpawnIndex = 0;

	// シミュレーション用定数バッファ
	struct cbSimulate
	{
		float DeltaTime = 0.0f;
		UINT  ParticleCount = 0;
		float _pad[2] = {};
	};
	KdConstantBuffer<cbSimulate> m_cbSimulate;

	// Spawn用定数バッファ
	struct cbSpawn
	{
		UINT RequestCount = 0;
		float _pad[3] = {};
	};
	KdConstantBuffer<cbSpawn> m_cbSpawn;

	// Compute Shader
	ID3D11ComputeShader* m_CS_Spawn = nullptr;
	ID3D11ComputeShader* m_CS_Simulate = nullptr;

	// 描画用シェーダー
	ID3D11VertexShader* m_VS = nullptr;
	ID3D11PixelShader* m_PS = nullptr;

	bool m_isInitialized = false;
};
