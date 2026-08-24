#pragma once

#include "SlashTrail.h"

class Player;

class Sword : public KdGameObject
{
public:

	Sword(){}
	~Sword()							override	{}
	void Init()							override;
	void Update()						override;
	void DrawLit()						override;
	void GenerateDepthMapFromLight()	override;
	void DrawEffect()					override;

	void SetPlayer(const std::shared_ptr<Player>& _player)
	{
		m_wpPlayer = _player;
	}

	Math::Vector3 GetTipPos() const;
	Math::Vector3 GetRootPos()const;

	// 攻撃中だけ呼ぶ(Attack::PostUpdate()から)
	void AddTrailPoint();

private:
	std::shared_ptr<KdModelWork> m_spModel = nullptr;

	std::weak_ptr<Player>m_wpPlayer;

	// プレイヤーの右腕のボーン名
	std::string		m_weaponBoneName = "J_Bip_R_Hand";

	// SwordTrailEmitter → SlashTrail(以前の実装をそのまま使用)
	SlashTrail m_trail;
};