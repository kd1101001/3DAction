#include "LightKnockBack.h"

#include "../../../../main.h"

void LightKnockBack::Init()
{
	m_isAction = false;
	m_cnt = 0;
}

void LightKnockBack::Update()
{
	if (!m_spPos) return;

	// ===============================================
	// 
	// ノックバック対象の座標確定処理
	// 
	// ===============================================
	*m_spPos += m_dir * m_knockBackSpeed * (Application::Instance().GetDeltaTime() * 60);


	// ===============================================
	// 
	// ノックバック速度の最大値を超えると期限が切れる
	// 
	// ===============================================
	if (m_cnt > 2)
	{
		m_isAction = true;
	}
	else
	{
		m_cnt++;
	}
}