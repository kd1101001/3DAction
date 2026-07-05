#include "../../../Application/main.h"

#include "MapEditor.h"

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 指定した小数点以下の桁数で四捨五入する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
namespace
{
	float RoundToDecimal(float value, int decimalPlaces)
	{
		float scale = std::pow(10.0f, decimalPlaces);
		return std::round(value * scale) / scale;
	}
}

MapEditor::MapEditor()
{}
MapEditor::~MapEditor()
{
	GuiRelease();
}

void MapEditor::GuiInit(int w, int h)
{
	// 初期化済みなら動作させない
	if (m_uqLog) return;

	m_screenW = w;
	m_screenH = h;

	// Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	// Setup Dear ImGui style
	// ImGui::StyleColorsDark();
	ImGui::StyleColorsClassic();
	// Setup Platform/Renderer bindings
	ImGui_ImplWin32_Init(Application::Instance().GetWindowHandle(), ImVec2(w, h));
	ImGui_ImplDX11_Init(KdDirect3D::Instance().WorkDev(), KdDirect3D::Instance().WorkDevContext());

#include "imgui/ja_glyph_ranges.h"
	ImGuiIO& io = ImGui::GetIO();
	ImFontConfig config;
	config.MergeMode = true;
	io.Fonts->AddFontDefault();
	// 日本語対応
	io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\msgothic.ttc", 13.0f, &config, glyphRangesJapanese);
	m_uqLog = std::make_unique<ImGuiAppLog>();
}

