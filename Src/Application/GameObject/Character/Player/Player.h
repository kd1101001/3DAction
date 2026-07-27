#pragma once

class TPSCamera;
class Attack;
class Player;

class Player : public AnimationObject
{
public:
	Player(){}
	~Player()			override{}

	void Init()			override;
	void Update()		override;
	void PostUpdate()	override;
	void DrawLit()		override;
	void DrawDebug()	override;

	void Control();

	void SetCamera(const std::shared_ptr<TPSCamera>& _camera)
	{
		m_wpCamera = _camera;
	}
	
	inline std::shared_ptr<KdModelWork> GetModel()const { return m_spModel; }

	int GetAttackType()const;
	bool GetAttack()const;

private:

	void UpdateAttack();

	std::shared_ptr<Attack> m_spAttack = nullptr;

	std::weak_ptr<TPSCamera> m_wpCamera;

	// 方向ベクトル
	Math::Vector3 m_moveDir = {};

	// 座標
	Math::Vector3 m_pos = {};


	// 移動量
	const float m_MoveSpeed = 0.3f;


	// クールタイム最大値
	const int m_AttackCoolTimeMax = 30;
	// クールタイム
	int m_attackCoolTime = 0;


	// 攻撃のタイプ
	int m_attackType = 0;
};