#include "HeavyKnockBack.h"

#include "../../../../main.h"

void HeavyKnockBack::Update()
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
	// 発動フラグを立てる
	// 
	// ===============================================
	m_isAction = true;
}