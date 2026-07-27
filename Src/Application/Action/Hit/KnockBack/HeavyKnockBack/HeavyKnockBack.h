#pragma once

#include "../KnockBackBase/KnockBackBase.h"

// ===========================================
// 
// 攻撃方向にノックバックするクラス
// 
// ===========================================

class HeavyKnockBack : public KnockBackBase
{
public:
	HeavyKnockBack() {}
	~HeavyKnockBack() {}

	void Update()override;

private:

	void DicideDir();

	// 方向
	Math::Vector3 m_dir = {};

};