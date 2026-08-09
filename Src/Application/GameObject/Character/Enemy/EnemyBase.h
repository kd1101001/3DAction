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

	// プレイヤーとの距離からLOD(更新頻度)を決定する
	void UpdateLod(const float _distSqFromPlayer, const int _frameCount);

	void SetTarget(const std::shared_ptr<Player>& _target)
	{
		m_wpTarget = _target;
	}

private:

protected:
	void ChangeKnockBack(const std::shared_ptr<KnockBackBase>& _newKnockBack);
	void UpdateRotate();

	// 敵の当たり判定用の半径
	static constexpr float m_BumpRadius = 0.5f;
	
	// ノックバック
	std::shared_ptr<KnockBackBase> m_spKnockBack = nullptr;

	// ターゲット情報
	std::weak_ptr<Player> m_wpTarget;

	// 一時的に近くの敵を覗き見るだけなので所有しない
	std::vector<std::weak_ptr<KdGameObject>> m_nearByBumpCache = {};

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

	// 動いているか
	bool m_isMove = false;

};