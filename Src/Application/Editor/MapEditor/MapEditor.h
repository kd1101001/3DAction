#pragma once

#include "../MapObject/MapObject.h"

struct ImGuiAppLog
{
	ImGuiTextBuffer     Buf;
	ImGuiTextFilter     Filter;
	ImVector<int>       LineOffsets;        // Index to lines offset. We maintain this with AddLog() calls, allowing us to have a random access on lines
	bool                AutoScroll;
	bool                ScrollToBottom;

	ImGuiAppLog()
	{
		AutoScroll = true;
		ScrollToBottom = false;
		Clear();
	}

	void    Clear()
	{
		Buf.clear();
		LineOffsets.clear();
		LineOffsets.push_back(0);
	}

	void    AddLog(const char* fmt, ...) IM_FMTARGS(2)
	{
		int old_size = Buf.size();
		va_list args;
		va_start(args, fmt);
		Buf.appendfv(fmt, args);
		va_end(args);
		for (int new_size = Buf.size(); old_size < new_size; old_size++)
			if (Buf[old_size] == '\n')
				LineOffsets.push_back(old_size + 1);
		if (AutoScroll)
			ScrollToBottom = true;
	}

	void    Draw(const char* title, bool* p_open = NULL)
	{
		if (!ImGui::Begin(title, p_open))
		{
			ImGui::End();
			return;
		}

		// Options menu
		if (ImGui::BeginPopup("Options"))
		{
			if (ImGui::Checkbox("Auto-scroll", &AutoScroll))
				if (AutoScroll)
					ScrollToBottom = true;
			ImGui::EndPopup();
		}

		// Main window
		if (ImGui::Button("Options"))
			ImGui::OpenPopup("Options");
		ImGui::SameLine();
		bool clear = ImGui::Button("Clear");
		ImGui::SameLine();
		bool copy = ImGui::Button("Copy");
		ImGui::SameLine();
		Filter.Draw("Filter", -100.0f);

		ImGui::Separator();
		ImGui::BeginChild("scrolling", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

		if (clear)
			Clear();
		if (copy)
			ImGui::LogToClipboard();

		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
		const char* buf = Buf.begin();
		const char* buf_end = Buf.end();
		if (Filter.IsActive())
		{
			for (int line_no = 0; line_no < LineOffsets.Size; line_no++)
			{
				const char* line_start = buf + LineOffsets[line_no];
				const char* line_end = (line_no + 1 < LineOffsets.Size) ? (buf + LineOffsets[line_no + 1] - 1) : buf_end;
				if (Filter.PassFilter(line_start, line_end))
					ImGui::TextUnformatted(line_start, line_end);
			}
		}
		else
		{
			ImGuiListClipper clipper;
			clipper.Begin(LineOffsets.Size);
			while (clipper.Step())
			{
				for (int line_no = clipper.DisplayStart; line_no < clipper.DisplayEnd; line_no++)
				{
					const char* line_start = buf + LineOffsets[line_no];
					const char* line_end = (line_no + 1 < LineOffsets.Size) ? (buf + LineOffsets[line_no + 1] - 1) : buf_end;
					ImGui::TextUnformatted(line_start, line_end);
				}
			}
			clipper.End();
		}
		ImGui::PopStyleVar();

		if (ScrollToBottom)
			ImGui::SetScrollHereY(1.0f);
		ScrollToBottom = false;
		ImGui::EndChild();
		ImGui::End();
	}
};

class MapEditor
{
public:
	void GuiInit(int w, int h);
	void GuiProcess();

	void SaveJson(const std::string& path);
	void LoadJson(const std::string& path);

	void AddLog(const char* fmt, ...);
	void ClearLog();

	void Draw();

	void OnFileDrop(const std::string& path);

	// 有効期限フラグ false：実行中
	bool IsExpired()const { return m_isExpired; }

private:
	//===========================================================
	// オブジェクトの情報
	//===========================================================
	struct ObjectState
	{
		std::string	  type = "StaticProp";
		std::string   fileName;
		std::string   objectName;
		Math::Matrix  worldMatrix;
		UINT          collisionType;
	};

	void GuiRelease();

	void LoadGltf(const std::string& path);

	// クリック選択処理
	void PickObjectUnderCursor();

	// ImGui
	std::unique_ptr<ImGuiAppLog> m_uqLog = nullptr;

	// ドロップされたファイルの管理
	std::string m_droppedGltfPath;
	bool        m_isNewDrop = false;

	// マップオブジェクトの管理
	std::vector<std::shared_ptr<MapObject>> m_mapObjects;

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

	// ギズモの操作モード
	ImGuizmo::OPERATION m_gizmoOperation = ImGuizmo::TRANSLATE;

	// ドラッグ中の状態保持用
	Math::Matrix				m_gizmoPivotMatrix		= Math::Matrix::Identity;	// Manipulateに毎フレーム渡す作業用行列
	Math::Matrix				m_gizmoDragStartPivot	= Math::Matrix::Identity;	// ドラッグ開始時のピボット行列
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
		std::shared_ptr<KdModelData> spModel   = nullptr;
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