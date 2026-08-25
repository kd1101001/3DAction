#pragma once

class Transition : public KdGameObject
{
public:

	void Init()			override;
	void Update()		override;
	void DrawSprite()	override;
	bool IsSceneChange()const;

private:

	// 画像変数
	std::shared_ptr<KdTexture> m_spTex = nullptr;

	// 透明度
	float m_alpha = 0.0f;
	// 透明度の加算
	float m_alphaAdd = 0.0f;

	Math::Color m_color = {};
};