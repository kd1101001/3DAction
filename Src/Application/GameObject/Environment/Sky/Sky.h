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

	// 回転角度
	float m_angle = 0.0f;

};