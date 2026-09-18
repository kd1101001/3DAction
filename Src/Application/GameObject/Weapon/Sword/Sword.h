#pragma once

#include "SlashTrail.h"

class AnimationObject;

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

	void SetOwner(const std::shared_ptr<AnimationObject>& owner);
	void SetParam(const std::string& modelName, const std::string& handBonName, const Math::Matrix& mOffsetWorld);

	Math::Vector3 GetTipPos() const;
	Math::Vector3 GetRootPos()const;

	// 攻撃中だけ呼ぶ(Attack::PostUpdate()から)
	void AddTrailPoint();

private:
	std::shared_ptr<KdModelData> m_spModel = nullptr;

	std::weak_ptr<AnimationObject> m_wpOwner;

	// プレイヤーの右腕のボーン名
	std::string		m_handBoneName = "";

	// 
	Math::Matrix	m_mOffsetWorld = Math::Matrix::Identity;

	// SwordTrailEmitter → SlashTrail(以前の実装をそのまま使用)
	SlashTrail m_trail;
};