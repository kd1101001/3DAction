#include "DecalManager.h"

#include "../../main.h"

void DecalManager::Init()
{
	m_decalVec.clear();
}

void DecalManager::PreUpdate()
{
	auto decal = m_decalVec.begin();

	while (decal != m_decalVec.end())
	{
		if (decal->alpha <= kAlphaMin)
		{
			decal = m_decalVec.erase(decal);
		}
		else
		{
			++decal;
		}
	}
}

void DecalManager::Update()
{
	if (m_decalVec.empty()) return;

	const float dt = Application::Instance().GetDeltaTime() * 60;

	for (auto& decal : m_decalVec)
	{
		if (decal.aliveFrame > 0.0f)
		{
			decal.aliveFrame -= dt;
			continue;
		}

		decal.alpha -= 0.005f * dt;
		decal.alpha = std::max(kAlphaMin, decal.alpha);
		decal.spPoly->SetColor(Math::Color(1, 1, 1, decal.alpha));
	}
}

void DecalManager::DrawLit()
{
	if (m_decalVec.empty()) return;

	// 半透明合成に切り替える
	KdShaderManager::Instance().ChangeBlendState(KdBlendState::Alpha);

	for (auto& decal : m_decalVec)
	{
		// 描画
		KdShaderManager::Instance().m_StandardShader.DrawPolygon(*decal.spPoly, decal.mWorld);
	}

	// ブレンドスタートを戻す
	KdShaderManager::Instance().UndoBlendState();
}

void DecalManager::AddDecal(const Math::Vector3& pos, const std::shared_ptr<KdTexture>& spTex, float scale)
{
	if (!spTex) return;

	AddDecalInternal(pos, spTex);

	// スケールを設定
	m_decalVec.back().spPoly->SetScale(scale);
}

void DecalManager::AddDecal(const Math::Vector3& pos, const std::shared_ptr<KdTexture>&spTex, const Math::Vector2 & scale)
{
	if (!spTex) return;

	AddDecalInternal(pos, spTex);

	// スケールを設定
	m_decalVec.back().spPoly->SetScale(scale);
}

void DecalManager::AddDecalInternal(const Math::Vector3& pos, const std::shared_ptr<KdTexture>& spTex)
{
	DecalData data;

	// スクエアポリゴンの生成
	data.spPoly = std::make_shared<KdSquarePolygon>(spTex);
	data.spPoly->GetMaterial()->m_alphaMode = "MASK";
	data.spPoly->Set2DObject(false);

	// 座標
	Math::Vector3 _pos = pos;
	_pos.y = 0.01f;

	// 行列作成
	data.mWorld =
		Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(90.0f)) *
		Math::Matrix::CreateTranslation(_pos);

	// ベクターへ追加
	m_decalVec.push_back(data);
}

void DecalManager::Clear()
{
	m_decalVec.clear();
}