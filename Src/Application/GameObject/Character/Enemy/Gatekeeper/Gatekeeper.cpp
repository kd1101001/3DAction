#include "Gatekeeper.h"

#include "../Formation/FormationPlacement.h"

void Gatekeeper::Init()
{
	// 大きさを決めてから、足軽の初期化を行う
	m_bodyScale = GetEnemyBodyScale(EnemyType::Gatekeeper);

	Ashigaru::Init();
}
