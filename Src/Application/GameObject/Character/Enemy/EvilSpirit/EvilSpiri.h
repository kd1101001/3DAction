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

	void SetIsLeader(bool isLeader) { m_isLeader = isLeader; }
	bool IsLeader() const { return m_isLeader; }
	void SetLeader(const std::shared_ptr<EvilSpirit>& leader) { m_wpLeader = leader; }
	void SetFormationOffset(const Math::Vector3& offset) { m_formationOffset = offset; }


	void ChaseTarget();

	std::shared_ptr<KdModelWork>GetModelWork() { return m_spModel; }

private:

	// リーダーを中心とした簡易追従(索敵・当たり判定回避なし)
	void FollowLeader();

	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float m_StopDistance = 1.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float m_SlowDownDistance = 1.5f;
	// 「前方に味方がいて塞がれている」と判定する距離
	static constexpr float m_BlockCheckRadius = 0.8f;
	// 真正面(内積が高い)にいる味方だけを「道を塞いでいる」とみなす
	static constexpr float m_ForwardThreshold = 0.8f;


	bool m_isLeader = false;
	std::weak_ptr<EvilSpirit> m_wpLeader;
	Math::Vector3 m_formationOffset = {};


	// 探索範囲カウント
	int m_searchRangeCnt = 0;

	const float m_MoveSpeed = 0.1f;

	// 移動開始時の速度
	float m_moveStartSpeed = 0.0f;
};