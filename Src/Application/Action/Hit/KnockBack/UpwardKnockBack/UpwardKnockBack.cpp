#include "UpwardKnockBack.h"

void UpwardKnockBack::Update()
{
	if (!m_spPos) return;

	m_spPos->y += 0.5f;
}

void UpwardKnockBack::OnHit(Math::Vector3& _pos)
{
	_pos.y += 0.5f;
}