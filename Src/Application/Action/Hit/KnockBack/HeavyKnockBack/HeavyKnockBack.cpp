#include "HeavyKnockBack.h"

void HeavyKnockBack::Update()
{
	// 方向ベクトルの演算
	DicideDir();

	*m_spPos += m_dir * 0.5f;

	m_isAction = true;
}

void HeavyKnockBack::DicideDir()
{
	// 方向ベクトルがゼロなら
	if (m_dir == Math::Vector3::Zero)
	{
		// 方向 = 対象座標 - 攻撃座標
		m_dir = *m_spPos - m_playerPos;
		m_dir.y += 2.0f;
		m_dir.Normalize();
	}
}