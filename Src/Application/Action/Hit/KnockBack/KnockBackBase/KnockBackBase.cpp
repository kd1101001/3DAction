#include "KnockBackBase.h"

void KnockBackBase::Init()
{
	m_isAction = false;
}

void KnockBackBase::SetSpeed(const float _knockBackSpeed)
{
	m_knockBackSpeed = _knockBackSpeed;
}