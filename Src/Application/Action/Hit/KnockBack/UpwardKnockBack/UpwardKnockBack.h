#pragma once

#include "../KnockBackBase/KnockBackBase.h"

// ===========================================
// 
// 真上にノックバックするクラス
// 
// ===========================================

class UpwardKnockBack : public KnockBackBase
{
public:
	UpwardKnockBack(){}
	~UpwardKnockBack(){}

	void Update()override;

private:

};