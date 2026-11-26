#pragma once

class MapObject;
class TPSCamera;

class TorchManager : public KdGameObject
{
public:

	TorchManager() {}
	~TorchManager() {}

	void Init()		override;
	void Update()	override;

	void SetTarget(const std::shared_ptr<TPSCamera>& spTarget) { m_wpTarget = spTarget; }

private:

	struct FireData
	{
		Math::Vector3	pos			= Math::Vector3::Zero;
		float			coolTime	= 0.0f;
	};
	std::vector<FireData> m_fireDatas{};

	std::weak_ptr<TPSCamera> m_wpTarget{};

};