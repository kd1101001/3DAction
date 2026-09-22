#pragma once

struct ColorSphereParam
{
	Math::Vector3	pos;
	float			radius;
	float			baseRadius;
	int				id = 0;
};

class ColorSphereManager
{
public:

	static ColorSphereManager& Instance()
	{
		static ColorSphereManager instance;
		return instance;
	}

	// カラースフィアを追加する
	// 戻り値     : 手動で消したい場合にRemoveSphereへ渡すID
	int AddSphere(const Math::Vector3& _pos, float baseRadius);

	// IDを指定してカラースフィアを消す
	void RemoveSphere(int _id);

	// 現在有効な座標一覧をシェーダーへ転送する
	void Update();

	void SetRadius(int id, float radius);

	void Clear();

private:
	ColorSphereManager() {}
	~ColorSphereManager() {}

	ColorSphereManager(const ColorSphereManager&) = delete;
	ColorSphereManager& operator=(const ColorSphereManager&) = delete;

	std::vector<ColorSphereParam> m_spheres;

	int m_nextId = 1;
};