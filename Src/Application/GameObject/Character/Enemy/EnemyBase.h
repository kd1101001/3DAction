#pragma once

class EnemyBase : public KdGameObject
{
public:
	EnemyBase(){}
	~EnemyBase(){}

	virtual void Init()			override;
	virtual void Update()		override;
	virtual void PostUpdate()	override;
	virtual void DrawLit()		override;

private:


protected:
	// モデル変数
	std::shared_ptr<KdModelWork> m_spModel = nullptr;

	// 座標
	Math::Vector3 m_pos = {};

	// 重力
	float m_gravity = 0.0f;
};