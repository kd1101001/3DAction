#include "SlashTrail.h"

#include <d3dcompiler.h>
#pragma comment(lib, "d3dcompiler.lib")

#include "../../../main.h"

// --------------------------------------------
// static共有リソースの実体（定義）
// --------------------------------------------
bool                          SlashTrail::m_isSharedInit = false;
ComPtr<ID3D11VertexShader>    SlashTrail::m_vs;
ComPtr<ID3D11PixelShader>     SlashTrail::m_ps;
ComPtr<ID3D11InputLayout>     SlashTrail::m_inputLayout;
ComPtr<ID3D11BlendState>      SlashTrail::m_blendState;
ComPtr<ID3D11RasterizerState> SlashTrail::m_rasterizerState;

bool SlashTrail::Init()
{
	m_isInitialized = false;

	// 寿命の間に追加される点の数 + 余裕
	m_maxPoints = static_cast<int>(kLifeTime * Application::Instance().GetMaxFPS()) + kPointMargin;

	auto* dev = KdDirect3D::Instance().WorkDev();

	// --- 頂点バッファ作成（DYNAMIC） ---
	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = sizeof(TrailVertex) * m_maxPoints * m_CurveSubdivisions * 2; // tip+base
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	if (FAILED(dev->CreateBuffer(&bd, nullptr, &m_vertexBuffer))) return false;

	D3D11_BUFFER_DESC cbd = {};
	cbd.Usage = D3D11_USAGE_DYNAMIC;
	cbd.ByteWidth = sizeof(CbScene);
	cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	dev->CreateBuffer(&cbd, nullptr, &m_cbScene);

	// --- シェーダー・パイプラインステートは初回のみ生成し、以降は共有 ---
	if (!m_isSharedInit)
	{
		if (!SharedResourcesInit())
		{
			return false;
		}
		m_isSharedInit = true;
	}

	m_isInitialized = true;
	return true;
}

void SlashTrail::AddPoint(const XMFLOAT3& tip, const XMFLOAT3& base)
{
	if (!m_isInitialized) return;

	TrailPoint newPt;
	newPt.tip = tip;
	newPt.base = base;
	newPt.age = 0.0f;
	m_points.insert(m_points.begin(), newPt);

	if ((int)m_points.size() > m_maxPoints) {
		m_points.resize(m_maxPoints);
	}
	m_isDirty = true;

	RebuildMesh();
}

void SlashTrail::Update(float deltaTime)
{
	if (!m_isInitialized) return;
	if (m_points.empty()) return;	// 点が無ければ何もしない(軽量化)

	for (auto& p : m_points) {
		p.age += deltaTime / m_lifeTime;
	}

	m_points.erase(
		std::remove_if(m_points.begin(), m_points.end(),
			[](const TrailPoint& p) { return p.age >= 1.0f; }),
		m_points.end()
	);

	RebuildMesh();
}

void SlashTrail::Draw(const XMMATRIX& matVP)
{
	if (!m_isInitialized) return;
	if (m_activeVerts < 4) return; // 最低2点（4頂点）必要

	auto* ctx = KdDirect3D::Instance().WorkDevContext();

	// 独自のRSSetState/OMSetBlendStateではなく、
	// KdShaderManagerの管理下にあるステートを使う(スタックで正しく復元される)
	KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullNone);
	KdShaderManager::Instance().ChangeBlendState(KdBlendState::Add);
	KdShaderManager::Instance().ChangeDepthStencilState(KdDepthStencilState::ZWriteDisable);

	D3D11_MAPPED_SUBRESOURCE mapped;
	ctx->Map(m_cbScene.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	CbScene cb;
	cb.matVP = XMMatrixTranspose(matVP);
	cb.tipColor = m_tipColor;
	cb.baseColor = m_baseColor;
	memcpy(mapped.pData, &cb, sizeof(cb));
	ctx->Unmap(m_cbScene.Get(), 0);
	ctx->VSSetConstantBuffers(1, 1, m_cbScene.GetAddressOf());

	// KdShaderManager経由でセットする(キャッシュを正しく更新させる)
	if (KdShaderManager::Instance().SetVertexShader(m_vs.Get()))
	{
		ctx->IASetInputLayout(m_inputLayout.Get());
	}
	KdShaderManager::Instance().SetPixelShader(m_ps.Get());

	// 頂点バッファをセット
	UINT stride = sizeof(TrailVertex);
	UINT offset = 0;
	ctx->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);

	// TRIANGLE_STRIP で描画
	ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	ctx->Draw(m_activeVerts, 0);

	// 全てUndoで元の状態に復元する
	KdShaderManager::Instance().UndoPixelShader();
	KdShaderManager::Instance().UndoInputLayout();
	KdShaderManager::Instance().UndoVertexShader();

	// Undo系で正しく元の状態に戻す
	KdShaderManager::Instance().UndoDepthStencilState();
	KdShaderManager::Instance().UndoBlendState();
	KdShaderManager::Instance().UndoRasterizerState();
}

