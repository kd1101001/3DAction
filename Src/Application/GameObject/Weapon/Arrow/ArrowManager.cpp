#include "ArrowManager.h"

#include "Arrow.h"

#include "AssetManager.h"

#include "../../../../Framework/Shader/ColorShapeManager.h"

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
	if (m_isPlay)
	{
		if (m_arrowVec.size() < kMaxArrowNum - 1)
		{
			m_shotTimer += Application::Instance().GetDeltaTime() * 60;
		}

		if (m_shotTimer >= kShotInterval)
		{
			m_shotTimer = 0.0f;
			ShotArrowGroup();
		}

		for (auto& arrow : m_arrowVec)
		{
			arrow->Update();
		}

		UpdateColorSpheres();
	}
	ColorShapeManager::Instance().Update();

	//WriteArrowBuffer();
	//DispatchDeltaTime();
}

void ArrowManager::ShotArrowGroup()
{
	auto spPlayer = m_wpPlayer.lock();
	if (!spPlayer) return;

	int groupId = m_nextGroupId++;

	Math::Vector3 spherePos = spPlayer->GetPos();
	spherePos +=
	{
		(float)KdRandom::GetInt(-4, 4) * 5,
		0,
		(float)KdRandom::GetInt(-4, 4) * 5
	};

	// 着弾予測地点(プレイヤー座標)にカラースフィアを登録。矢が全部着弾するまで手動で消す
	int sphereId = ColorShapeManager::Instance().AddSphere(spherePos, 3.0f);

	m_activeGroups.push_back({ groupId, sphereId });

	m_isEffect = true;

	for (int i = 0; i < 30; ++i)
	{
		if (i == 0)
		{
			auto spArrow = ShotArrow(groupId, spherePos, m_isEffect);
			m_activeGroups.back().wpArrow = spArrow;
			m_activeGroups.back().startPos = spArrow->GetPos();
			m_activeGroups.back().startPos.y = 0;
			m_activeGroups.back().targetPos = spherePos;
			m_activeGroups.back().targetPos.y = 0;

			// 初期値からカラースフィアまでの距離を計算
			const Math::Vector3 calcDistance = m_activeGroups.back().targetPos - m_activeGroups.back().startPos;
			m_activeGroups.back().distance = calcDistance.Length();
		}
		else
		{
			ShotArrow(groupId, spherePos, m_isEffect);
		}

		m_isEffect = false;
	}
}

std::shared_ptr<Arrow> ArrowManager::ShotArrow(int groupId, const Math::Vector3& targetPos, bool isEffect)
{
	Math::Vector3 pos = targetPos;
	if (!isEffect)
	{
		pos +=
		{
			KdRandom::GetFloat(-3, 3),
			KdRandom::GetFloat(-3, 3),
			KdRandom::GetFloat(-3, 3)
		};
	}

	const int i = KdRandom::GetInt(0, kInitPosNum - 1);
	Math::Vector3 InitPos = kArrowInitPos[i];

	m_spArrow = std::make_shared<Arrow>();
	m_spArrow->Init();
	m_spArrow->SetGroupId(groupId);
	m_spArrow->Shot(InitPos, pos);
	m_spArrow->SetEffect(isEffect);
	m_arrowVec.push_back(m_spArrow);
	return m_spArrow;
}

void ArrowManager::UpdateColorSpheres()
{
	auto itr = m_activeGroups.begin();

	while (itr != m_activeGroups.end())
	{
		int groupId = itr->groupId;

		bool isFlying = false;

		auto arrow = m_arrowVec.begin();

		while (arrow != m_arrowVec.end())
		{
			if ((*arrow)->GetGroupId() == groupId)
			{
				if ((*arrow)->IsExpired())
				{
					isFlying = false;
				}
				else
				{
					isFlying = true;
					break;
				}
			}
			++arrow;
		}

		if (!isFlying)
		{
			ColorShapeManager::Instance().RemoveShape(itr->sphereId);
			itr = m_activeGroups.erase(itr);
		}
		else
		{
			UpdateCalcDistance(itr);

			++itr;
		}
	}
}

void ArrowManager::UpdateCalcDistance(std::vector<ArrowGroup>::iterator itr)
{
	if (itr->wpArrow.expired()) return;

	// 矢の座標を取得
	itr->nowPos = itr->wpArrow.lock()->GetPos();
	itr->nowPos.y = 0;

	// 現在の距離を取得
	Math::Vector3 calcDistance = itr->targetPos - itr->nowPos;
	float nowDistance = calcDistance.Length();

	// 割合を取得
	itr->ratio = std::clamp((itr->distance - nowDistance) / itr->distance, 0.001f, 1.0f);

	float radius = 3.0f * itr->ratio;

	ColorShapeManager::Instance().SetSphereRadius(itr->sphereId, radius);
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

	KdShaderManager::Instance().m_StandardShader.DrawStaticModelInstanced
	(
		m_spModel,
		mWorldVec
	);
}

void ArrowManager::SetPlayFlg(bool isPlay)
{
	m_isPlay = isPlay;
}

void ArrowManager::Clear()
{
	m_arrowVec.clear();
	m_activeGroups.clear();
	ColorShapeManager::Instance().Clear();
}

void ArrowManager::ReadData(void* pDstData, UINT size)
{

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
