#pragma once

#include "../EnemyBase.h"

class EvilSpirit : public EnemyBase
{
public:
	EvilSpirit(){}
	~EvilSpirit(){}

	void Init()			override;
	void PostUpdate()	override;
	void OnHit()		override;

	void SetModel(const std::shared_ptr<KdModelWork>& _spModel)
	{
		m_spModel = _spModel;
	}

private:

	// 方向ベクトル
	Math::Vector3 m_dir = {};

};