void SlashTrail::Clear()
{
	m_points.clear();
	m_activeVerts = 0;
}

void SlashTrail::RebuildMesh()
{
	if (m_points.size() < 2) {
		m_activeVerts = 0;
		return;
	}

	int n = (int)m_points.size();

	// 曲線上のサンプリング点を集める配列
	std::vector<XMFLOAT3> curveTipPoints;
	std::vector<XMFLOAT3> curveBasePoints;
	std::vector<float>    curveAlphas;

	// 最初の点はそのまま追加(曲線の始点)
	curveTipPoints.push_back(m_points[0].tip);
	curveBasePoints.push_back(m_points[0].base);
	curveAlphas.push_back(1.0f - 0.0f); // 元の計算式(1-t)のt=0相当

	for (int i = 0; i < n - 1; ++i)
	{
		// 区間の前後の点(端では同じ点を複製して代用する)
		const TrailPoint& pPrev = (i - 1 >= 0) ? m_points[i - 1] : m_points[i];
		const TrailPoint& p0 = m_points[i];
		const TrailPoint& p1 = m_points[i + 1];
		const TrailPoint& pNext = (i + 2 < n) ? m_points[i + 2] : m_points[i + 1];

		float alpha0 = 1.0f - (float)i / (n - 1);
		float alpha1 = 1.0f - (float)(i + 1) / (n - 1);

		AppendCurveSegment(curveTipPoints, curveBasePoints, curveAlphas, pPrev, p0, p1, pNext, alpha0, alpha1);
	}

	// ----- ここから先は、直線版とほぼ同じ組み立て処理 -----
	std::vector<TrailVertex> verts;
	int sampledCount = (int)curveTipPoints.size();

	for (int i = 0; i < sampledCount; ++i)
	{
		float t = (float)i / (sampledCount - 1);

		TrailVertex vTip;
		vTip.pos = curveTipPoints[i];
		vTip.uv = { t, 0.0f };
		vTip.alpha = curveAlphas[i];

		TrailVertex vBase;
		vBase.pos = curveBasePoints[i];
		vBase.uv = { t, 1.0f };
		vBase.alpha = curveAlphas[i];

		verts.push_back(vTip);
		verts.push_back(vBase);
	}

	m_activeVerts = (int)verts.size();

	D3D11_MAPPED_SUBRESOURCE mapped;
	KdDirect3D::Instance().WorkDevContext()->Map(
		m_vertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	memcpy(mapped.pData, verts.data(), sizeof(TrailVertex) * verts.size());
	KdDirect3D::Instance().WorkDevContext()->Unmap(m_vertexBuffer.Get(), 0);
}

XMFLOAT3 SlashTrail::EvalCubicBezier(const XMFLOAT3& p0, const XMFLOAT3& p1, const XMFLOAT3& p2, const XMFLOAT3& p3, float t)
{
	float u = 1.0f - t;
	float uu = u * u;
	float uuu = uu * u;
	float tt = t * t;
	float ttt = tt * t;

	XMFLOAT3 result;
	result.x = uuu * p0.x + 3 * uu * t * p1.x + 3 * u * tt * p2.x + ttt * p3.x;
	result.y = uuu * p0.y + 3 * uu * t * p1.y + 3 * u * tt * p2.y + ttt * p3.y;
	result.z = uuu * p0.z + 3 * uu * t * p1.z + 3 * u * tt * p2.z + ttt * p3.z;
	return result;
}

void SlashTrail::AppendCurveSegment(std::vector<XMFLOAT3>& outTipPoints, std::vector<XMFLOAT3>& outBasePoints, std::vector<float>& outAlphas, const TrailPoint& pPrev, const TrailPoint& p0, const TrailPoint& p1, const TrailPoint& pNext, float alpha0, float alpha1)
{
	// Catmull-Rom制御点 → ベジェ制御点への変換(標準的な変換式)
	auto toBezierControl = [](const XMFLOAT3& prev, const XMFLOAT3& cur, const XMFLOAT3& next, bool isFirst) -> XMFLOAT3
		{
			// cur地点での接線方向 = (next - prev) / 6 (Catmull-Rom -> Bezier変換の係数)
			float sign = isFirst ? 1.0f : -1.0f;
			XMFLOAT3 result;
			result.x = cur.x + sign * (next.x - prev.x) / 6.0f;
			result.y = cur.y + sign * (next.y - prev.y) / 6.0f;
			result.z = cur.z + sign * (next.z - prev.z) / 6.0f;
			return result;
		};

	XMFLOAT3 tipC1 = toBezierControl(pPrev.tip, p0.tip, p1.tip, true);
	XMFLOAT3 tipC2 = toBezierControl(p0.tip, p1.tip, pNext.tip, false);

	XMFLOAT3 baseC1 = toBezierControl(pPrev.base, p0.base, p1.base, true);
	XMFLOAT3 baseC2 = toBezierControl(p0.base, p1.base, pNext.base, false);

	// 区間をm_curveSubdivisions個に分割して曲線上の点をサンプリングする
	// (i=0は前の区間の終点と重複するので1から開始)
	for (int i = 1; i <= m_CurveSubdivisions; ++i)
	{
		float t = (float)i / (float)m_CurveSubdivisions;

		outTipPoints.push_back(EvalCubicBezier(p0.tip, tipC1, tipC2, p1.tip, t));
		outBasePoints.push_back(EvalCubicBezier(p0.base, baseC1, baseC2, p1.base, t));
		outAlphas.push_back(alpha0 + (alpha1 - alpha0) * t); // 透明度は素直に線形補間
	}
}

bool SlashTrail::SharedResourcesInit()
{
	auto* dev = KdDirect3D::Instance().WorkDev();

	// --- 頂点シェーダー・InputLayout ---
	Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
	Microsoft::WRL::ComPtr<ID3DBlob> vsErrorBlob;
	HRESULT hrVS = D3DCompileFromFile(
		L"Src/Application/GameObject/Weapon/Sword/SlashTrail_VS.hlsl", nullptr, nullptr,
		"main", "vs_5_0", 0, 0, &vsBlob, &vsErrorBlob);

	if (FAILED(hrVS)) {
		if (vsErrorBlob) {
			// ★一時デバッグ: メッセージボックスで確実に表示する
			MessageBoxA(nullptr, (char*)vsErrorBlob->GetBufferPointer(), "VSコンパイルエラー", MB_OK);
			OutputDebugStringA((char*)vsErrorBlob->GetBufferPointer());
		}
		else
		{
			// ★追加: vsErrorBlobがnullの場合(ファイルが見つからない等)の原因も分かるようにする
			char buf[256];
			sprintf_s(buf, "hr=0x%08X (エラーメッセージなし。ファイルパスが見つからない可能性)", hrVS);
			MessageBoxA(nullptr, buf, "VSコンパイルエラー", MB_OK);
		}
		OutputDebugStringA("VS コンパイル失敗\n");
		return false;
	}

	dev->CreateVertexShader(vsBlob->GetBufferPointer(),
		vsBlob->GetBufferSize(), nullptr, &m_vs);

	D3D11_INPUT_ELEMENT_DESC layout[] = {
	{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	{ "TEXCOORD", 1, DXGI_FORMAT_R32_FLOAT,        0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	//  ↑ "ALPHA" → "TEXCOORD" index 1 に変更
	};
	dev->CreateInputLayout(layout, 3,
		vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &m_inputLayout);

	// --- ピクセルシェーダー ---
	Microsoft::WRL::ComPtr<ID3DBlob> psBlob;
	Microsoft::WRL::ComPtr<ID3DBlob> psErrorBlob;
	HRESULT hrPS = D3DCompileFromFile(
		L"Src/Application/GameObject/Weapon/Sword/SlashTrail_PS.hlsl", nullptr, nullptr,
		"main", "ps_5_0", 0, 0, &psBlob, &psErrorBlob);

	if (FAILED(hrPS)) {
		if (psErrorBlob) {
			OutputDebugStringA((char*)psErrorBlob->GetBufferPointer());
		}
		OutputDebugStringA("PS コンパイル失敗\n");
		return false;
	}

	dev->CreatePixelShader(psBlob->GetBufferPointer(),
		psBlob->GetBufferSize(), nullptr, &m_ps);

	// --- 加算合成ブレンドステート ---
	D3D11_BLEND_DESC blendDesc = {};
	blendDesc.RenderTarget[0].BlendEnable = TRUE;
	blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
	blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
	dev->CreateBlendState(&blendDesc, &m_blendState);

	D3D11_RASTERIZER_DESC rsDesc = {};
	rsDesc.FillMode = D3D11_FILL_SOLID;
	rsDesc.CullMode = D3D11_CULL_NONE;  // 両面描画
	rsDesc.FrontCounterClockwise = FALSE;
	dev->CreateRasterizerState(&rsDesc, &m_rasterizerState);

	return true;
}
