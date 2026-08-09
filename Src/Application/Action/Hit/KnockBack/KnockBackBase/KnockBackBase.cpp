#include "KnockBackBase.h"

void KnockBackBase::Init()
{
	m_isAction = false;
}

void KnockBackBase::SetSpeed(const float _InitSpeed, const float _speedAdd, const float _speedMax)
{
	m_knockBackSpeed	= _InitSpeed;	// 初期値
	m_knockBackSpeedAdd = _speedAdd;	// 加算値
	m_knockBackSpeedMax = _speedMax;	// 最大値
}