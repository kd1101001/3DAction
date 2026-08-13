#include "LightKnockBack.h"

void LightKnockBack::Init()
{
	m_isAction = false;
	m_offset = 1.0f;
}

void LightKnockBack::Update()
{
	// 方向ベクトルの演算
	DicideDir();

	// ノックバック速度を増加させる
	m_knockBackSpeed += m_knockBackSpeedAdd;
	
	// プレイヤーから近いとノックバックが強くなるようにする
	if (Math::Vector3::Distance(m_playerPos, *m_spPos) < 0.5f)
	{
		m_offset = 1.5f;
	}
	else
	{
		m_offset = 1.0f;
	}

	// ===============================================
	// ノックバック対象の座標確定処理
	// ===============================================
	*m_spPos += m_dir * m_knockBackSpeed * m_offset;

	// ===============================================
	// ノックバック速度の最大値を超えると期限が切れる
	// ===============================================
	if (m_knockBackSpeed > m_knockBackSpeedMax)
	{
		m_isExpired = true;
	}
}

void LightKnockBack::DicideDir()
{
	if (!m_isExplicitDir) return;

	// 方向ベクトルがゼロなら
	if (m_dir == Math::Vector3::Zero)
	{
		// プレイヤーの前方方向へノックバックする
		m_dir = m_playerForWardDir;
		m_dir.y = 0.0f;
		m_dir.Normalize();
	}
}