#include "LightKnockBack.h"

void LightKnockBack::Init()
{
	m_isAction = false;
	m_knockBackSpeed = 0.1f;
	m_offset = 1.0f;
}

void LightKnockBack::Update()
{
	// 方向ベクトルの演算
	DicideDir();

	// ノックバック速度を増加させる
	m_knockBackSpeed += 0.1f;
	
	// プレイヤーから近いとノックバックが強くなるようにする
	if (Math::Vector3::Distance(m_playerPos, *m_spPos) < 0.5f)
	{
		m_offset = 1.5f;
	}
	else
	{
		m_offset = 1.0f;
	}

	*m_spPos += m_dir * m_knockBackSpeed * m_offset;

	if (m_knockBackSpeed > 0.2f)
	{
		m_isExpired = true;
	}
}

void LightKnockBack::DicideDir()
{
	// 方向ベクトルがゼロなら
	if (m_dir == Math::Vector3::Zero)
	{
		// プレイヤーの前方方向へノックバックする
		m_dir = m_playerForWardDir;
		m_dir.y = 0.0f;
		m_dir.Normalize();
	}
}