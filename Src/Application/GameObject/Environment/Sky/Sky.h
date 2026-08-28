#pragma once

class Sky : public KdGameObject
{
public:

	void Init()			override;
	void Update()		override;
	void DrawUnLit()	override;

	void SetPlayer(const std::shared_ptr<KdGameObject>& _player)
	{
		m_wpPlayer = _player;
	}

private:

	// モデルデータ
	std::shared_ptr<KdModelData> m_spModel = nullptr;

	std::weak_ptr<KdGameObject> m_wpPlayer;

	// 座標
	Math::Vector3 m_pos = {};

	// 回転角度
	float m_angle = 0.0f;

};