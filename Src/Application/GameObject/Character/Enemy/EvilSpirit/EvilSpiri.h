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

	std::shared_ptr<KdModelWork> GetModelWork()const
	{
		if (!m_spModel)
		{
			assert("モデルがありません！");
		}

		return m_spModel;
	}

	void ChaseTarget();

	std::shared_ptr<KdModelWork>GetModelWork() { return m_spModel; }

private:

	// 探索範囲カウント
	int m_searchRangeCnt = 0;

	

	const float m_MoveSpeed = 0.1f;

	// 移動開始時の速度
	float m_moveStartSpeed = 0.0f;
};