void MapEditor::GuiProcess()
{
	// 初期化されてないなら動作させない
	if (!m_uqLog) return;

	//===========================================================
	// ImGui開始
	//===========================================================
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	//===========================================================
	// 以下にImGui描画処理を記述
	//===========================================================

	//===========================================================
	// ImGuizmoの毎フレーム初期化
	//===========================================================
	ImGuizmo::BeginFrame();
	ImGuizmo::SetRect(0, 0, (float)m_screenW, (float)m_screenH);

	//===========================================================
	// 新規ドロップの読み込み
	//===========================================================
	// 新しいドロップがあれば読み込み実行(重い処理なのでNewFrame直後、描画とは別扱い)
	if (m_isNewDrop)
	{
		LoadGltf(m_droppedGltfPath);
		m_isNewDrop = false;
	}

	//===========================================================
	// クリック選択(ImGui/ImGuizmo操作中は無視)
	//===========================================================
	if (!ImGuizmo::IsOver() && !ImGuizmo::IsUsing() &&
		!ImGui::GetIO().WantCaptureMouse && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		PickObjectUnderCursor();
	}

	//===========================================================
	// ギズモ操作モードのショートカットキー
	//===========================================================
	if (!ImGui::GetIO().WantCaptureKeyboard)
	{
		if (ImGui::IsKeyPressed(ImGuiKey_1)) { m_gizmoOperation = ImGuizmo::TRANSLATE; }
		if (ImGui::IsKeyPressed(ImGuiKey_2)) { m_gizmoOperation = ImGuizmo::ROTATE; }
		if (ImGui::IsKeyPressed(ImGuiKey_3)) { m_gizmoOperation = ImGuizmo::SCALE; }

		// 追加：削除
		if (ImGui::IsKeyPressed(ImGuiKey_Delete)) { DeleteSelectedObjects(); }

		// Undo / Redo
		if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z)) { Undo(); }
		if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y)) { Redo(); }

		// コピー&ペースト
		if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_C, false)) { CopySelectedObjects(); }
		if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_V, false)) { PasteClipboard(); }
	}

	//===========================================================
	// オブジェクト一覧・編集パネル
	//===========================================================
	if (ImGui::Begin(U8("マップエディタ")))
	{
		ImGui::TextDisabled(U8("gltfファイルをウィンドウにドロップしてください"));

		ImGui::Separator();

		//===========================================================
		// ギズモ操作モード切り替え
		//===========================================================
		ImGui::Text(U8("操作モード"));
		if (ImGui::RadioButton(U8("移動 (1)"), m_gizmoOperation == ImGuizmo::TRANSLATE))
		{
			m_gizmoOperation = ImGuizmo::TRANSLATE;
		}
		ImGui::SameLine();
		if (ImGui::RadioButton(U8("回転 (2)"), m_gizmoOperation == ImGuizmo::ROTATE))
		{
			m_gizmoOperation = ImGuizmo::ROTATE;
		}
		ImGui::SameLine();
		if (ImGui::RadioButton(U8("拡縮 (3)"), m_gizmoOperation == ImGuizmo::SCALE))
		{
			m_gizmoOperation = ImGuizmo::SCALE;
		}

		ImGui::Separator();

		//===========================================================
		// 選択中オブジェクトのトランスフォーム編集
		//===========================================================
		if (m_selectedIndices.size() == 1)
		{
			auto&& spObj = m_mapObjects[m_selectedIndices[0]];

			bool anyActivated			 = false;
			bool anyDeactivatedAfterEdit = false;

			//===========================================================
			// 名前編集
			//===========================================================
			char nameBuf[128];
			strcpy_s(nameBuf, spObj->GetObjectName().c_str());
			if (ImGui::InputText(U8("名前"), nameBuf, sizeof(nameBuf)))
			{
				spObj->SetObjectName(nameBuf);
			}

			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			//===========================================================
			// トランスフォーム編集(座標・回転・スケール)
			//===========================================================
			Math::Matrix mat = spObj->GetMatrix();

			float t[3], r[3], s[3];
			ImGuizmo::DecomposeMatrixToComponents(&mat.m[0][0], t, r, s);

			bool changed = false;

			changed					|= ImGui::DragFloat3(U8("座標"), t, 0.1f);
			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			changed					|= ImGui::DragFloat3(U8("回転"), r, 1.0f);
			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			changed					|= ImGui::DragFloat3(U8("スケール"), s, 0.01f);
			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			// 触れ始めた瞬間：まだ履歴には積まず、下書きとして保持するだけ
			if (anyActivated)
			{
				m_pendingPanelSnapshot = CaptureSnapshot();
			}

			if (changed)
			{
				Math::Matrix newMat;
				ImGuizmo::RecomposeMatrixFromComponents(t, r, s, &newMat.m[0][0]);
				spObj->SetWorldMatrix(newMat);
			}
						
			ImGui::Separator();

			//===========================================================
			// 当たり判定タイプ(保存データ用)
			//===========================================================
			ImGui::Text(U8("当たり判定タイプ"));

			UINT flags		=  spObj->GetCollisionType();
			bool ground		=  flags & KdCollider::TypeGround;
			bool bump		=  flags & KdCollider::TypeBump;
			bool damage		=  flags & KdCollider::TypeDamage;
			bool damageLine =  flags & KdCollider::TypeDamageLine;
			bool sight		=  flags & KdCollider::TypeSight;
			bool event		=  flags & KdCollider::TypeEvent;

			bool flagChanged = false;

			flagChanged				|= ImGui::Checkbox(U8("地形 　 "), &ground);
			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();
			ImGui::SameLine();

			flagChanged				|= ImGui::Checkbox(U8("衝突"), &bump);
			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			flagChanged				|= ImGui::Checkbox(U8("攻撃(球)"), &damage);
			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();
			ImGui::SameLine();

			flagChanged				|= ImGui::Checkbox(U8("攻撃(線)"), &damageLine);
			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			flagChanged				|= ImGui::Checkbox(U8("視界 　 "), &sight);
			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();
			ImGui::SameLine();

			flagChanged				|= ImGui::Checkbox(U8("イベント"), &event);
			anyActivated			|= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			if (flagChanged)
			{
				UINT newFlags = 0;
				if (ground)     newFlags |= KdCollider::TypeGround;
				if (bump)       newFlags |= KdCollider::TypeBump;
				if (damage)     newFlags |= KdCollider::TypeDamage;
				if (damageLine) newFlags |= KdCollider::TypeDamageLine;
				if (sight)      newFlags |= KdCollider::TypeSight;
				if (event)      newFlags |= KdCollider::TypeEvent;
				spObj->SetCollisionType(newFlags);
			}

			// 実際に値が変わった状態で操作が終わった瞬間だけ、下書きを履歴として確定登録
			if (anyDeactivatedAfterEdit)
			{
				m_undoStack.push_back(m_pendingPanelSnapshot);
				m_redoStack.clear();

				const size_t kMaxHistory = 50;
				if (m_undoStack.size() > kMaxHistory)
				{
					m_undoStack.erase(m_undoStack.begin());
				}
			}
		}
		else if (m_selectedIndices.size() > 1)
		{
			ImGui::Text(U8("%d個のオブジェクトを選択中"), (int)m_selectedIndices.size());
			ImGui::TextDisabled(U8("(複数選択時はギズモでの一括移動/回転/拡縮のみ可能)"));
		}

		ImGui::Separator();

		//===========================================================
		// 保存
		//===========================================================
		static char savePathBuf[128] = "Asset/Data/Json/MapData.json";
		ImGui::SetNextItemWidth(210.0f);
		ImGui::InputText(U8("保存先/読み込み元"), savePathBuf, sizeof(savePathBuf));

		if (ImGui::Button(U8("保存")))
		{
			SaveJson(savePathBuf);
		}
		ImGui::SameLine();
		if (ImGui::Button(U8("読み込み")))
		{
			// 配置済みオブジェクトが無ければ確認なしでそのまま読み込む
			if (m_mapObjects.empty())
			{
				LoadJson(savePathBuf);
			}
			else
			{
				m_pendingLoadPath = savePathBuf;
				m_isPendingLoadConfirm = true;
				ImGui::OpenPopup(U8("読み込み確認"));
			}
		}

		ImGui::Separator();

		//===========================================================
		// 複数選択処理
		//===========================================================
		for (int i = 0; i < (int)m_mapObjects.size(); ++i)
		{
			auto&& obj = m_mapObjects[i];

			// インデックスでIDを分離
			ImGui::PushID(i);

			bool selected = IsSelected(i);

			// オブジェクト名を表示
			if (ImGui::Selectable(obj->GetObjectName().c_str(), selected))
			{
				if (ImGui::GetIO().KeyCtrl) { ToggleSelect(i); }
				else { SelectOnly(i); }
			}

			//ImGui::SameLine();
			//ImGui::TextDisabled("(ptr: %p)", (void*)obj.get());

			ImGui::PopID();
		}

		ImGui::Separator();

		// 選択操作の補助ボタン
		if (ImGui::Button(U8("全選択")))
		{
			m_selectedIndices.clear();
			for (int i = 0; i < (int)m_mapObjects.size(); ++i) { m_selectedIndices.push_back(i); }
		}
		ImGui::SameLine();
		if (ImGui::Button(U8("選択解除")))
		{
			ClearSelection();
		}
		if (ImGui::Button(U8("コピー (Ctrl+C)")))
		{
			CopySelectedObjects();
		}
		ImGui::SameLine();
		if (ImGui::Button(U8("貼り付け (Ctrl+V)")))
		{
			PasteClipboard();
		}
		ImGui::SameLine();
		if (ImGui::Button(U8("削除 (Del)")))
		{
			DeleteSelectedObjects();
		}

		ImGui::Separator();

		if (ImGui::Button(U8("元に戻す (Ctrl+Z)")))
		{
			Undo();
		}
		ImGui::SameLine();
		if (ImGui::Button(U8("やり直し (Ctrl+Y)")))
		{
			Redo();
		}

		//===========================================================
		// 読み込み確認ポップアップ
		//===========================================================
		if (ImGui::BeginPopupModal(U8("読み込み確認"), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
		{
			ImGui::Text(U8("現在配置中のオブジェクト(%d個)は\n保存していない場合失われます。"), (int)m_mapObjects.size());
			ImGui::Text(U8("読み込みを実行しますか？"));
			ImGui::Separator();

			if (ImGui::Button(U8("はい"), ImVec2(120, 0)))
			{
				LoadJson(m_pendingLoadPath);
				m_isPendingLoadConfirm = false;
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (ImGui::Button(U8("キャンセル"), ImVec2(120, 0)))
			{
				m_isPendingLoadConfirm = false;
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}
	ImGui::End();

	//===========================================================
	// ImGuizmo表示(選択中オブジェクトがある場合のみ)
	//===========================================================
	if (!m_selectedIndices.empty())
	{
		const auto& cb = KdShaderManager::Instance().GetCameraCB();

		ImGuizmo::SetOrthographic(false);

		//===========================================================
		// Ctrlキー押下時のスナップ値
		//===========================================================
		bool  isSnapEnable		= ImGui::GetIO().KeyCtrl;
		float translateSnap[3]	= { 0.1f, 0.1f, 0.1f };
		float rotateSnap[3]		= { 5.0f, 5.0f, 5.0f };
		float scaleSnap[3]		= { 0.1f, 0.1f, 0.1f };

		const float* snapPtr = nullptr;
		if (isSnapEnable)
		{
			switch (m_gizmoOperation)
			{
			case ImGuizmo::TRANSLATE: snapPtr = translateSnap; break;
			case ImGuizmo::ROTATE:    snapPtr = rotateSnap;    break;
			case ImGuizmo::SCALE:     snapPtr = scaleSnap;     break;
			}
		}

		//===========================================================
		// ドラッグ開始前は毎フレーム最新の状態でスナップショットを更新し続ける
		// (IsUsing()がtrueになった瞬間の値がそのまま「ドラッグ開始時点」として固定される)
		//===========================================================
		// このフレーム開始時点で、まだドラッグ中でなかったかどうか
		bool wasUsing = ImGuizmo::IsUsing();

		if (!wasUsing)
		{
			//===========================================================
			// 直前までドラッグ中だった場合(=ちょうど今、ドラッグが終わった瞬間)
			// 最終的な数値だけを1回だけ四捨五入して確定する
			//===========================================================
			if (m_isGizmoUndoPushed && m_wasSnapUsedThisDrag)
			{
				for (size_t i = 0; i < m_selectedIndices.size(); ++i)
				{
					int idx = m_selectedIndices[i];

					Math::Matrix m = m_mapObjects[idx]->GetMatrix();

					// ドラッグ開始時点の値(比較用)
					float startT[3], startR[3], startS[3];
					ImGuizmo::DecomposeMatrixToComponents(&m_gizmoDragStartMatrices[i].m[0][0], startT, startR, startS);

					// ドラッグ終了時点の値
					float t[3], r[3], s[3];
					ImGuizmo::DecomposeMatrixToComponents(&m.m[0][0], t, r, s);

					const float kEpsilon = 0.0001f; // 誤差レベルの微小変化は「変化なし」とみなす

					for (int j = 0; j < 3; ++j)
					{
						if (std::abs(t[j] - startT[j]) > kEpsilon) { t[j] = RoundToDecimal(t[j], 1); }
						if (std::abs(r[j] - startR[j]) > kEpsilon) { r[j] = RoundToDecimal(r[j], 1); }
						if (std::abs(s[j] - startS[j]) > kEpsilon) { s[j] = RoundToDecimal(s[j], 1); }
					}

					Math::Matrix rounded;
					ImGuizmo::RecomposeMatrixFromComponents(t, r, s, &rounded.m[0][0]);
					m_mapObjects[idx]->SetWorldMatrix(rounded);
				}
			}

			m_isGizmoUndoPushed = false;
			m_wasSnapUsedThisDrag = false;	// 次のドラッグに備えてリセット

			// ドラッグ開始に備えたスナップショット更新(既存のまま)
			Math::Vector3 pivotPos = Math::Vector3::Zero;
			for (int idx : m_selectedIndices)
			{
				pivotPos += m_mapObjects[idx]->GetPos();
			}
			pivotPos /= (float)m_selectedIndices.size();

			m_gizmoPivotMatrix	  = Math::Matrix::CreateTranslation(pivotPos);
			m_gizmoDragStartPivot = m_gizmoPivotMatrix;

			m_gizmoDragStartMatrices.clear();
			for (int idx : m_selectedIndices)
			{
				m_gizmoDragStartMatrices.push_back(m_mapObjects[idx]->GetMatrix());
			}
		}

		if (ImGuizmo::Manipulate(
			&cb.mView.m[0][0],
			&cb.mProj.m[0][0],
			m_gizmoOperation,
			ImGuizmo::WORLD,
			&m_gizmoPivotMatrix.m[0][0],
			nullptr,
			snapPtr))
		{
			// このドラッグ操作でまだ記録していなければ、ここで初めて記録する
			if (!m_isGizmoUndoPushed)
			{
				PushUndoSnapshot();
				m_isGizmoUndoPushed = true;		// 記録済み
			}

			// このドラッグ中に一度でもCtrlが押されたかを記録し続ける
			m_wasSnapUsedThisDrag |= isSnapEnable;

			// ドラッグ中は丸め処理をせず、そのまま反映する(なめらかさ優先)
			Math::Matrix delta = m_gizmoDragStartPivot.Invert() * m_gizmoPivotMatrix;

			for (size_t i = 0; i < m_selectedIndices.size(); ++i)
			{
				auto&& spObj = m_mapObjects[m_selectedIndices[i]];
				Math::Matrix newWorld = m_gizmoDragStartMatrices[i] * delta;
				spObj->SetWorldMatrix(newWorld);
			}
		}
	}
	
	// ログウィンドウ
	m_uqLog->Draw("Log Window");


	//===========================================================
	// ここより上にImGuiの描画はする事
	//===========================================================
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void MapEditor::AddLog(const char* fmt, ...)
{
	// 初期化されてないなら動作させない
	if (!m_uqLog) return;

	char tmpStr[128] = {};
	va_list args;
	va_start(args, fmt);
	vsprintf_s(tmpStr, fmt, args);
	m_uqLog->AddLog(tmpStr);
	va_end(args);
}

void MapEditor::ClearLog()
{
	// 初期化されてないなら動作させない
	if (!m_uqLog) return;

	m_uqLog->Clear();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// Jsonファイルにオブジェクトの情報を保存
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::SaveJson(const std::string& path)
{
	nlohmann::json root;
	nlohmann::json objArray = nlohmann::json::array();

	for (auto&& spObj : m_mapObjects)
	{
		Math::Matrix mat = spObj->GetMatrix();

		float t[3], r[3], s[3];
		ImGuizmo::DecomposeMatrixToComponents(&mat.m[0][0], t, r, s);

		nlohmann::json objJson;
		objJson["name"]		= spObj->GetObjectName();
		objJson["asset"]	= spObj->GetFileName();

		objJson["pos"]		= { t[0], t[1], t[2] };
		objJson["rot"]		= { r[0], r[1], r[2] }; // 度数法(degree)
		objJson["scale"]	= { s[0], s[1], s[2] };

		objJson["collisionType"] = spObj->GetCollisionType();

		objArray.push_back(objJson);
	}

	root["objects"] = objArray;

	std::ofstream ofs(path);
	if (!ofs)
	{
		if (m_uqLog) m_uqLog->AddLog(U8("保存失敗: %s\n"), path.c_str());
		return;
	}

	ofs << root.dump(4); // インデント付きで出力(人が読みやすい)
	ofs.close();

	if (m_uqLog) m_uqLog->AddLog(U8("保存しました: %s\n"), path.c_str());
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// Jsonファイルからオブジェクトの情報を読み込み
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::LoadJson(const std::string& path)
{
	std::ifstream ifs(path);
	if (!ifs)
	{
		if (m_uqLog) m_uqLog->AddLog(U8("読み込み失敗（ファイルが開けません）: %s\n"), path.c_str());
		return;
	}

	nlohmann::json root;
	try
	{
		ifs >> root;
	}
	catch (const std::exception& e)
	{
		if (m_uqLog) m_uqLog->AddLog(U8("JSON解析エラー: %s\n"), e.what());
		return;
	}

	if (!root.contains("objects") || !root["objects"].is_array())
	{
		if (m_uqLog) m_uqLog->AddLog(U8("不正なフォーマットです: %s\n"), path.c_str());
		return;
	}

	// 読み込みで上書きされる前の状態を記録
	PushUndoSnapshot();

	// 現在配置中のオブジェクトをクリアしてから読み込む
	m_mapObjects.clear();
	ClearSelection();

	for (auto&& objJson : root["objects"])
	{
		std::string assetPath = objJson.value("asset", std::string());
		if (assetPath.empty()) { continue; }

		auto spObj = std::make_shared<MapObject>();
		spObj->SetAsset(assetPath); // KdAssetsのキャッシュ経由なので同一ファイルの再ロードは軽量

		if (!spObj->WorkModel().GetData())
		{
			if (m_uqLog) m_uqLog->AddLog(U8("モデル読み込み失敗: %s\n"), assetPath.c_str());
			continue;
		}

		spObj->SetObjectName(objJson.value("name", std::string()));

		float t[3] = { 0,0,0 }, r[3] = { 0,0,0 }, s[3] = { 1,1,1 };

		if (objJson.contains("pos") && objJson["pos"].is_array() && objJson["pos"].size() == 3)
		{
			for (int i = 0; i < 3; ++i) t[i] = objJson["pos"][i].get<float>();
		}
		if (objJson.contains("rot") && objJson["rot"].is_array() && objJson["rot"].size() == 3)
		{
			for (int i = 0; i < 3; ++i) r[i] = objJson["rot"][i].get<float>();
		}
		if (objJson.contains("scale") && objJson["scale"].is_array() && objJson["scale"].size() == 3)
		{
			for (int i = 0; i < 3; ++i) s[i] = objJson["scale"][i].get<float>();
		}

		Math::Matrix mat;
		ImGuizmo::RecomposeMatrixFromComponents(t, r, s, &mat.m[0][0]);
		spObj->SetWorldMatrix(mat);

		UINT collisionFlags = objJson.value("collisionType", (UINT)KdCollider::TypeGround);
		spObj->SetCollisionType(collisionFlags);

		m_mapObjects.push_back(spObj);
	}

	if (m_uqLog) m_uqLog->AddLog(U8("読み込みました: %s (%d個)\n"), path.c_str(), (int)m_mapObjects.size());
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// ファイルのドロップ処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::OnFileDrop(const std::string& path)
{
	// 拡張子チェック
	std::string ext = path.substr(path.find_last_of('.') + 1);
	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

	if (ext == "gltf" || ext == "glb")
	{
		m_droppedGltfPath = path;
		m_isNewDrop = true;

		if (m_uqLog) m_uqLog->AddLog("Dropped: %s\n", path.c_str());
	}
	else
	{
		if (m_uqLog) m_uqLog->AddLog("未対応の拡張子です: %s\n", path.c_str());
	}
}

void MapEditor::LoadGltf(const std::string& path)
{
	// 変更前の状態を記録
	PushUndoSnapshot();

	auto spObj = std::make_shared<MapObject>();
	spObj->SetAsset(path);

	if (!spObj->WorkModel().GetData())
	{
		if (m_uqLog) m_uqLog->AddLog(U8("読み込み失敗: %s\n"), path.c_str());
		return;
	}

	// デフォルト名 = ファイル名(拡張子なし)
	std::string stem = std::filesystem::path(path).stem().string();
	spObj->SetObjectName(stem);

	m_mapObjects.push_back(spObj);
	SelectOnly((int)m_mapObjects.size() - 1);   // 新規読込したオブジェクトを単一選択状態にする

	if (m_uqLog) m_uqLog->AddLog(U8("読み込み成功: %s\n"), path.c_str());
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// マウスカーソル位置からレイを飛ばしてオブジェクトを選択
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::PickObjectUnderCursor()
{
	// マウスのクライアント座標取得
	POINT pt;
	GetCursorPos(&pt);
	ScreenToClient(Application::Instance().GetWindowHandle(), &pt);

	// 画面範囲外は無視
	if (pt.x < 0 || pt.y < 0 || pt.x >= m_screenW || pt.y >= m_screenH) { return; }

	// スクリーン座標 → NDC座標(-1～1)
	float ndcX = (2.0f * pt.x / m_screenW) - 1.0f;
	float ndcY = 1.0f - (2.0f * pt.y / m_screenH);

	const auto& cb = KdShaderManager::Instance().GetCameraCB();

	Math::Matrix invVP = (cb.mView * cb.mProj).Invert();

	// NDC上の近平面・遠平面の点をワールド座標へ変換(パースペクティブ除算込み)
	Math::Vector3 nearPos = Math::Vector3::Transform(Math::Vector3(ndcX, ndcY, 0.0f), invVP);
	Math::Vector3 farPos = Math::Vector3::Transform(Math::Vector3(ndcX, ndcY, 1.0f), invVP);

	Math::Vector3 rayDir = farPos - nearPos;
	rayDir.Normalize();

	KdCollider::RayInfo ray(KdCollider::TypeEditorPick, nearPos, rayDir, 1000.0f);

	int hitIndex = -1;
	float nearestDistSqr = FLT_MAX;

	for (int i = 0; i < (int)m_mapObjects.size(); ++i)
	{
		std::list<KdCollider::CollisionResult> results;

		if (m_mapObjects[i]->Intersects(ray, &results))
		{
			for (auto&& res : results)
			{
				float distSqr = (res.m_hitPos - nearPos).LengthSquared();
				if (distSqr < nearestDistSqr)
				{
					nearestDistSqr = distSqr;
					hitIndex = i;
				}
			}
		}
	}

	bool ctrlHeld = ImGui::GetIO().KeyCtrl;

	if (hitIndex < 0)
	{
		// 何もヒットしなかった場合、Ctrl未押下なら選択解除
		if (!ctrlHeld) { ClearSelection(); }
	}
	else
	{
		if (ctrlHeld)	{ ToggleSelect(hitIndex); }   // Ctrl+クリック：追加/除外
		else			{ SelectOnly(hitIndex); }     // 通常クリック：単一選択に切り替え
	}
}

bool MapEditor::IsSelected(int index) const
{
	return std::find(m_selectedIndices.begin(), m_selectedIndices.end(), index) != m_selectedIndices.end();
}

void MapEditor::SelectOnly(int index)
{
	m_selectedIndices.clear();
	if (index >= 0) { m_selectedIndices.push_back(index); }
}

void MapEditor::ToggleSelect(int index)
{
	auto it = std::find(m_selectedIndices.begin(), m_selectedIndices.end(), index);
	if (it != m_selectedIndices.end())
	{
		m_selectedIndices.erase(it); // 既に選択済みなら解除
	}
	else
	{
		m_selectedIndices.push_back(index);
	}
}

void MapEditor::ClearSelection()
{
	m_selectedIndices.clear();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 選択中オブジェクトの削除
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::DeleteSelectedObjects()
{
	if (m_selectedIndices.empty()) { return; }

	PushUndoSnapshot();

	// インデックスの大きい順にソートしてから削除(前から消すと後続のインデックスがずれるため)
	std::vector<int> sorted = m_selectedIndices;
	std::sort(sorted.begin(), sorted.end(), std::greater<int>());

	for (int idx : sorted)
	{
		if (idx >= 0 && idx < (int)m_mapObjects.size())
		{
			if (m_uqLog) m_uqLog->AddLog(U8("削除しました: %s\n"), m_mapObjects[idx]->GetObjectName().c_str());
			m_mapObjects.erase(m_mapObjects.begin() + idx);
		}
	}

	ClearSelection();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 選択中オブジェクトをクリップボードにコピー
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::CopySelectedObjects()
{
	if (m_selectedIndices.empty()) { return; }

	m_clipboard.clear();

	for (int idx : m_selectedIndices)
	{
		auto&& obj = m_mapObjects[idx];

		ObjectState state;
		state.fileName = obj->GetFileName();
		state.objectName = obj->GetObjectName();
		state.worldMatrix = obj->GetMatrix();
		state.collisionType = obj->GetCollisionType();

		m_clipboard.push_back(state);
	}

	if (m_uqLog) m_uqLog->AddLog(U8("%d個コピーしました\n"), (int)m_clipboard.size());
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// クリップボードの内容を新規オブジェクトとして貼り付け
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::PasteClipboard()
{
	if (m_clipboard.empty()) { return; }

	PushUndoSnapshot();   // 貼り付け前の状態を記録

	std::vector<int> newIndices;

	for (auto&& state : m_clipboard)
	{
		auto spObj = std::make_shared<MapObject>();
		spObj->SetAsset(state.fileName);

		if (!spObj->WorkModel().GetData()) { continue; }

		// 連番付きの一意な名前を生成
		spObj->SetObjectName(GenerateUniqueCopyName(state.objectName));

		// 元の位置と完全に重ならないよう、少しだけずらして配置する
		Math::Matrix mat = state.worldMatrix;
		mat.Translation(mat.Translation() + Math::Vector3(1.0f, 0.0f, 1.0f));
		spObj->SetWorldMatrix(mat);

		spObj->SetCollisionType(state.collisionType);

		m_mapObjects.push_back(spObj);
		newIndices.push_back((int)m_mapObjects.size() - 1);
	}

	// 貼り付けたオブジェクトをまとめて選択状態にする(位置調整をすぐ続けられるように)
	m_selectedIndices = newIndices;

	if (m_uqLog) m_uqLog->AddLog(U8("%d個貼り付けました\n"), (int)newIndices.size());
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// "名前_copy(n)"形式で、現在使われていない最小のnを持つ名前を生成する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
std::string MapEditor::GenerateUniqueCopyName(const std::string& baseName) const
{
	// 既に"_copy(n)"が付いている場合、元の名前(ベース名)を取り出す
	// 例：「りんご_copy(2)」→「りんご」
	std::string pureBase = baseName;
	size_t copyPos = pureBase.find(U8("_copy("));
	if (copyPos != std::string::npos)
	{
		pureBase = pureBase.substr(0, copyPos);
	}

	const std::string prefix = pureBase + U8("_copy(");

	// 既存オブジェクトの中から、同じベース名を持つものの最大番号を探す
	int maxN = 0;
	for (auto&& obj : m_mapObjects)
	{
		const std::string& name = obj->GetObjectName();

		if (name.size() > prefix.size() && name.compare(0, prefix.size(), prefix) == 0)
		{
			size_t numStart = prefix.size();
			size_t numEnd = name.find(')', numStart);

			if (numEnd != std::string::npos)
			{
				int n = atoi(name.substr(numStart, numEnd - numStart).c_str());
				maxN = std::max(maxN, n);
			}
		}
	}

	return pureBase + U8("_copy(") + std::to_string(maxN + 1) + U8(")");
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 現在のシーン状態をスナップショットとして取得
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
MapEditor::SceneSnapshot MapEditor::CaptureSnapshot() const
{
	SceneSnapshot snapshot;
	snapshot.reserve(m_mapObjects.size());

	for (auto&& obj : m_mapObjects)
	{
		ObjectState state;
		state.fileName = obj->GetFileName();
		state.objectName = obj->GetObjectName();
		state.worldMatrix = obj->GetMatrix();
		state.collisionType = obj->GetCollisionType();
		snapshot.push_back(state);
	}

	return snapshot;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// スナップショットからシーンを復元
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::RestoreSnapshot(const SceneSnapshot& snapshot)
{
	m_mapObjects.clear();

	for (auto&& state : snapshot)
	{
		auto spObj = std::make_shared<MapObject>();
		spObj->SetAsset(state.fileName);

		if (!spObj->WorkModel().GetData()) { continue; }

		spObj->SetObjectName(state.objectName);
		spObj->SetWorldMatrix(state.worldMatrix);
		spObj->SetCollisionType(state.collisionType);

		m_mapObjects.push_back(spObj);
	}

	// 選択中インデックスのうち、復元後に存在しなくなった番号だけを取り除く
	// (選択自体はできる限り維持する)
	m_selectedIndices.erase(
		std::remove_if(m_selectedIndices.begin(), m_selectedIndices.end(),
			[this](int idx) { return idx < 0 || idx >= (int)m_mapObjects.size(); }),
		m_selectedIndices.end());
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 変更直前の状態を履歴に積む(新しい操作をしたらRedo履歴は破棄)
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::PushUndoSnapshot()
{
	m_undoStack.push_back(CaptureSnapshot());
	m_redoStack.clear();

	if (m_uqLog) m_uqLog->AddLog(U8("Undo履歴を追加(現在%d件)\n"), (int)m_undoStack.size());

	// 履歴の上限(メモリ対策：古いものから捨てる)
	const size_t kMaxHistory = 50;
	if (m_undoStack.size() > kMaxHistory)
	{
		m_undoStack.erase(m_undoStack.begin());
	}
}

void MapEditor::Undo()
{
	if (m_undoStack.empty()) { return; }

	m_redoStack.push_back(CaptureSnapshot());

	SceneSnapshot prev = m_undoStack.back();
	m_undoStack.pop_back();
	RestoreSnapshot(prev);

	if (m_uqLog) m_uqLog->AddLog(U8("元に戻しました\n"));
}

void MapEditor::Redo()
{
	if (m_redoStack.empty()) { return; }

	m_undoStack.push_back(CaptureSnapshot());

	SceneSnapshot next = m_redoStack.back();
	m_redoStack.pop_back();
	RestoreSnapshot(next);

	if (m_uqLog) m_uqLog->AddLog(U8("やり直しました\n"));
}

// 3D描画(SceneManager::Draw相当のタイミングで呼び出す)
void MapEditor::Draw()
{
	if (m_mapObjects.empty()) { return; }

	KdShaderManager::Instance().m_StandardShader.BeginLit();

	for (auto&& spObj : m_mapObjects)
	{
		spObj->DrawLit();
	}

	KdShaderManager::Instance().m_StandardShader.EndLit();
}
void MapEditor::GuiRelease()
{
	// 初期化されてないなら動作させない
	if (!m_uqLog) return;

	m_uqLog = nullptr;

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
}