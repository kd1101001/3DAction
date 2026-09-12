#pragma once

class BaseUI;
class GameFont;
class EnemyManager;

class ResultUI : public KdGameObject
{
public:

	void Init()			override;
	void PreUpdate()	override;
	void Update()		override;
	void DrawSprite()	override;

	void SetEnemyManager(const std::shared_ptr<EnemyManager>& _enemyManager);

private:

	// UI管理用のリスト
	std::list<std::shared_ptr<BaseUI>> m_uiList = {};

	std::shared_ptr<GameFont>m_spGameFont = nullptr;

	std::weak_ptr<EnemyManager> m_wpEnemyManager = {};

	int m_knockOutNum = 0;
};