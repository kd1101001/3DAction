#include "ArrowManager.h"

#include "Arrow.h"

#include "AssetManager.h"

#include "../../Character/Player/Player.h"

#include "../../../main.h"

ArrowManager::ArrowManager()
{

}

ArrowManager::~ArrowManager()
{
	KdSafeDelete(m_pCS_Arrow);
}

void ArrowManager::Init()
{
	m_spModel = std::make_shared<KdModelData>();
	m_spModel->Load(ASSET_MGR.GetFilePath("Arrow"));

	// 矢の最大本数を確保
//	m_arrowVec.resize(kMaxArrowNum);
//
//	// バッファ作成
//	m_arrowBuffer.CreateStructuredRW(sizeof(sbArrow), kMaxArrowNum, nullptr);
//
//	// 移動計算用CS読み込み
//	{
//#include "Shader/Arrow_CS.shaderInc"
//
//		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateComputeShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_pCS_Arrow)))
//		{
//			assert(0 && "矢移動CS作成失敗");
//		}
//	}
//
//	m_cbDeltaTime.Create();
}

void ArrowManager::PreUpdate()
{
	auto it = m_arrowVec.begin();

	while (it != m_arrowVec.end())
	{
		if ((*it)->IsExpired())
		{
			it = m_arrowVec.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void ArrowManager::Update()
{
	if (m_arrowVec.size() < kMaxArrowNum - 1)
	{
		m_shotTimer += Application::Instance().GetDeltaTime() * 60;
	}

	if (m_shotTimer >= kShotInterval)
	{
		m_shotTimer = 0.0f;
		for (int i = 0;i < 15;++i)
		{
			ShotArrow();
		}
	}

	for (auto& arrow : m_arrowVec)
	{
		arrow->Update();
	}
	//WriteArrowBuffer();
	//DispatchDeltaTime();
}

void ArrowManager::DrawLitMDInstanced()
{
	if (m_arrowVec.empty()) return;

	std::vector<Math::Matrix> mWorldVec;
	mWorldVec.reserve(m_arrowVec.size());
	
	for (auto& arrow : m_arrowVec)
	{
		mWorldVec.push_back(arrow->GetMatrix());
	}

	KdShaderManager::Instance().m_StandardShader.DrawModelInstanced
	(
		m_spModel,
		mWorldVec
	);
}

void ArrowManager::ReadData(void* pDstData, UINT size)
{

}

void ArrowManager::ShotArrow()
{
	auto spPlayer = m_wpPlayer.lock();
	if (!spPlayer)return;

	Math::Vector3 nearPlayerPos = spPlayer->GetPos();
	nearPlayerPos +=
	{
		KdRandom::GetFloat(-5, 5),
		KdRandom::GetFloat(-5, 5),
		KdRandom::GetFloat(-5, 5)
	};

	m_spArrow = std::make_shared<Arrow>();
	m_spArrow->Init();
	m_spArrow->Shot({ 65,10,28 }, nearPlayerPos);
	m_arrowVec.push_back(m_spArrow);
}

void ArrowManager::WriteArrowBuffer()
{
	// データをGPUバッファへ転送する
	//m_arrowBuffer.WriteData(m_arrowVec.data(), sizeof(sbArrow) * kMaxArrowNum);
}

void ArrowManager::DispatchDeltaTime()
{
	//ID3D11DeviceContext* pContext = KdDirect3D::Instance().WorkDevContext();

	//// 定数バッファへ書き込む
	//m_cbDeltaTime.Work().DeltaTime = Application::Instance().GetDeltaTime() * 60;
	//m_cbDeltaTime.Write();

	//pContext->CSSetShader(m_pCS_Arrow, nullptr, 0);
	//pContext->CSSetConstantBuffers(0, 1, m_cbDeltaTime.GetAddress());
	//pContext->CSSetUnorderedAccessViews(0, 1, m_arrowBuffer.GetUAVAddress(), nullptr);

	//UINT groupCount = (kMaxArrowNum + 63) / 64;
	//pContext->Dispatch(groupCount, 1, 1);

	//// UAV解除
	//ID3D11UnorderedAccessView* pNullUAV = nullptr;
	//pContext->CSSetUnorderedAccessViews(0, 1, &pNullUAV, nullptr);
	//pContext->CSSetShader(nullptr, nullptr, 0);
}
