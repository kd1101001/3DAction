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
	void UpdateRotateDir();

	std::shared_ptr<Attack> m_spAttack = nullptr;

	std::weak_ptr<TPSCamera> m_wpCamera;

	// 方向ベクトル
	Math::Vector3 m_moveDir = {};

	// 座標
	Math::Vector3 m_pos = {};

	// 回転(Y)行列
	Math::Matrix m_rotYMat = Math::Matrix::Identity;


	// 移動量
	const float m_MoveSpeed = 0.2f;


	// クールタイム最大値
	const int m_AttackCoolTimeMax = 30;
	// クールタイム
	int m_attackCoolTime = 0;


	// 攻撃のタイプ
	int m_attackType = 0;


	// 移動中かどうか
	bool m_isMove = false;
	// 移動開始時の速度
	float m_moveStartSpeed = 0.0f;

	// 回転角度
	float m_angle = 0.0f;

	// 攻撃しているかどうか
	bool m_isAttack = false;
};