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

};