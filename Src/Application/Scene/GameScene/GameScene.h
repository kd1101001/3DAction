#pragma once

#include"../BaseScene/BaseScene.h"

class EnemyManager;
class Player;
class GameUI;
class ResultUI;
class TPSCamera;
class ArrowManager;
class UIButtonManager;
class Sword;

class GameScene : public BaseScene
{
public :

	GameScene()  { Init(); }
	~GameScene() {}

	void Enter() override;
	void Exit()	 override;

private:

	void Event() override;
	void Init()  override;

	std::shared_ptr<EnemyManager>	m_spEnemyManager = nullptr;
	std::shared_ptr<Player>			m_spPlayer = nullptr;
	std::shared_ptr<GameUI>			m_spGameUI = nullptr;
	std::shared_ptr<ResultUI>		m_spResultUI = nullptr;
	std::shared_ptr<TPSCamera>		m_spTPSCamera = nullptr;
	std::shared_ptr<ArrowManager>	m_spArrowManager = nullptr;
	std::shared_ptr<UIButtonManager>m_spButtonManager = nullptr;
	std::shared_ptr<Sword>			m_spSword = nullptr;

	std::weak_ptr<KdSoundInstance>	m_wpGameBGM = {};

	// ボスがプレイヤーを見つけたかどうかのフラグ
	bool m_isFindBoss = false;
};
