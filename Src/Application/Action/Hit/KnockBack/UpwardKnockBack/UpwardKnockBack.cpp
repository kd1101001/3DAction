#include "UpwardKnockBack.h"

void UpwardKnockBack::Update()
{
	if (!m_spPos) return;

	m_spPos->y += 0.5f;

	m_isAction = true;
}