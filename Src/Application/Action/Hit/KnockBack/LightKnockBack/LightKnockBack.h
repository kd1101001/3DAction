#pragma once

#include "../KnockBackBase/KnockBackBase.h"

// ===========================================
// 
// 攻撃方向に軽くノックバック（のけぞる）するクラス
// 
// ===========================================

class LightKnockBack : public KnockBackBase
{
public:
	LightKnockBack() {}
	~LightKnockBack() {}

	void Init()		override;
	void Update()	override;

private:

	void DicideDir();

	// 方向
	Math::Vector3 m_dir = {};

	// ノックバック速度
	float m_knockBackSpeed = 0.0f;

	// ノックバックのオフセット
	float m_offset = 1.0f;

};