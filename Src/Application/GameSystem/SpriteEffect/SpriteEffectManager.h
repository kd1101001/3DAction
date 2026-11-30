#pragma once

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
//
// スプライトエフェクトマネージャー(GPU版)
//
// 画像(テクスチャ)を貼った板ポリを「粒」として大量に出す、エフェクトの管理クラス。
// 粒の発生はCPU(乱数)、動きの計算(Compute Shader)と板ポリの展開(頂点シェーダー)はGPUで行う。
// エフェクトの中身(画像・動き・大きさ・色など)は SpriteEffectData.json で定義する。
// 新しいエフェクトを増やすときは、JSONに1件足して Play("名前", 位置, 向き) を呼ぶだけ。
//
// 使い方:
//   1. 起動時に Init() を1回呼ぶ(アセット管理の初期化後)
//   2. BaseScene::Update() から Update() を毎フレーム呼ぶ
//   3. BaseScene::Draw() の BeginUnLit〜EndUnLit の間から DrawUnLit() を呼ぶ
//		BeginBright〜EndBright の間から DrawBright() を呼ぶ
//   4. 出したい場面で Play() を呼ぶ
//   5. 終了時に Release() を呼ぶ(KdDirect3D::Release() より前)
//
// 描画の種類(JSONの "Billboard"):
//   Camera  … 常にカメラの方を向く(閃光・煙・斬撃の弧など)
//   Stretch … 速度の方向に伸びる(火花など)
//   Ground  … 地面に寝かせる(衝撃波のリングなど)
//
// JSONの任意項目:
//   "MaxParticles" … このエフェクト専用のプールの大きさ(省略時512)
//                    発生ペース × 寿命 がこれを超えると、古い粒が上書きされて消える
//   "Split": [横, 縦] と "FrameMode"
//                  … 連番画像。FrameMode が "Random" なら、発生ごとにコマをランダムで選ぶ(省略時は寿命で順に進む)
//   "FrameSpeed"   … 連番を進める速さの倍率(省略時1。2なら寿命の間にコマが2周する)
//   "GrowRate"     … 0〜1。寿命の最初のこの割合の間に、大きさが 0 → 設定値 へ滑らかに大きくなる(省略時0=無効)
//   "FadeStart"    … 0〜1。寿命のこの割合を過ぎたら、アルファが 0 へ向かって消える(省略時1=無効)
//                    例: "GrowRate": 0.1, "FadeStart": 0.7 → 最初の10%で大きくなり、70%以降で消えていく
//	 "Bright"		… true なら通常の描画では出さず、DrawBright の描画だけで描く(省略時 false)
//
// 範囲の項目("Life" など)は [最小, 最大]。[大, 小] の順で書いても、小さい方が最小として扱われる。
// 未知の項目名(書き間違い)は、出力ウィンドウに警告が出る。
//
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
class SpriteEffectManager
{
public:

	// 1フレームに、1種類のエフェクトで受け付けられる発生依頼の上限(超えた分は無視される)
	static constexpr UINT kMaxSpawnPerFrame = 1024;

	// プールの大きさの既定値と最小値
	static constexpr UINT kDefaultMaxParticles = 512;
	static constexpr int  kMinParticles = 16;

	static SpriteEffectManager& Instance()
	{
		static SpriteEffectManager instance;
		return instance;
	}

	// シェーダーの生成とJSONの読み込み(アセット管理の初期化後に1回)
	bool Init();

	// 解放(KdDirect3D::Release() より前に呼ぶ)
	void Release();

	// JSONを読み直す(調整用。存在する粒は全て消える)
	// JSONの書き間違いで読み込みに失敗した場合は、直前の定義をそのまま使い続ける
	void Reload();

	// エフェクトを発生させる
	//   name        : JSONで定義したエフェクト名
	//   pos         : 発生位置
	//   dir         : 向き(火花などが飛ぶ中心方向。使わないエフェクトでは無視される)
	//   rotationDeg : 発生時の回転(度)。省略するとJSONの "Rotation" の範囲からランダムに選ぶ
	void Play(const std::string& name, const Math::Vector3& pos, const Math::Vector3& dir = Math::Vector3::Zero, std::optional<float> rotationDeg = std::nullopt);

	// 毎フレーム1回: 発生依頼の反映(Spawn CS) → シミュレーション(Simulate CS)
	void Update();

	// 描画(BeginUnLit〜EndUnLit の間で呼ぶ)
	void DrawUnLit();

	// 光らせるエフェクトの描画
	void DrawBright();

	// 全ての粒を消す(シーン終了時)
	void Clear();

private:

	enum class BillboardType : UINT { Camera = 0, Stretch = 1, Ground = 2 };
	enum class BlendType { Alpha, Add };
	enum class EaseType : UINT { Linear = 0, InSine = 1, OutSine = 2 };

	// ★ HLSL の numthreads と一致させること
	static constexpr UINT kSpawnThreadGroupSize = 64;		// SpriteEffect_CS_Spawn.hlsl
	static constexpr UINT kSimulateThreadGroupSize = 256;	// SpriteEffect_CS_Simulate.hlsl

