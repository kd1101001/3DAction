#pragma once

#include "../MapObject/MapObject.h"

#include "../FormationEditor/FormationEditor.h"

class WallGrid;

#include "ImGuiAppLog.h"

class FormationEditor;

class MapEditor
{
public:
	void GuiInit(int w, int h);
	void GuiProcess();

	void SaveJson(const std::string& path);
	void LoadJson(const std::string& path);

	void AddLog(const char* fmt, ...);
	void ClearLog();

	void OnFileDrop(const std::string& path);

	void GuiRelease();
	void DrawDebug();

	// =====================================
	// 
	// 配置済みマップオブジェクトの描画
	// -------------------------------------
	// 
	// モデル種類ごとにまとめてインスタンシング描画する
	// 
	// -------------------------------------
	void DrawLitMDInstanced();

	// -------------------------------------
	// 
	// 影の描画
	// 
	// -------------------------------------
	void GenerateDepthMapFromLightMDInstanced();

	// マップオブジェクトを取得
	const std::vector<std::shared_ptr<MapObject>>& GetMapObject() { return m_mapObjects; }
	void RebuildBumpCache();
	const std::vector<std::shared_ptr<MapObject>>& GetBumpMapObject() const { return m_bumpMapObjects; }

	// 足元の座標(pos)にいる、半径radiusの球を、壁から押し出す(posが書き換わる)
	//   resolveRatio … 1回でどれだけ解決するか(1.0で完全に押し出す)
	// 壁は空間グリッドで絞り込むので、マップが広くても軽い
	void ResolveWall(Math::Vector3& pos, float radius, float resolveRatio) const;

	// 有効期限フラグ false：実行中
	bool IsExpired()const { return m_isExpired; }

	std::vector<std::weak_ptr<MapObject>> FindMapObjects(const std::vector<std::string>& nameVec) const;

	// moveRotY が設定されている(イベントの対象の)マップオブジェクトを集める
	std::vector<std::weak_ptr<MapObject>> FindEventMapObjects() const;

	// 引数で入力したオブジェクト名のマップオブジェクトを取得する
	std::vector<std::weak_ptr<MapObject>> FindNameMapObjects(const std::string& objName) const;

	std::weak_ptr<MapObject> FindNameMapObject(const std::string& objName) const;

private:

	//===========================================================
	// オブジェクトの情報
	//===========================================================
	struct ObjectState
	{
		std::string   fileName = "";
		std::string   objectName = "";
		Math::Matrix  worldMatrix = Math::Matrix::Identity;
		UINT          collisionType = 0;
		float         moveRotY = 0.0f;	// イベントオブジェクトの回転角度Y
		int           eventId = 0;
	};

	void LoadGltf(const std::string& path);

	// クリック選択処理
	void PickObjectUnderCursor();

	// ImGui
	std::unique_ptr<ImGuiAppLog> m_uqLog = nullptr;

	// フォーメーションエディター
	std::unique_ptr<FormationEditor> m_uqFormationEditor = nullptr;

	FormationEditor m_formationEditor;

	// ドロップされたファイルの管理
	std::string m_droppedGltfPath;
	bool        m_isNewDrop = false;

	// マップオブジェクトの管理
	std::vector<std::shared_ptr<MapObject>> m_mapObjects;
	std::vector<std::shared_ptr<MapObject>> m_bumpMapObjects;

	// 壁の絞り込み用グリッドと、それを作ったときの壁の状態(変わったときだけ作り直す)
	std::shared_ptr<WallGrid> m_spWallGrid;
	size_t m_wallGridSignature = 0;

	// 選択中のオブジェクトインデックス
	std::vector<int> m_selectedIndices;

	// 選択関連ヘルパー
	bool IsSelected(int index) const;
	void SelectOnly(int index);
	void ToggleSelect(int index);
	void ClearSelection();

	// 削除処理
	void DeleteSelectedObjects();

