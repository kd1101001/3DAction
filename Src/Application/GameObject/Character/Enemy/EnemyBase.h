#pragma once

#include "../../../../Framework/GameObject/AnimationObject/AnimationObject.h"

class KnockBackBase;
class Player;

class EnemyBase : public AnimationObject
{
public:
	EnemyBase(){}
	~EnemyBase(){}

	virtual void Init()			override;
	virtual void Update()		override;
	virtual void PostUpdate()	override;
	//virtual void DrawLit()		override;
	virtual void OnHit()		override;
	virtual void SetPos(const Math::Vector3& _pos)override
	{
		m_pos = _pos;
	}

	void SetTarget(const std::shared_ptr<Player>& _target)
	{
		m_wpTarget = _target;
	}

private:

protected:
	void ChangeKnockBack(const std::shared_ptr<KnockBackBase>& _newKnockBack);
	void UpdateRotate();
	
	// ノックバック
	std::shared_ptr<KnockBackBase> m_spKnockBack = nullptr;

	// ターゲット情報
	std::weak_ptr<Player> m_wpTarget;

	// Y軸回転行列
	Math::Matrix m_rotYMat = Math::Matrix::Identity;

	// 座標
	Math::Vector3 m_pos = {};

	// 方向ベクトル
	Math::Vector3 m_dir = {};

	// 攻撃の Json ファイル変数
	nlohmann::json m_attackJson = {};

	// 重力
	float m_gravity = 0.0f;

	// 回転角度Y
	float m_angle = 0.0f;

	// 攻撃に当たっているか
	bool m_isHitAttack = false;

};