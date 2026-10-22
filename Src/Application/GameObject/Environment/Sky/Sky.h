#pragma once

class Sky : public KdGameObject
{
public:

	void Init()			override;
	void DrawUnLit()	override;

private:

	// モデルデータ
	std::shared_ptr<KdModelData> m_spModel = nullptr;

};