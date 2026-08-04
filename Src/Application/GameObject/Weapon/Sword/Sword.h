#pragma once

class Player;

class Sword : public KdGameObject
{
public:

	Sword(){}
	~Sword()		override	{}
	void Init()		override;
	void Update()	override;
	void DrawLit()	override;

	void SetPlayer(const std::shared_ptr<Player>& _player)
	{
		m_wpPlayer = _player;
	}

	Math::Vector3 GetTipPos() const;

private:
	std::shared_ptr<KdModelWork> m_spModel = nullptr;

	std::weak_ptr<Player>m_wpPlayer;

	// プレイヤーの右腕のボーン名
	std::string		m_weaponBoneName = "J_Bip_R_Hand";
};