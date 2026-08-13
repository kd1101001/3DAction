#include "SlashTrail.h"

#include <d3dcompiler.h>
#pragma comment(lib, "d3dcompiler.lib")

bool SlashTrail::Init(int maxPoints)
{
	m_isInitialized = false;

	m_maxPoints = maxPoints;

	auto* dev = KdDirect3D::Instance().WorkDev();

	// --- 頂点バッファ作成（DYNAMIC） ---
	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = sizeof(TrailVertex) * maxPoints * 2; // tip+base
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	if (FAILED(dev->CreateBuffer(&bd, nullptr, &m_vertexBuffer))) return false;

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


	D3D11_BUFFER_DESC cbd = {};
	cbd.Usage = D3D11_USAGE_DYNAMIC;
	cbd.ByteWidth = sizeof(CbScene);
	cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	dev->CreateBuffer(&cbd, nullptr, &m_cbScene);

	D3D11_RASTERIZER_DESC rsDesc = {};
	rsDesc.FillMode = D3D11_FILL_SOLID;
	rsDesc.CullMode = D3D11_CULL_NONE;  // 両面描画
	rsDesc.FrontCounterClockwise = FALSE;
	dev->CreateRasterizerState(&rsDesc, &m_rasterizerState);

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

	D3D11_MAPPED_SUBRESOURCE mapped;
	ctx->Map(m_cbScene.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	CbScene cb;
	cb.matVP = XMMatrixTranspose(matVP);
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

	std::vector<TrailVertex> verts;
	int n = (int)m_points.size();

	for (int i = 0; i < n; i++) {
		float t = (float)i / (n - 1);
		float alpha = 1.0f - t;

		TrailVertex vTip;
		vTip.pos = m_points[i].tip;
		vTip.uv = { t, 0.0f };
		vTip.alpha = alpha;

		TrailVertex vBase;
		vBase.pos = m_points[i].base;
		vBase.uv = { t, 1.0f };
		vBase.alpha = alpha;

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