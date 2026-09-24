#pragma once

struct DecalData
{
	std::shared_ptr<KdSquarePolygon>	spPoly = nullptr;
	Math::Matrix						mWorld = Math::Matrix::Identity;
	float								alpha  = 1.0f;
	float								aliveFrame = 60.0f;
};

class DecalManager
{
public:
	DecalManager() {}
	~DecalManager() {}

	void Init();
	void PreUpdate();
	void Update();
	void DrawLit();
	
	void AddDecal(const Math::Vector3& pos, const std::shared_ptr<KdTexture>& spTex, float scale = 1.0f);
	void AddDecal(const Math::Vector3& pos, const std::shared_ptr<KdTexture>& spTex, const Math::Vector2& scale = { 1.0f,1.0f });

	void Clear();

private:

	void AddDecalInternal(const Math::Vector3& pos, const std::shared_ptr<KdTexture>& spTex);

	// 透明度の最小値
	static constexpr float kAlphaMin = 0.0f;

	// デカールのベクター
	std::vector<DecalData> m_decalVec = {};

public:

	static DecalManager& Instance()
	{
		static DecalManager instance;
		return instance;
	}

};