	// [最小, 最大] の範囲(発生のたびにこの範囲からランダムに選ぶ)
	struct Range
	{
		float minValue = 0.0f;
		float maxValue = 0.0f;

		float Random() const;
	};

	// ============================================================================
	// GPUに渡すデータ
	// ★ HLSL側の SpriteParticle / SpawnRequest と1byte単位で一致させること
	// ============================================================================

	// 粒1個ぶん(48byte)
	// ★ 全メンバを初期化しておくこと(未初期化だとコード分析の警告 C26495 になる。Life=0 は「死んでいる」状態)
	struct SpriteParticleGpu
	{
		Math::Vector3	Pos = Math::Vector3::Zero;
		float			Life = 0.0f;		// 残り寿命(秒)。0以下で「死んでいる」扱い
		Math::Vector3	Vel = Math::Vector3::Zero;
		float			LifeMax = 0.0f;		// 発生時の寿命(秒)
		float			StartSize = 0.0f;
		float			EndSize = 0.0f;
		float			Rot = 0.0f;			// 回転(ラジアン)
		float			RotSpeed = 0.0f;	// 回転の速さ(ラジアン/秒)
	};
	static_assert(sizeof(SpriteParticleGpu) == 48, "HLSLの SpriteParticle とサイズが合いません");

	// 発生依頼1件ぶん(48byte)
	struct SpriteSpawnRequest
	{
		Math::Vector3	Pos = Math::Vector3::Zero;
		float			Life = 0.0f;
		Math::Vector3	Vel = Math::Vector3::Zero;
		float			StartSize = 0.0f;
		float			EndSize = 0.0f;
		float			Rot = 0.0f;
		float			RotSpeed = 0.0f;
		UINT			Target = 0;		// プール内の書き込み先
	};
	static_assert(sizeof(SpriteSpawnRequest) == 48, "HLSLの SpawnRequest とサイズが合いません");

	// 定数バッファ(16byteの倍数にすること)
	struct cbSimulate
	{
		float DeltaTime = 0.0f;
		float Gravity = 0.0f;
		float Drag = 0.0f;
		UINT  Count = 0;
	};
	static_assert(sizeof(cbSimulate) % 16 == 0, "定数バッファは16byteの倍数にすること");

	struct cbSpawn
	{
		UINT  RequestCount = 0;
		float _pad[3] = {};
	};
	static_assert(sizeof(cbSpawn) % 16 == 0, "定数バッファは16byteの倍数にすること");

	struct cbDraw
	{
		float StretchRatio = 1.0f;
		float StretchSpeed = 0.0f;
		UINT  Billboard = 0;
		UINT  SizeEase = 0;

		UINT  SplitX = 1;
		UINT  SplitY = 1;
		UINT  FrameRandom = 0;	// 1=連番のコマを粒ごとにランダムで選ぶ(0=寿命の進み具合で順に進む)
		float FrameSpeed = 1.0f;	// 連番を進める速さの倍率(2なら寿命の間に2周する)

		Math::Vector4 StartColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		Math::Vector4 EndColor = { 1.0f, 1.0f, 1.0f, 0.0f };

		float GrowRate = 0.0f;	// 寿命のこの割合の間に 0倍 → 1倍 へ大きくなる(0で無効)
		float FadeStart = 1.0f;	// 寿命のこの割合を過ぎたらアルファが 0 へ向かう(1で無効)
		float _pad[2] = {};
	};
	static_assert(sizeof(cbDraw) % 16 == 0, "定数バッファは16byteの倍数にすること");

	// エフェクト1種類ぶんの定義(JSON 1件に対応)
	struct Definition
	{
		// 画像
		std::shared_ptr<KdTexture> spTex = nullptr;

		// この種類専用の粒のプール(Compute Shaderが読み書きし、頂点シェーダーが読む)
		std::shared_ptr<KdBuffer> spPool = nullptr;
		UINT poolSize = kDefaultMaxParticles;
		UINT nextIndex = 0;		// リングバッファの次の書き込み位置

		// 今フレームの発生依頼(CPUで貯めておき、Updateで一括転送する)
		std::vector<SpriteSpawnRequest> requests;

		// 生きている粒が残っている可能性のある時間(0以下なら処理を省略する)
		float activeTimer = 0.0f;

		BillboardType billboard = BillboardType::Camera;
		BlendType     blend = BlendType::Alpha;
		EaseType      sizeEase = EaseType::Linear;

		Range count = { 1.0f, 1.0f };			// 1回のPlayで出す粒の数
		Range life = { 0.5f, 0.5f };			// 寿命(秒)
		Range speed = { 0.0f, 0.0f };			// 初速(m/秒)
		Range startSize = { 1.0f, 1.0f };		// 発生時の大きさ(幅、m)
		Range endSize = { 1.0f, 1.0f };			// 消える直前の大きさ(幅、m)
		Range rotation = { 0.0f, 0.0f };		// 発生時の回転(度)
		Range rotationSpeed = { 0.0f, 0.0f };	// 回転の速さ(度/秒)

