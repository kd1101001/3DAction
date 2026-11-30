#pragma once

using namespace DirectX;
using Microsoft::WRL::ComPtr;

// トレイル1点分のデータ（刀の根元と先端）
struct TrailPoint {
	XMFLOAT3 tip;   // 刀先
	XMFLOAT3 base;  // 刀根元
	float    age;   // 経過時間（0=最新、1=最古）
};

// 頂点レイアウト
struct TrailVertex {
	XMFLOAT3 pos;
	XMFLOAT2 uv;
	float    alpha; // 古いほど0に近づく
};

struct CbScene {
	XMMATRIX matVP;
	XMFLOAT4 tipColor;   // 刀先側の色(rgb)と不透明度(a)
	XMFLOAT4 baseColor;  // 根元側の色(rgb)と不透明度(a)
};

class SlashTrail {
public:
	bool Init();
	// 新しい点を追加する(攻撃中に呼ぶ)
	void AddPoint(const XMFLOAT3& tip, const XMFLOAT3& base);
	// 経過時間だけ進める(常に毎フレーム呼ぶ)
	void Update(float deltaTime);
	void Draw(const XMMATRIX& matVP);
	void Clear();
	// 軌跡の色。先端と根元の色の間をなめらかにつなぐ(a は不透明度)
	void SetColor(const XMFLOAT4& tip, const XMFLOAT4& base) { m_tipColor = tip; m_baseColor = base; }

private:
	void RebuildMesh();

	// ベジェ曲線補間関連
	// Catmull-Rom用の制御点からキュビックベジェを評価する
	static XMFLOAT3 EvalCubicBezier(const XMFLOAT3& p0, const XMFLOAT3& p1, const XMFLOAT3& p2, const XMFLOAT3& p3, float t);

	// 4点(前後の点を含む)からCatmull-Rom→ベジェの制御点を計算し、指定した分割数で曲線上の点を追加する
	void AppendCurveSegment(
		std::vector<XMFLOAT3>& outTipPoints, std::vector<XMFLOAT3>& outBasePoints, std::vector<float>& outAlphas,
		const TrailPoint& pPrev, const TrailPoint& p0, const TrailPoint& p1, const TrailPoint& pNext,
		float alpha0, float alpha1);

	// 1区間を何分割して曲線を描くか(多いほど滑らかだが頂点数が増える)
	static constexpr int m_CurveSubdivisions = 10;

	// 軌跡が消えるまでの時間(秒)。fpsに関わらず固定。120fpsで20点だった頃の見た目に合わせた値
	static constexpr float kLifeTime = 0.17f;
	// 点の数の余裕(フレーム時間が整数ミリ秒に丸められ、実際の上限fpsが設定より少し高くなるため)
	static constexpr int   kPointMargin = 4;

	std::vector<TrailPoint> m_points;
	int                     m_maxPoints = 20;
	float                   m_lifeTime = 0.2f; // トレイルが消えるまでの秒数

	int						m_activeVerts = 0;	// 実際に書き込んだ頂点数
	bool					m_isDirty = false;

	// 軌跡の色(既定: 先端は白、根元は青)
	XMFLOAT4				 m_tipColor = { 1.0f, 1.0f, 1.0f, 1.0f };
	XMFLOAT4				 m_baseColor = { 0.25f, 0.6f, 1.0f, 0.35f };

	// Init()が最後まで成功したかどうか
	bool m_isInitialized = false;

	// --------------------------------------------
	// 
	// インスタンスごとに内容が変わるリソース
	// 
	// --------------------------------------------
	ComPtr<ID3D11Buffer>		  m_cbScene;
	ComPtr<ID3D11Buffer>          m_vertexBuffer;

	// --------------------------------------------
	// 
	// 全SlashTrailインスタンスで共有するシェーダーリソース
	// 処理が重いため一度だけコンパイルする
	// 
	// --------------------------------------------
	static bool							 m_isSharedInit;
	static ComPtr<ID3D11VertexShader>    m_vs;
	static ComPtr<ID3D11PixelShader>     m_ps;
	static ComPtr<ID3D11InputLayout>     m_inputLayout;
	static ComPtr<ID3D11BlendState>      m_blendState; // 加算合成用
	static ComPtr<ID3D11RasterizerState> m_rasterizerState;

	// 共有リソースの生成（初回のみ）
	static bool SharedResourcesInit();
};