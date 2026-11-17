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
};
