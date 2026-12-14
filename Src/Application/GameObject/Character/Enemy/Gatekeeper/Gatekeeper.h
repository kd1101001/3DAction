#pragma once

#include "../Ashigaru/Ashigaru.h"

// 門番(中ボス)
// 足軽とほぼ同じ動きで、体が大きい
class Gatekeeper : public Ashigaru
{
public:
	Gatekeeper() {}
	~Gatekeeper() {}

	void Init() override;

	// 体が大きいので、ジャンプ攻撃はしない
	bool CanJumpAttack() const override { return false; }

	// 近いときは、足軽のようにLODモデルを使わず、ボスと同じ高精細モデルで描く
	bool IsUseFullMeshNear() const override { return true; }
};
