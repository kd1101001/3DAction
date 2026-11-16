#pragma once

#include "../../GameObject/Character/Enemy/Formation/FormationPlacement.h"

class FormationEditor
{
public:

	FormationEditor() {}
	~FormationEditor() {}

	void Init();
	void SaveJson(const std::string& path);
	void LoadJson(const std::string& path);
	void DrawGui();
	void DrawDebug();
	void DrawLitMDInstanced();	// 敵のプレビュー描画

	// ギズモ(選択中の配置を移動する)
	void DrawGizmo(const Math::Matrix& view, const Math::Matrix& proj);

	// 配置を選択中か
	bool HasSelection() const { return m_selectedIndex >= 0 && m_selectedIndex < (int)m_placements.size(); }
	void ClearSelection() { m_selectedIndex = -1; }

	// 一覧などで選択が変わったか(true を返すと、フラグは下ろされる)
	bool TakeSelectionChanged() { const bool _isChanged = m_isSelectionChanged; m_isSelectionChanged = false; return _isChanged; }

private:

	void AddPlacement();
	void DeleteSelected();
	int GetNextId() const;
	int GetWaveTotalCount(int wave) const;
	void UpdateCache();	// 変更があれば、図形と敵の行列を作り直す

	std::shared_ptr<KdModelData>	m_spEnemyModel = nullptr;
	std::vector<Math::Matrix>		m_previewWorlds;

	std::vector<FormationPlacement>		m_placements;
	std::unique_ptr<KdDebugWireFrame>	m_upDebugWire;
	int									m_selectedIndex = -1;
	char								m_pathBuf[128] = "Asset/Data/Json/Enemy/@FormationData.json";

	static constexpr int kWaveCount = 3;

	static constexpr float kEnemyRadius = 0.5f;	// 敵1体の半径
	static constexpr float kEnemyHalfHeight = 1.0f;	// 敵1体の高さの半分

	// デバッグ表示用の図形(配置と同じ並び)
	struct DebugShape
	{
		bool			m_isBox = false;
		float			m_radius = 0.0f;				// 球の半径
		Math::Vector3	m_halfSize = Math::Vector3::Zero;	// 箱の半分の大きさ
		Math::Matrix	m_matrix = Math::Matrix::Identity;	// 中心と向き
	};

	void RebuildCache();

	std::vector<DebugShape> m_debugShapes;
	bool m_isShapeDirty = true;	// 図形の作り直しが必要か
	bool m_isSelectionChanged = false;	// 選択が変わったか(MapEditor側の選択を外すため)

};