#pragma once

#include "../EnemyBase.h"

class KnockBackBase;

class Boss : public EnemyBase
{
public:
	Boss() {}
	~Boss() {}

	void Init()			override;
	void Update()		override;
	void PostUpdate()	override;
	void SetDir(const Math::Vector3& _dir)override;

	void SetModel(const std::shared_ptr<KdModelWork>& _spModel)
	{
		m_spModel = _spModel;
	}

	void ChaseTarget();

private:

	
};