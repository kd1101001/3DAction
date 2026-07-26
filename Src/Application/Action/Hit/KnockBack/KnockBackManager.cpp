#include "KnockBackManager.h"

#include "KnockBackBase/KnockBackBase.h"

void KnockBackManager::Init()
{

}

void KnockBackManager::Update()
{
	auto it = m_knockBackList.begin();

	while (it != m_knockBackList.end())
	{
		if ((*it)->IsExpired())
		{
			it = m_knockBackList.erase(it);
		}
		else
		{
			(*it)->Update();
			++it;
		}
	}
}
