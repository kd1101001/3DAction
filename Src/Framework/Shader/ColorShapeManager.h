#pragma once

struct SphereData
{
	float			radius		= 0;
	float			baseRadius	= 0;
};

struct BoxData
{
	float			width		= 0;
	float			depth		= 0;
	float			baseDepth	= 0;
	Math::Matrix	mRotYMat	= Math::Matrix::Identity;
};

struct ColorShapeData
{
	Math::Vector3	pos = Math::Vector3::Zero;
	int				id  = 0;

	std::variant<SphereData, BoxData> shapeData;
};

class ColorShapeManager
{
public:

	static ColorShapeManager& Instance()
	{
		static ColorShapeManager instance;
		return instance;
	}

	// カラースフィアを追加する
	// 戻り値     : 手動で消したい場合にRemoveSphereへ渡すID
	int AddSphere(const Math::Vector3& pos, float baseRadius);

	// カラースフィアを追加する
	// 戻り値     : 手動で消したい場合にRemoveSphereへ渡すID
	int AddBox(const Math::Vector3& pos, float width, float baseDepth, const Math::Matrix& mRotYMat);

	// IDを指定してカラーシェイプを消す
	void RemoveShape(int id);

	// 現在有効な座標一覧をシェーダーへ転送する
	void Update();

	void SetSphereRadius(int id, float radius);
	void SetBoxDepth(int id, float depth);

	void Clear();

private:
	ColorShapeManager() {}
	~ColorShapeManager() {}

	ColorShapeManager(const ColorShapeManager&) = delete;
	ColorShapeManager& operator=(const ColorShapeManager&) = delete;

	std::vector<ColorShapeData> m_shapes;

	int m_nextId = 1;
};