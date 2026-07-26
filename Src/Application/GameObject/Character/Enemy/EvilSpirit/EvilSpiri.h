#pragma once

#include "../EnemyBase.h"

class KnockBackBase;

class EvilSpirit : public EnemyBase
{
public:
	EvilSpirit(){}
	~EvilSpirit(){}

	void Init()			override;
	void Update()		override;
	void PostUpdate()	override;
	//void OnHit()		override;
	void SetDir(const Math::Vector3& _dir)override;

	void SetModel(const std::shared_ptr<KdModelWork>& _spModel)
	{
		m_spModel = _spModel;
	}

	void ChaseTarget();

private:

	// 方向ベクトル
	Math::Vector3 m_dir = {};

	// 探索範囲カウント
	int m_searchRangeCnt = 0;

};