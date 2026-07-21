#pragma once

#include "../../../../Framework/GameObject/AnimationObject/AnimationObject.h"

class EnemyBase : public AnimationObject
{
public:
	EnemyBase(){}
	~EnemyBase(){}

	virtual void Init()			override;
	virtual void Update()		override;
	virtual void PostUpdate()	override;
	virtual void DrawLit()		override;
	virtual void SetPos(const Math::Vector3& _pos)override
	{
		m_pos = _pos;
	}

	void SetTarget(const std::shared_ptr<KdGameObject>& _target)
	{
		m_wpTarget = _target;
	}

private:


protected:

	// ターゲット情報
	std::weak_ptr<KdGameObject> m_wpTarget;

	// 座標
	Math::Vector3 m_pos = {};

	// 重力
	float m_gravity = 0.0f;

	// ノックバックフラグ
	bool m_isKnockBack = false;
};