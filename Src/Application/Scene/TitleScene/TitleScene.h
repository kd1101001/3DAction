#pragma once

#include"../BaseScene/BaseScene.h"

class TitleScene : public BaseScene
{
public :

	TitleScene()  { Init(); }
	~TitleScene() {}

private :

	void Event() override;
	void Init()  override;
	void Enter() override;
	void Exit()	 override;

private:

	std::shared_ptr<KdGameObject> m_spTitleUI = nullptr;
};
