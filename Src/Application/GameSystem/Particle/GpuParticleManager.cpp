#include "Framework/KdFramework.h"

#include "GpuParticleManager.h"

bool GpuParticleManager::Init()
{
	if (m_isInitialized) { return true; }

	//-------------------------------------------------
	// パーティクルプール本体(全員"死んでいる"状態=Life:0で初期化)
	//-------------------------------------------------
	std::vector<GpuParticle> initParticles(kMaxParticles);
	// GpuParticleのデフォルト値はLife=0なので、std::vectorのゼロ初期化のままでOK
	// (Math::Vector3のデフォルトコンストラクタも0初期化される)

	D3D11_SUBRESOURCE_DATA srd = { initParticles.data(), 0, 0 };
	if (!m_particlePool.CreateStructuredRW(sizeof(GpuParticle), kMaxParticles, &srd))
	{
		assert(0 && "パーティクルプール作成失敗");
		return false;
	}

	//-------------------------------------------------
	// Spawn用の発生依頼バッファ(最初は最大件数分で確保しておく)
	//-------------------------------------------------
	m_spawnRequestBufferCapacity = kMaxSpawnPerFrame;
	m_spawnRequestBuffer.CreateStructured(sizeof(GpuParticleSpawnRequest), m_spawnRequestBufferCapacity, D3D11_USAGE_DYNAMIC, nullptr);

	m_spawnRequests.reserve(kMaxSpawnPerFrame);

	//-------------------------------------------------
	// 定数バッファ
	//-------------------------------------------------
	m_cbSimulate.Create();
	m_cbSpawn.Create();

	//-------------------------------------------------
	// Compute Shader
	//-------------------------------------------------
	{
#include "GpuParticle_CS_Spawn.shaderInc"
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateComputeShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_CS_Spawn)))
		{
			assert(0 && "Spawn Compute Shader作成失敗");
			Release();
			return false;
		}
	}
	{
#include "GpuParticle_CS_Simulate.shaderInc"
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateComputeShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_CS_Simulate)))
		{
			assert(0 && "Simulate Compute Shader作成失敗");
			Release();
			return false;
		}
	}

	//-------------------------------------------------
	// 描画用シェーダー(VS/PS。頂点バッファを使わずSV_VertexID/SV_InstanceIDのみで完結する)
	//-------------------------------------------------
	{
#include "GpuParticle_VS.shaderInc"
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS)))
		{
			assert(0 && "パーティクルVS作成失敗");
			Release();
			return false;
		}
		// 頂点入力を一切使わない(SV_VertexID/SV_InstanceIDのみ)ためInputLayoutは作成しない
	}
	{
#include "GpuParticle_PS.shaderInc"
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreatePixelShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_PS)))
		{
			assert(0 && "パーティクルPS作成失敗");
			Release();
			return false;
		}
	}

	m_isInitialized = true;
	return true;
}

void GpuParticleManager::Release()
{
	KdSafeRelease(m_CS_Spawn);
	KdSafeRelease(m_CS_Simulate);
	KdSafeRelease(m_VS);
	KdSafeRelease(m_PS);

	m_particlePool.Release();
	m_spawnRequestBuffer.Release();

	m_cbSimulate.Release();
	m_cbSpawn.Release();

	m_isInitialized = false;
}

void GpuParticleManager::SpawnParticles(
	const Math::Vector3& pos, int count,
	const Math::Vector3& velocity, const Math::Vector3& color,
	float radius, float life, float size)
{
	if (count <= 0) { return; }

	// シンプルな疑似乱数(std::rand)でOK。厳密なランダム性は不要なため
	for (int i = 0; i < count; ++i)
	{
		// これ以上受け付けない(1フレームの上限に到達)
		if (m_spawnRequests.size() >= kMaxSpawnPerFrame) { return; }

		GpuParticleSpawnRequest req;

		// posを中心に、半径radius内のランダムな球内オフセットを加える
		Math::Vector3 offset = {
			((float)rand() / RAND_MAX * 2.0f - 1.0f) * radius,
			((float)rand() / RAND_MAX * 2.0f - 1.0f) * radius,
			((float)rand() / RAND_MAX * 2.0f - 1.0f) * radius,
		};

		req.Pos = pos + offset;
		req.Life = life;
		req.Velocity = velocity;
		req.Size = size;
		req.Color = color;

		// リングバッファの次の枠を割り当てる
		req.TargetIndex = m_nextSpawnIndex;
		m_nextSpawnIndex = (m_nextSpawnIndex + 1) % kMaxParticles;

		m_spawnRequests.push_back(req);
	}
}

