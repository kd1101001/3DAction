#pragma once

class Sky : public KdGameObject
{
public:

	void Init()			override;
	void Update()		override;
	void DrawUnLit()	override;

private:

	// モデルデータ
	std::shared_ptr<KdModelData> m_spModel = nullptr;

	// 座標
	Math::Vector3 m_pos = {};

	// 回転角度
	float m_angle = 0.0f;

};