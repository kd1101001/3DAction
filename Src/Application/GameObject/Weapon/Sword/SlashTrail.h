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
};

class SlashTrail {
public:
	bool Init(int maxPoints = 20);
	// 新しい点を追加する(攻撃中に呼ぶ)
	void AddPoint(const XMFLOAT3& tip, const XMFLOAT3& base);
	// 経過時間だけ進める(常に毎フレーム呼ぶ)
	void Update(float deltaTime);
	void Draw(const XMMATRIX& matVP);
	void Clear();

private:
	void RebuildMesh();

	std::vector<TrailPoint>  m_points;
	int                      m_maxPoints = 20;
	float                    m_lifeTime  = 0.3f; // トレイルが消えるまでの秒数

	int						m_activeVerts = 0;	// 実際に書き込んだ頂点数

	// Init()が最後まで成功したかどうか
	bool m_isInitialized = false;

	ComPtr<ID3D11Buffer>		  m_cbScene;
	ComPtr<ID3D11Buffer>          m_vertexBuffer;
	ComPtr<ID3D11VertexShader>    m_vs;
	ComPtr<ID3D11PixelShader>     m_ps;
	ComPtr<ID3D11InputLayout>     m_inputLayout;
	ComPtr<ID3D11BlendState>      m_blendState; // 加算合成用
	ComPtr<ID3D11RasterizerState> m_rasterizerState;
};