void GpuParticleManager::Update(float deltaTime)
{
	if (!m_isInitialized) { return; }

	ID3D11DeviceContext* pDevCon = KdDirect3D::Instance().WorkDevContext();

	//===========================================================
	// ① 発生依頼の反映(Spawn Compute Shader)
	//===========================================================
	if (!m_spawnRequests.empty())
	{
		UINT requestCount = (UINT)m_spawnRequests.size();

		// バッファ容量が足りなければ作り直す(通常はkMaxSpawnPerFrameで足りるはず)
		if (requestCount > m_spawnRequestBufferCapacity)
		{
			m_spawnRequestBufferCapacity = requestCount;
			m_spawnRequestBuffer.CreateStructured(sizeof(GpuParticleSpawnRequest), m_spawnRequestBufferCapacity, D3D11_USAGE_DYNAMIC, nullptr);
		}

		m_spawnRequestBuffer.WriteData(m_spawnRequests.data(), sizeof(GpuParticleSpawnRequest) * requestCount);

		m_cbSpawn.Work().RequestCount = requestCount;
		m_cbSpawn.Write();

		pDevCon->CSSetShader(m_CS_Spawn, nullptr, 0);
		pDevCon->CSSetConstantBuffers(0, 1, m_cbSpawn.GetAddress());
		pDevCon->CSSetShaderResources(0, 1, m_spawnRequestBuffer.GetSRVAddress());
		pDevCon->CSSetUnorderedAccessViews(0, 1, m_particlePool.GetUAVAddress(), nullptr);

		// 64スレッド/グループなので、リクエスト数に応じてグループ数を切り上げ計算
		UINT groupCount = (requestCount + 63) / 64;
		pDevCon->Dispatch(groupCount, 1, 1);

		m_spawnRequests.clear();
	}

	//===========================================================
	// ② シミュレーション(Simulate Compute Shader) … 全パーティクル対象
	//===========================================================
	m_cbSimulate.Work().DeltaTime = deltaTime;
	m_cbSimulate.Work().ParticleCount = kMaxParticles;
	m_cbSimulate.Write();

	pDevCon->CSSetShader(m_CS_Simulate, nullptr, 0);
	pDevCon->CSSetConstantBuffers(0, 1, m_cbSimulate.GetAddress());
	pDevCon->CSSetUnorderedAccessViews(0, 1, m_particlePool.GetUAVAddress(), nullptr);

	UINT simGroupCount = (kMaxParticles + 255) / 256;	// 256スレッド/グループ
	pDevCon->Dispatch(simGroupCount, 1, 1);

	//-----------------------------------------------------------
	// CSで使ったUAV/SRV/シェーダーの後始末(次の描画パスに影響を残さないため)
	//-----------------------------------------------------------
	ID3D11UnorderedAccessView* pNullUAV = nullptr;
	pDevCon->CSSetUnorderedAccessViews(0, 1, &pNullUAV, nullptr);
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	pDevCon->CSSetShaderResources(0, 1, &pNullSRV);
	pDevCon->CSSetShader(nullptr, nullptr, 0);
}

void GpuParticleManager::Draw()
{
	if (!m_isInitialized) { return; }

	ID3D11DeviceContext* pDevCon = KdDirect3D::Instance().WorkDevContext();

	// 加算合成(炎・光のエフェクトらしい重なり方)、深度は読むが書かない
	KdShaderManager::Instance().ChangeBlendState(KdBlendState::Add);
	KdShaderManager::Instance().ChangeDepthStencilState(KdDepthStencilState::ZWriteDisable);

	// カリングを無効化して、三角形の頂点順序に関わらず必ず描画されるようにする
	//KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullNone);

	pDevCon->VSSetShader(m_VS, nullptr, 0);
	pDevCon->PSSetShader(m_PS, nullptr, 0);

	// 頂点バッファ・入力レイアウトは使わない(SV_VertexID/SV_InstanceIDのみで完結)
	pDevCon->IASetInputLayout(nullptr);
	pDevCon->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	
	pDevCon->VSSetConstantBuffers(7, 1, KdShaderManager::Instance().GetCameraCBAddress());

	pDevCon->VSSetShaderResources(0, 1, m_particlePool.GetSRVAddress());

	// 6頂点(2三角形=1枚のビルボード) × kMaxParticles体
	pDevCon->DrawInstanced(6, kMaxParticles, 0, 0);

	// 後始末
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	pDevCon->VSSetShaderResources(0, 1, &pNullSRV);

	KdShaderManager::Instance().UndoDepthStencilState();
	KdShaderManager::Instance().UndoBlendState();
}

// ============================================================================
// ★呼び出し側の統合コード例(BaseScene.cpp への追記イメージ)
// ============================================================================
//
// main.cpp の Application::Init() 内、KdShaderManager::Instance().Init() の後あたりに:
//
//     KdGpuParticleManager::Instance().Init();
//
// main.cpp の Application::Release() 内、SceneManager::Instance().Release() の後あたりに:
//
//     KdGpuParticleManager::Instance().Release();
//
// main.cpp の Application::Update() (またはBaseScene::Update()) の中で、
// deltaTimeを使って毎フレーム1回:
//
//     KdGpuParticleManager::Instance().Update(Application::Instance().GetDeltaTime());
//
// BaseScene::Draw() の、既存のBeginBright()/EndBright()ブロックの直後あたりに
// (加算合成の光エフェクトと同じ並びに置くのが自然です):
//
//     KdGpuParticleManager::Instance().Draw();
//
// ============================================================================