	// コピー&ペースト
	void CopySelectedObjects();
	void PasteClipboard();

	// "名前_copy(n)"形式の一意な名前を生成する
	std::string GenerateUniqueCopyName(const std::string& baseName) const;

	// クリップボード(コピー中のデータ)
	std::vector<ObjectState> m_clipboard;

	// 画面サイズ
	int m_screenW = 0;
	int m_screenH = 0;

	// 読み込み確認ポップアップ
	bool m_isPendingLoadConfirm = false;
	std::string m_pendingLoadPath;

	// 地面のUVタイリング
	// 地面のパス
	std::string m_groundPath = "Asset/Models/Ground\\@Ground.gltf";
	// UVタイリング値
	Math::Vector2 m_groundUVTiling = { 50,50 };

	// ギズモの操作モード
	ImGuizmo::OPERATION m_gizmoOperation = ImGuizmo::TRANSLATE;

	// ドラッグ中の状態保持用
	Math::Matrix				m_gizmoPivotMatrix = Math::Matrix::Identity;	// Manipulateに毎フレーム渡す作業用行列
	Math::Matrix				m_gizmoDragStartPivot = Math::Matrix::Identity;	// ドラッグ開始時のピボット行列
	std::vector<Math::Matrix>	m_gizmoDragStartMatrices;							// ドラッグ開始時の各オブジェクトの行列

	using SceneSnapshot = std::vector<ObjectState>;

	SceneSnapshot CaptureSnapshot() const;
	void RestoreSnapshot(const SceneSnapshot& snapshot);
	void PushUndoSnapshot();   // 変更直前に呼ぶ：現在の状態を履歴に積む
	void Undo();
	void Redo();

	// パネル編集用の一時スナップショット(確定前の下書き)
	SceneSnapshot m_pendingPanelSnapshot;

	std::vector<SceneSnapshot> m_undoStack;
	std::vector<SceneSnapshot> m_redoStack;

	// ギズモドラッグの開始検出用(前フレームの使用状態)
	bool m_wasGizmoUsing = false;

	// 現在のドラッグ操作で、既にUndo履歴を積んだかどうか
	bool m_isGizmoUndoPushed = false;

	// このドラッグ中に一度でもCtrl(スナップ)が使われたか
	bool m_wasSnapUsedThisDrag = false;

	// 追加：アセットブラウザ
	struct AssetEntry
	{
		std::string fileName;   // 表示名(拡張子なし)
		std::string filePath;   // フルパス(SetAssetにそのまま渡す用)
		std::shared_ptr<KdTexture>	 thumbnail = nullptr; // サムネイル対応時に使用
		std::shared_ptr<KdModelData> spModel = nullptr;
	};

	// 同じパスがないか検索する
	std::shared_ptr<KdModelData> FindCachedModelData(const std::string& path) const;

	std::vector<AssetEntry> m_assetEntries;
	std::string m_assetFolderPath = "Asset/Models/";

	void ScanAssetFolder();
	void GenerateThumbnails();   // 全アセット分まとめて生成
	std::shared_ptr<KdTexture> RenderThumbnail(const std::shared_ptr<KdModelData>& spModelData, int size);	// 1体分の生成本体
	void PlaceAssetAt(const std::string& path, const Math::Vector3& worldPos);

	// ScanAssetFolder()の初期実行遅延フラグ
	bool m_isAssetsScanned = false;

	// ====================================================
	// エディター表示フラグ
	// ====================================================
	bool m_isExpired = true;
	bool m_isKeyFlg = false;

	// ====================================================
	// COL表示
	// ====================================================
	bool m_isShowCollision = false;
	std::unique_ptr<KdDebugWireFrame> m_upDebugWire;

	void DrawCollisionWire();

private:
	MapEditor();
	~MapEditor();

public:
	//=====================================================
	// シングルトンパターン
	//=====================================================
	static MapEditor& Instance() {
		static MapEditor instance;
		return instance;
	}
};