		float spread = 0.0f;			// 飛ぶ向きのばらつき(0で全て同じ向き)
		float upBias = 0.0f;			// 上向きへの偏り
		float gravity = 0.0f;			// 重力(m/秒^2。負にすると上へ昇る)
		float drag = 0.0f;				// 速度の減衰(1/秒)
		float posRadius = 0.0f;			// 発生位置のばらつき(半径、m)
		float offsetY = 0.0f;			// 発生位置の高さの補正
		float stretchRatio = 1.0f;		// Stretch: 長さ = 幅 × この値
		float stretchSpeed = 0.0f;		// Stretch: 長さに足す「速さ × この値」
		int   splitX = 1;				// 連番画像の横の分割数
		int   splitY = 1;				// 連番画像の縦の分割数
		bool  isFrameRandom = false;	// 連番のコマを、発生ごとにランダムで選ぶか
		float frameSpeed = 1.0f;		// 連番を進める速さの倍率
		float growRate = 0.0f;			// 寿命のこの割合の間に、大きさが 0 → 設定値 へ大きくなる(0で無効)
		float fadeStart = 1.0f;			// 寿命のこの割合を過ぎたら、アルファが 0 へ向かう(1で無効)
		bool  isBright = false;			// DrawBrightで描画するか？

		Math::Color startColor = { 1.0f, 1.0f, 1.0f, 1.0f };	// 発生時の色(画像の色に掛け合わせる)
		Math::Color endColor = { 1.0f, 1.0f, 1.0f, 0.0f };		// 消える直前の色(アルファ0で透明になる)

		// 発生依頼か、生きている粒が残っている可能性があるか(false なら更新も描画も不要)
		bool IsActive() const { return !requests.empty() || activeTimer > 0.0f; }
	};

	// ----- 初期化・読み込み -----

	// 4種類のシェーダーを生成する
	bool CreateShaders();

	// JSONを読み込む。読み込み自体に失敗した場合は false(今の定義は変えない)
	bool LoadDefinitions();

	// エフェクト1件ぶんの定義を読み込んで登録する
	void LoadDefinition(const std::string& name, const nlohmann::json& json);

	// JSONの [最小, 最大] / 単一の数値 を読む
	static void ReadRange(const nlohmann::json& json, const char* key, Range& out);

	// JSONの [r, g, b, a] を読む
	static void ReadColor(const nlohmann::json& json, const char* key, Math::Color& out);

	// プール(GPUバッファ)を作る/作り直す(全ての粒が死んだ状態になる)
	bool CreatePool(Definition& def);

	// 定義が持つGPUリソースを解放する
	void ReleaseDefinition(Definition& def);

	// ----- 発生 -----

	// 粒1個ぶんの発生依頼を作る(プールの書き込み先も1つ進める)
	static SpriteSpawnRequest MakeRequest(Definition& def, const Math::Vector3& pos, const Math::Vector3& baseDir, std::optional<float> rotationDeg);

	// ----- 更新 -----

	// 調整用: F5キーで JSON を読み直す
	void UpdateHotReload();

	// 発生依頼をプールへ反映する(依頼がなければ何もしない)
	void DispatchSpawn(ID3D11DeviceContext* pDevCon, Definition& def);

	// プール全体を1フレーム進める
	void DispatchSimulate(ID3D11DeviceContext* pDevCon, const Definition& def, float deltaTime);

	// ----- 描画 -----

	// 光らせる/光らせないエフェクトの片方を描く(DrawUnLit / DrawBright から呼ぶ)
	void Draw(bool isBright);

	// 描画する粒が1つでもあるか
	bool HasActiveEffect(bool isBright) const;

	// 指定した合成方法のエフェクトだけを描く
	void DrawBlend(BlendType blend, bool isBright);

	// この種類の描画設定を定数バッファへ転送する
	void WriteDrawConstants(const Definition& def);

	std::vector<Definition> m_definitions;
	std::unordered_map<std::string, int> m_nameToIndex;

	// 発生依頼をGPUへ転送するための構造化バッファ(SRVのみ、定義ごとに書き換えて使い回す)
	KdBuffer m_requestBuffer;

	KdConstantBuffer<cbSimulate>	m_cbSimulate;
	KdConstantBuffer<cbSpawn>		m_cbSpawn;
	KdConstantBuffer<cbDraw>		m_cbDraw;

	// Compute Shader
	ID3D11ComputeShader* m_CS_Spawn = nullptr;
	ID3D11ComputeShader* m_CS_Simulate = nullptr;

	// 描画用シェーダー
	ID3D11VertexShader* m_VS = nullptr;
	ID3D11PixelShader* m_PS = nullptr;

	bool m_isInitialized = false;

	// F5キーの押しっぱなし判定(JSON再読み込み用)
	bool m_isReloadKey = false;

private:
	SpriteEffectManager() {}
	~SpriteEffectManager() { Release(); }
};
