#pragma once

#include "../EnemyBase.h"

class EvilSpirit : public EnemyBase
{
public:
	EvilSpirit(){}
	~EvilSpirit(){}

	void Init()		override;
	void OnHit()	override;

private:

};