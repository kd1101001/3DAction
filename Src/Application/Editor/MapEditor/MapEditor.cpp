#include "../../../Application/main.h"

#include "MapEditor.h"

#include "../../Scene/SceneManager.h"

#include "../../GameSystem/FrustumCuller/FrustumCuller.h"
#include "../../GameObject/Character/WallGrid/WallGrid.h"

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// モデル全体(全メッシュノード)を包む、ワールド空間でのバウンディングボックスを計算する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
namespace
{
	bool ComputeModelBoundingBox(const std::shared_ptr<KdModelData>& spModelData, DirectX::BoundingBox& outBox)
	{
		if (!spModelData) { return false; }

		bool hasAny = false;
		DirectX::BoundingBox merged;

		for (int nodeIdx : spModelData->GetDrawMeshNodeIndices())
		{
			auto&& node = spModelData->GetOriginalNodes()[nodeIdx];
			if (!node.m_spMesh) { continue; }

			DirectX::BoundingBox localBox = node.m_spMesh->GetBoundingBox();

			DirectX::BoundingBox worldBox;
			localBox.Transform(worldBox, node.m_worldTransform);

			if (!hasAny)
			{
				merged = worldBox;
				hasAny = true;
			}
			else
			{
				DirectX::BoundingBox::CreateMerged(merged, merged, worldBox);
			}
		}

		outBox = merged;
		return hasAny;
	}
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 指定した小数点以下の桁数で四捨五入する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
namespace
{
	float RoundToDecimal(float value, int decimalPlaces)
	{
		float scale = (float)std::pow(10.0f, decimalPlaces);
		return std::round(value * scale) / scale;
	}
}

namespace
{
	// float を小数点以下 decimalPlaces 桁の double に丸める
	// (float のまま JSON に入れると 1.2999999523… のように出るため)
	double ToJsonNumber(float value, int decimalPlaces = 3)
	{
		const double _scale = std::pow(10.0, decimalPlaces);
		const double _result = std::round(static_cast<double>(value) * _scale) / _scale;

		return _result + 0.0;	// -0 を 0 にする
	}
}

namespace
{
	// 角度(度)を -180〜180 の範囲にそろえる
	float WrapDegree(float deg)
	{
		while (deg > 180.0f)   deg -= 360.0f;
		while (deg <= -180.0f) deg += 360.0f;

		return deg;
	}

	// 行列を、座標・回転(オイラー角:度)・スケールに分解する
	// ImGuizmoの分解は、Yだけ回しているのに(180,Y,180)のように出ることがある(同じ向きの別の表し方)
	// Xが±90度を超えるときは、同じ向きの別の表し方(X,Zに180度足して、Yを180-Yにする)に直して、
	// Yだけ回したときは(0,Y,0)になるようにする。ついでにYが±90度で止まることもなくなる
	void DecomposeMatrix(const Math::Matrix& mat, float* t, float* r, float* s)
	{
		ImGuizmo::DecomposeMatrixToComponents(&mat.m[0][0], t, r, s);

		if (std::abs(r[0]) > 90.0f)
		{
			r[0] = WrapDegree(r[0] + 180.0f);
			r[1] = WrapDegree(180.0f - r[1]);
			r[2] = WrapDegree(r[2] + 180.0f);
		}
	}
}

MapEditor::MapEditor() {}
MapEditor::~MapEditor() {}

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
	ImGui::StyleColorsClassic();
	// Setup Platform/Renderer bindings
	ImGui_ImplWin32_Init(Application::Instance().GetWindowHandle(), ImVec2((float)w, (float)h));
	ImGui_ImplDX11_Init(KdDirect3D::Instance().WorkDev(), KdDirect3D::Instance().WorkDevContext());

#include "imgui/ja_glyph_ranges.h"
	ImGuiIO& io = ImGui::GetIO();
	ImFontConfig config;
	config.MergeMode = true;
	io.Fonts->AddFontDefault();
	// 日本語対応
	io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\msgothic.ttc", 13.0f, &config, glyphRangesJapanese);
	m_uqLog = std::make_unique<ImGuiAppLog>();


	m_formationEditor.Init();

	// 初回実行時にモデルを読み込む
	if (m_mapObjects.empty())
	{
		LoadJson("Asset/Data/Json/MapData.json");
	}
}

void MapEditor::GuiProcess()
{
	//===========================================================
	// 表示フラグ
	// ----------------------------------------------------------
	// 実行中：false	有効期限切れ：true
	//===========================================================
	if (GetAsyncKeyState(VK_RETURN) & 0x8000)
	{
		if (!m_isKeyFlg)
		{
			m_isExpired = !m_isExpired;
			Application::Instance().SetCursorVisible(!m_isExpired);
		}
		m_isKeyFlg = true;
	}
	else { m_isKeyFlg = false; }

	// ==========================================================
	if (m_isExpired) return;

	// 初期化されてないなら動作させない
	if (!m_uqLog) return;

	//===========================================================
	// 初回フレームでのみ、アセットスキャン&サムネイル生成を実行
	// (KdShaderManager::Init()など、他の初期化が全て完了した後に実行するため)
	//===========================================================
	if (!m_isAssetsScanned)
	{
		ScanAssetFolder();
		m_isAssetsScanned = true;
	}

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

		// マップオブジェクトを選んだら、敵の配置の選択は外す(ギズモが重ならないように)
		if (!m_selectedIndices.empty()) { m_formationEditor.ClearSelection(); }
	}

	//===========================================================
	// アセットのドラッグ&ドロップによる3D空間への配置
	// (ドラッグ中のみ、画面全体を透明なドロップ受付ウィンドウにする)
	//===========================================================
	if (const ImGuiPayload* activePayload = ImGui::GetDragDropPayload())
	{
		if (activePayload->IsDataType("ASSET_MODEL_PATH"))
		{
			ImGui::SetNextWindowPos(ImVec2(0, 0));
			ImGui::SetNextWindowSize(ImVec2((float)m_screenW, (float)m_screenH));
			ImGui::SetNextWindowBgAlpha(0.0f);

			ImGui::Begin("##ViewportDropTarget", nullptr,
				ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
				ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
				ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNav);

			ImGui::InvisibleButton("##DropArea", ImGui::GetWindowSize());

			if (ImGui::BeginDragDropTarget())
			{
				if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_MODEL_PATH"))
				{
					std::string droppedPath(static_cast<const char*>(payload->Data));

					//===========================================================
					// ドロップされた画面座標からレイを飛ばし、Y=0の地面平面と交差する位置を求める
					//===========================================================
					ImVec2 mousePos = ImGui::GetMousePos();

					float ndcX = (2.0f * mousePos.x / m_screenW) - 1.0f;
					float ndcY = 1.0f - (2.0f * mousePos.y / m_screenH);

					const auto& cb = KdShaderManager::Instance().GetCameraCB();
					Math::Matrix invVP = (cb.mView * cb.mProj).Invert();

					Math::Vector3 nearPos = Math::Vector3::Transform(Math::Vector3(ndcX, ndcY, 0.0f), invVP);
					Math::Vector3 farPos = Math::Vector3::Transform(Math::Vector3(ndcX, ndcY, 1.0f), invVP);

					Math::Vector3 rayDir = farPos - nearPos;
					rayDir.Normalize();

					Math::Vector3 dropPos;

					// Y=0平面との交差を計算(ほぼ平行な場合はカメラ前方一定距離に配置)
					if (std::abs(rayDir.y) > 0.0001f)
					{
						float t = -nearPos.y / rayDir.y;
						if (t > 0.0f)
						{
							dropPos = nearPos + rayDir * t;
						}
						else
						{
							dropPos = nearPos + rayDir * 10.0f;
						}
					}
					else
					{
						dropPos = nearPos + rayDir * 10.0f;
					}

					PlaceAssetAt(droppedPath, dropPos);
				}
				ImGui::EndDragDropTarget();
			}

			ImGui::End();
		}
	}

	//===========================================================
	// ギズモ操作モードのショートカットキー
	//===========================================================
	if (!ImGui::GetIO().WantCaptureKeyboard)
	{
		if (ImGui::IsKeyPressed(ImGuiKey_1)) { m_gizmoOperation = ImGuizmo::TRANSLATE; }
		if (ImGui::IsKeyPressed(ImGuiKey_2)) { m_gizmoOperation = ImGuizmo::ROTATE; }
		if (ImGui::IsKeyPressed(ImGuiKey_3)) { m_gizmoOperation = ImGuizmo::SCALE; }

		if (ImGui::IsKeyPressed(ImGuiKey_Delete)) { DeleteSelectedObjects(); }

		// Undo / Redo
		if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z)) { Undo(); }
		if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y)) { Redo(); }

		// コピー&ペースト
		if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_C, false)) { CopySelectedObjects(); }
		if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_V, false)) { PasteClipboard(); }
	}

	//===========================================================
	// マップエディタ本体(一覧・保存/読込・操作系)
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
		ImGui::Checkbox(U8("COLを表示"), &m_isShowCollision);

		ImGui::Separator();

		//===========================================================
		// 保存
		//===========================================================
		static char savePathBuf[256] = "Asset/Data/Json/MapData.json";
		ImGui::InputText(U8("保存先/読み込み元"), savePathBuf, sizeof(savePathBuf));

		if (ImGui::Button(U8("保存")))
		{
			SaveJson(savePathBuf);
		}
		ImGui::SameLine();
		if (ImGui::Button(U8("読み込み")))
		{
			if (m_mapObjects.empty())
			{
				LoadJson(savePathBuf);
			}
			else
			{
				m_pendingLoadPath = savePathBuf;
				ImGui::OpenPopup(U8("読み込み確認"));
			}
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

		ImGui::Separator();

		if (ImGui::Button(U8("コピー (Ctrl+C)")))
		{
			CopySelectedObjects();
		}
		ImGui::SameLine();
		if (ImGui::Button(U8("貼り付け (Ctrl+V)")))
		{
			PasteClipboard();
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
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (ImGui::Button(U8("キャンセル"), ImVec2(120, 0)))
			{
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}
	ImGui::End();

	//===========================================================
	// インスペクタ(選択中オブジェクトの詳細編集)
	//===========================================================
	if (ImGui::Begin(U8("インスペクタ")))
	{
		if (m_selectedIndices.size() == 1)
		{
			auto&& spObj = m_mapObjects[m_selectedIndices[0]];

			bool anyActivated = false;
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

			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			//===========================================================
			// トランスフォーム編集(座標・回転・スケール)
			//===========================================================
			Math::Matrix mat = spObj->GetMatrix();

			float t[3], r[3], s[3];
			DecomposeMatrix(mat, t, r, s);

			bool changed = false;

			changed |= ImGui::DragFloat3(U8("座標"), t, 0.1f);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			changed |= ImGui::DragFloat3(U8("回転"), r, 1.0f);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			changed |= ImGui::DragFloat3(U8("スケール"), s, 0.01f);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			float moveRotY = spObj->GetMoveRotY();
			if (ImGui::DragFloat(U8("イベント回転Y(0なら対象外)"), &moveRotY, 1.0f))
			{
				spObj->SetMoveRotY(moveRotY);
			}
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			int eventId = spObj->GetEventId();
			if (ImGui::DragInt(U8("イベント番号(0始まり)"), &eventId, 0.1f, 0, 99))
			{
				spObj->SetEventId(eventId);
			}
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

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

			UINT flags = spObj->GetHitType();
			bool ground = flags & KdCollider::TypeGround;
			bool bump = flags & KdCollider::TypeBump;
			bool bumpObj = flags & KdCollider::TypeBumpObject;
			bool damage = flags & KdCollider::TypeDamage;
			bool damageLine = flags & KdCollider::TypeDamageLine;
			bool sight = flags & KdCollider::TypeSight;
			bool event = flags & KdCollider::TypeEvent;
			bool cameraWall = flags & KdCollider::TypeCameraWall;

			bool flagChanged = false;

			flagChanged |= ImGui::Checkbox(U8("地形 　 "), &ground);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();
			ImGui::SameLine();

			flagChanged |= ImGui::Checkbox(U8("衝突"), &bump);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			flagChanged |= ImGui::Checkbox(U8("マップ衝突"), &bumpObj);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			flagChanged |= ImGui::Checkbox(U8("攻撃(球)"), &damage);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();
			ImGui::SameLine();

			flagChanged |= ImGui::Checkbox(U8("攻撃(線)"), &damageLine);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			flagChanged |= ImGui::Checkbox(U8("視界 　 "), &sight);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();
			ImGui::SameLine();

			flagChanged |= ImGui::Checkbox(U8("イベント"), &event);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			flagChanged |= ImGui::Checkbox(U8("カメラ衝突"), &cameraWall);
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();
			ImGui::SameLine();

			// 攻撃で壊せるか(樽など)。ONにすると「攻撃(球)」も自動でONになる
			bool breakable = spObj->IsBreakable();
			if (ImGui::Checkbox(U8("壊せる"), &breakable))
			{
				spObj->SetBreakable(breakable);
				flagChanged = true;
			}
			anyActivated |= ImGui::IsItemActivated();
			anyDeactivatedAfterEdit |= ImGui::IsItemDeactivatedAfterEdit();

			if (flagChanged)
			{
				UINT newFlags = KdCollider::TypeEditorPick;
				if (ground)     newFlags |= KdCollider::TypeGround;
				if (bump)       newFlags |= KdCollider::TypeBump;
				if (bumpObj)    newFlags |= KdCollider::TypeBumpObject;
				if (damage)     newFlags |= KdCollider::TypeDamage;
				if (damageLine) newFlags |= KdCollider::TypeDamageLine;
				if (sight)      newFlags |= KdCollider::TypeSight;
				if (event)      newFlags |= KdCollider::TypeEvent;
				if (cameraWall) newFlags |= KdCollider::TypeCameraWall;
				if (breakable)  newFlags |= KdCollider::TypeDamage;
				spObj->SetHitType(newFlags);
			}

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
		else
		{
			ImGui::TextDisabled(U8("オブジェクトが選択されていません"));

			ImGui::Separator();

			//===========================================================
			// オブジェクト一覧
			//===========================================================
			for (int i = 0; i < (int)m_mapObjects.size(); ++i)
			{
				auto&& obj = m_mapObjects[i];

				ImGui::PushID(i);

				bool selected = IsSelected(i);

				if (ImGui::Selectable(obj->GetObjectName().c_str(), selected))
				{
					if (ImGui::GetIO().KeyCtrl) { ToggleSelect(i); }
					else { SelectOnly(i); }
				}

				ImGui::PopID();
			}
		}
	}
	ImGui::End();

	//===========================================================
	// アセットブラウザ
	//===========================================================
	if (ImGui::Begin(U8("アセットブラウザ")))
	{
		if (ImGui::Button(U8("更新")))
		{
			ScanAssetFolder();
		}
		ImGui::TextDisabled(U8("(%s 配下 / %d件)"), m_assetFolderPath.c_str(), (int)m_assetEntries.size());

		ImGui::Separator();

		constexpr float kThumbnailSize = 64.0f;

		for (int i = 0; i < (int)m_assetEntries.size(); ++i)
		{
			auto&& asset = m_assetEntries[i];

			ImGui::PushID(i);

			//===========================================================
			// サムネイル画像ボタン(生成済みならアイコン、無ければ仮ボタン)
			//===========================================================
			if (asset.thumbnail)
			{
				ImGui::ImageButton(asset.fileName.c_str(),
					(ImTextureID)(intptr_t)asset.thumbnail->WorkSRView(),
					ImVec2(kThumbnailSize, kThumbnailSize));
			}
			else
			{
				ImGui::Button(asset.fileName.c_str(), ImVec2(kThumbnailSize, kThumbnailSize));
			}

			//===========================================================
			// ドラッグ開始:このアセットのパスをペイロードとして渡す
			//===========================================================
			if (ImGui::BeginDragDropSource())
			{
				ImGui::SetDragDropPayload("ASSET_MODEL_PATH", asset.filePath.c_str(), asset.filePath.size() + 1);
				ImGui::Text(U8("%s を配置"), asset.fileName.c_str());
				ImGui::EndDragDropSource();
			}

			ImGui::TextWrapped("%s", asset.fileName.c_str());

			ImGui::PopID();

			ImGui::Separator();
		}
	}
	ImGui::End();

	m_formationEditor.DrawGui();

	// 敵の配置を一覧で選んだら、マップオブジェクトの選択は外す
	if (m_formationEditor.TakeSelectionChanged()) { ClearSelection(); }

	//===========================================================
	// ImGuizmo表示(選択中オブジェクトがある場合のみ)
	//===========================================================
	if (!m_selectedIndices.empty() && !m_formationEditor.HasSelection())
	{
		const auto& cb = KdShaderManager::Instance().GetCameraCB();

		ImGuizmo::SetOrthographic(false);

		//===========================================================
		// Ctrlキー押下時のスナップ値
		//===========================================================
		bool  isSnapEnable = ImGui::GetIO().KeyCtrl;
		float translateSnap[3] = { 0.1f, 0.1f, 0.1f };
		float rotateSnap[3] = { 5.0f, 5.0f, 5.0f };
		float scaleSnap[3] = { 0.1f, 0.1f, 0.1f };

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
		if (!ImGuizmo::IsUsing())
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
					DecomposeMatrix(m_gizmoDragStartMatrices[i], startT, startR, startS);

					// ドラッグ終了時点の値
					float t[3], r[3], s[3];
					DecomposeMatrix(m, t, r, s);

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

			// ドラッグ開始に備えたスナップショット更新
			Math::Vector3 pivotPos = Math::Vector3::Zero;
			for (int idx : m_selectedIndices)
			{
				pivotPos += m_mapObjects[idx]->GetPos();
			}
			pivotPos /= (float)m_selectedIndices.size();

			m_gizmoPivotMatrix = Math::Matrix::CreateTranslation(pivotPos);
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

	// 敵の配置のギズモ(選択中の配置がある場合のみ)
	if (m_formationEditor.HasSelection())
	{
		const auto& cb = KdShaderManager::Instance().GetCameraCB();
		m_formationEditor.DrawGizmo(cb.mView, cb.mProj);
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

	char tmpStr[512] = {};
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
		DecomposeMatrix(mat, t, r, s);

		nlohmann::json objJson;
		objJson["name"] = spObj->GetObjectName();
		objJson["asset"] = spObj->GetFileName();

		objJson["pos"] = { ToJsonNumber(t[0]), ToJsonNumber(t[1]), ToJsonNumber(t[2]) };
		objJson["rot"] = { ToJsonNumber(r[0]), ToJsonNumber(r[1]), ToJsonNumber(r[2]) };
		objJson["scale"] = { ToJsonNumber(s[0]), ToJsonNumber(s[1]), ToJsonNumber(s[2]) };

		objJson["collisionType"] = spObj->GetHitType();

		if (spObj->IsEventObject())
		{
			objJson["moveRotY"] = ToJsonNumber(spObj->GetMoveRotY());
			objJson["eventId"] = spObj->GetEventId();
		}

		if (spObj->IsBreakable())
		{
			objJson["breakable"] = true;
		}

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

	// このLoadJson呼び出し内だけで有効な、パス→モデルデータのキャッシュ
	std::unordered_map<std::string, std::shared_ptr<KdModelData>> loadedModelCache;

	for (auto&& objJson : root["objects"])
	{
		std::string assetPath = objJson.value("asset", std::string());
		if (assetPath.empty()) { continue; }

		auto spObj = std::make_shared<MapObject>();

		// ローカルキャッシュを検索する
		auto it = loadedModelCache.find(assetPath);
		if (it != loadedModelCache.end())
		{
			// キャッシュにあれば再ロードせず使い回す
			spObj->SetAsset(it->second, assetPath);
		}
		else
		{
			// 初めて出てきたパスなら実際に読み込み、キャッシュに登録する
			spObj->SetAsset(assetPath);

			if (spObj->GetModel())
			{
				loadedModelCache[assetPath] = spObj->GetModel();
			}
		}

		if (!spObj->GetModel())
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

		spObj->SetHitType(objJson.value("collisionType", (UINT)KdCollider::TypeEditorPick));

		spObj->SetMoveRotY(objJson.value("moveRotY", 0.0f));
		spObj->SetEventId(objJson.value("eventId", 0));
		spObj->SetBreakable(objJson.value("breakable", false));

		m_mapObjects.push_back(spObj);

		SceneManager::Instance().AddObject(spObj);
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

	if (ext == "gltf")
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

	if (!spObj->GetModel())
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

	std::list<KdCollider::CollisionResult> results;
	for (int i = 0; i < (int)m_mapObjects.size(); ++i)
	{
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
		if (ctrlHeld) { ToggleSelect(hitIndex); }   // Ctrl+クリック：追加/除外
		else { SelectOnly(hitIndex); }     // 通常クリック：単一選択に切り替え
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
			m_mapObjects[idx]->SetExpired(true);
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
		state.collisionType = obj->GetHitType();
		state.moveRotY = obj->GetMoveRotY();
		state.eventId = obj->GetEventId();
		state.isBreakable = obj->IsBreakable();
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

		if (!spObj->GetModel()) { continue; }

		// 連番付きの一意な名前を生成
		spObj->SetObjectName(GenerateUniqueCopyName(state.objectName));

		// 元の位置と完全に重ならないよう、少しだけずらして配置する
		Math::Matrix mat = state.worldMatrix;
		mat.Translation(mat.Translation() + Math::Vector3(1.0f, 0.0f, 1.0f));
		spObj->SetWorldMatrix(mat);

		spObj->SetHitType(state.collisionType);
		spObj->SetMoveRotY(state.moveRotY);
		spObj->SetEventId(state.eventId);
		spObj->SetBreakable(state.isBreakable);
		m_mapObjects.push_back(spObj);
		newIndices.push_back((int)m_mapObjects.size() - 1);

		SceneManager::Instance().AddObject(spObj);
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
		state.collisionType = obj->GetHitType();
		state.moveRotY = obj->GetMoveRotY();
		state.eventId = obj->GetEventId();
		state.isBreakable = obj->IsBreakable();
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

		if (!spObj->GetModel()) { continue; }

		spObj->SetObjectName(state.objectName);
		spObj->SetWorldMatrix(state.worldMatrix);
		spObj->SetHitType(state.collisionType);
		spObj->SetMoveRotY(state.moveRotY);
		spObj->SetEventId(state.eventId);
		spObj->SetBreakable(state.isBreakable);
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

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// モデルデータの検索
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
std::shared_ptr<KdModelData> MapEditor::FindCachedModelData(const std::string& path) const
{
	for (auto&& asset : m_assetEntries)
	{
		if (asset.filePath == path) { return asset.spModel; }
	}

	return nullptr;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 指定フォルダ直下のgltfファイルを一覧化する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::ScanAssetFolder()
{
	m_assetEntries.clear();

	if (!std::filesystem::exists(m_assetFolderPath)) { return; }

	// recursive_directory_iteratorでサブフォルダの中も探索する
	for (auto&& entry : std::filesystem::recursive_directory_iterator(m_assetFolderPath))
	{
		if (!entry.is_regular_file()) { continue; }

		std::string ext = entry.path().extension().string();
		std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

		if (ext != ".gltf") { continue; }

		// LOD用のモデル(Xxx_LOD1 / Xxx_LOD2)は、配置するものではないので一覧に出さない
		const std::string stem = entry.path().stem().string();
		if (stem.find("_LOD") != std::string::npos) { continue; }

		AssetEntry asset;
		asset.fileName = entry.path().stem().string();
		asset.filePath = entry.path().string();
		asset.spModel = KdAssets::Instance().m_modeldatas.GetData(asset.filePath);

		m_assetEntries.push_back(asset);
	}

	GenerateThumbnails();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 全アセット分のサムネイルをまとめて生成する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::GenerateThumbnails()
{
	const int kThumbnailSize = 128;

	for (auto&& asset : m_assetEntries)
	{
		asset.thumbnail = RenderThumbnail(asset.spModel, kThumbnailSize);
	}
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 指定モデルをオフスクリーンレンダリングし、サムネイル画像として返す
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
std::shared_ptr<KdTexture> MapEditor::RenderThumbnail(const std::shared_ptr<KdModelData>& spModelData, int size)
{
	if (!spModelData) { return nullptr; }

	auto colorTex = std::make_shared<KdTexture>();
	if (!colorTex->CreateRenderTarget(size, size, DXGI_FORMAT_R8G8B8A8_UNORM)) { return nullptr; }

	auto depthTex = std::make_shared<KdTexture>();
	if (!depthTex->CreateDepthStencil(size, size)) { return nullptr; }

	auto* devContext = KdDirect3D::Instance().WorkDevContext();

	//===========================================================
	// 変更する「前」に、元のビューポート・カメラ設定を退避しておく
	//===========================================================
	Math::Viewport orgViewport;
	KdDirect3D::Instance().CopyViewportInfo(orgViewport);

	auto		 prevCameraCB = KdShaderManager::Instance().GetCameraCB();
	Math::Matrix prevCamWorld = prevCameraCB.mView.Invert();

	//===========================================================
	// 描画先をサムネイル用テクスチャに切り替え
	//===========================================================
	ID3D11RenderTargetView* rtv = colorTex->WorkRTView();
	ID3D11DepthStencilView* dsv = depthTex->WorkDSView();
	devContext->OMSetRenderTargets(1, &rtv, dsv);

	D3D11_VIEWPORT vp = {};
	vp.Width = (float)size;
	vp.Height = (float)size;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	devContext->RSSetViewports(1, &vp);

	float clearCol[4] = { 0.15f, 0.15f, 0.15f, 1.0f };
	devContext->ClearRenderTargetView(rtv, clearCol);
	devContext->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);

	//===========================================================
	// モデルのバウンディングボックスから、ちょうどいいカメラ距離・注視点を自動計算
	//===========================================================
	DirectX::BoundingBox bbox;
	bool hasBBox = ComputeModelBoundingBox(spModelData, bbox);

	Math::Vector3 center = Math::Vector3::Zero;
	float radius = 2.0f; // バウンディングボックスが取れなかった場合のフォールバック値

	if (hasBBox)
	{
		center = Math::Vector3(bbox.Center.x, bbox.Center.y, bbox.Center.z);
		Math::Vector3 extents(bbox.Extents.x, bbox.Extents.y, bbox.Extents.z);
		radius = extents.Length(); // バウンディングボックスの対角半分の長さ
	}

	constexpr float kFovY = DirectX::XMConvertToRadians(45.0f);
	constexpr float kMarginRate = 0.9f; // 余白の余裕分(大きいほどモデルが小さく写る)

	float distance = (radius / sinf(kFovY * 0.5f)) * kMarginRate;

	// カメラの見る角度(斜め上から見下ろす方向ベクトル)
	Math::Vector3 dir(0.8f, 0.8f, -0.8f);
	dir.Normalize();

	Math::Vector3 eyePos = center + dir * distance;

	Math::Matrix desiredView = Math::Matrix::CreateLookAt(eyePos, center, Math::Vector3::Up);
	Math::Matrix camWorldForThumbnail = desiredView.Invert();

	Math::Matrix proj = Math::Matrix::CreatePerspectiveFieldOfView(kFovY, 1.0f, 0.1f, distance + radius * 2.0f + 1.0f);

	KdShaderManager::Instance().WriteCBCamera(camWorldForThumbnail, proj);

	//===========================================================
	// カリング設定を明示的に指定する(直前の描画設定を引き継がないようにする)
	//===========================================================
	KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullFront);

	KdShaderManager::Instance().m_StandardShader.BeginLit();
	KdShaderManager::Instance().m_StandardShader.DrawModel(*spModelData, Math::Matrix::Identity);
	KdShaderManager::Instance().m_StandardShader.EndLit();

	KdShaderManager::Instance().UndoRasterizerState();

	//===========================================================
	// 描画先・ビューポート・カメラ設定を「退避しておいた値」に戻す
	//===========================================================
	ID3D11RenderTargetView* backRTV = KdDirect3D::Instance().WorkBackBuffer()->WorkRTView();
	ID3D11DepthStencilView* backDSV = KdDirect3D::Instance().WorkZBuffer()->WorkDSView();
	devContext->OMSetRenderTargets(1, &backRTV, backDSV);

	D3D11_VIEWPORT restoreVp = {};
	restoreVp.TopLeftX = orgViewport.x;
	restoreVp.TopLeftY = orgViewport.y;
	restoreVp.Width = orgViewport.width;
	restoreVp.Height = orgViewport.height;
	restoreVp.MinDepth = orgViewport.minDepth;
	restoreVp.MaxDepth = orgViewport.maxDepth;
	devContext->RSSetViewports(1, &restoreVp);

	KdShaderManager::Instance().WriteCBCamera(prevCamWorld, prevCameraCB.mProj);

	return colorTex;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 指定ワールド座標に新規オブジェクトを配置する(アセットブラウザからのドロップ用)
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void MapEditor::PlaceAssetAt(const std::string& path, const Math::Vector3& worldPos)
{
	PushUndoSnapshot();

	auto spObj = std::make_shared<MapObject>();

	std::shared_ptr<KdModelData> cached = FindCachedModelData(path);
	if (cached)
	{
		spObj->SetAsset(cached, path);	// ← キャッシュ済みなので再ロードなし
	}
	else
	{
		spObj->SetAsset(path);			// ← 念のためのフォールバック(通常ここには来ない)
	}

	if (!spObj->GetModel())
	{
		if (m_uqLog) m_uqLog->AddLog(U8("読み込み失敗: %s\n"), path.c_str());
		return;
	}

	std::string stem = std::filesystem::path(path).stem().string();
	spObj->SetObjectName(stem);
	spObj->SetPos(worldPos);

	m_mapObjects.push_back(spObj);
	SelectOnly((int)m_mapObjects.size() - 1);

	if (m_uqLog) m_uqLog->AddLog(U8("配置しました: %s\n"), path.c_str());

	SceneManager::Instance().AddObject(spObj);
}

void MapEditor::GuiRelease()
{
	// 初期化されてないなら動作させない
	if (!m_uqLog) return;

	m_uqLog = nullptr;

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	m_assetEntries.clear();
}

void MapEditor::DrawDebug()
{
	if (m_isExpired) return;

	m_formationEditor.DrawDebug();

	DrawCollisionWire();
}

void MapEditor::DrawLitMDInstanced()
{
	if (!m_isExpired)
	{
		m_formationEditor.DrawLitMDInstanced();
	}

	if (m_mapObjects.empty()) return;

	// 同じモデルデータを使っているオブジェクト同士をグループ化する
	std::unordered_map<KdModelData*, std::shared_ptr<KdModelData>> uniqueModel;
	std::unordered_map<KdModelData*, std::vector<Math::Matrix>> batchWorlds;
	std::unordered_set<KdModelData*> groundBatches;

	FrustumCuller& culler = FrustumCuller::Instance();

	// LODの切り替えに使うカメラ位置(エディタを使っている間は、いつも元のモデルで描く)
	const Math::Vector3 _camPos = KdShaderManager::Instance().GetCameraCB().CamPos;

	for (auto& mapObj : m_mapObjects)
	{
		auto model = mapObj->GetModel();
		if (!model) continue;

		// 壊れたオブジェクトは描かない
		if (mapObj->IsBroken()) continue;

		// 視錐台に全くかかっていないオブジェクトは、描画リストに入れない(範囲は元のモデルで判定)
		if (!culler.IsModelVisibleOBB(model, mapObj->GetMatrix())) continue;

		// 距離に合ったLODのモデルを選ぶ。同じモデル同士が、そのまま1つのまとまりになる
		const std::shared_ptr<KdModelData> drawModel = m_isExpired ? mapObj->GetDrawModel(_camPos) : model;

		KdModelData* pKey = drawModel.get();

		uniqueModel[pKey] = drawModel;
		batchWorlds[pKey].push_back(mapObj->GetMatrix());

		if (mapObj->GetFileName() == m_groundPath)
		{
			groundBatches.insert(pKey);
		}
	}

	for (auto& [pKey, worlds] : batchWorlds)
	{
		bool isTiling = groundBatches.count(pKey) > 0;

		if (isTiling)
		{
			KdShaderManager::Instance().m_StandardShader.SetUVTiling(m_groundUVTiling);
			KdShaderManager::Instance().WriteCBColorSphereEnable(true);
			KdShaderManager::Instance().WriteCBColorBoxEnable(true);
		}

		KdShaderManager::Instance().m_StandardShader.DrawStaticModelInstanced(
			uniqueModel[pKey], worlds);

		if (isTiling)
		{
			KdShaderManager::Instance().WriteCBColorSphereEnable(false);
			KdShaderManager::Instance().WriteCBColorBoxEnable(false);
		}
	}
}

void MapEditor::GenerateDepthMapFromLightMDInstanced()
{
	if (m_mapObjects.empty()) return;

	// 同じモデルデータを使っているオブジェクト同士をグループ化する
	std::unordered_map<KdModelData*, std::shared_ptr<KdModelData>> uniqueModel;
	std::unordered_map<KdModelData*, std::vector<Math::Matrix>> batchWorlds;

	FrustumCuller& _culler = FrustumCuller::Instance();

	for (auto& mapObj : m_mapObjects)
	{
		auto model = mapObj->GetModel();
		if (!model) continue;

		// 壊れたオブジェクトは影も出さない
		if (mapObj->IsBroken()) continue;

		// 影の範囲に全くかかっていないオブジェクトは、描画リストに入れない
		if (!_culler.IsModelShadowVisibleOBB(model, mapObj->GetMatrix())) continue;

		// 影は、細かい形が見えにくいので、一番軽いLODで描く(エディタを使っている間は元のモデル)
		const std::shared_ptr<KdModelData> shadowModel = model;

		KdModelData* pKey = shadowModel.get();

		uniqueModel[pKey] = shadowModel;
		batchWorlds[pKey].push_back(mapObj->GetMatrix());
	}

	for (auto& [pKey, worlds] : batchWorlds)
	{
		KdShaderManager::Instance().m_StandardShader.DrawStaticModelInstanced(
			uniqueModel[pKey], worlds);
	}
}

void MapEditor::RebuildBumpCache()
{
	m_bumpMapObjects.clear();

	for (auto& spObj : m_mapObjects)
	{
		// 壊れたオブジェクトは、壁として扱わない
		if (spObj->IsBroken()) continue;

		if (spObj->GetHitType() & KdCollider::TypeBumpObject)
		{
			m_bumpMapObjects.push_back(spObj);
		}
	}

	// 壁の数・種類・位置が変わったときだけ、グリッドを作り直す
	size_t _signature = m_bumpMapObjects.size();
	for (const auto& spObj : m_bumpMapObjects)
	{
		const Math::Matrix& _m = spObj->GetMatrix();
		_signature = _signature * 31 + std::hash<const void*>()(spObj.get());
		for (int i = 0; i < 16; ++i)
		{
			_signature = _signature * 31 + std::hash<float>()((&_m._11)[i]);
		}
	}

	if (!m_spWallGrid || _signature != m_wallGridSignature)
	{
		if (!m_spWallGrid) m_spWallGrid = std::make_shared<WallGrid>();
		m_spWallGrid->Build(m_bumpMapObjects);
		m_wallGridSignature = _signature;
	}
}

void MapEditor::RestoreBrokenObjects()
{
	for (auto& spObj : m_mapObjects)
	{
		spObj->Restore();
	}
}

void MapEditor::ResolveWall(Math::Vector3& pos, float radius, float resolveRatio) const
{
	if (!m_spWallGrid) return;

	m_spWallGrid->Resolve(pos, radius, resolveRatio);
}

std::vector<std::weak_ptr<MapObject>> MapEditor::FindMapObjects(const std::vector<std::string>& nameVec) const
{
	std::vector<std::weak_ptr<MapObject>> _mapObjects;

	for (const auto& _str : nameVec)
	{
		for (const auto& _spObj : m_mapObjects)
		{
			if (_str == _spObj->GetObjectName())
			{
				_mapObjects.push_back(_spObj);
				break;
			}
		}
	}

	return _mapObjects;
}

std::vector<std::weak_ptr<MapObject>> MapEditor::FindEventMapObjects() const
{
	std::vector<std::weak_ptr<MapObject>> _mapObjects;

	for (const auto& _spObj : m_mapObjects)
	{
		if (_spObj->IsEventObject())
		{
			_mapObjects.push_back(_spObj);
		}
	}

	return _mapObjects;
}

std::vector<std::weak_ptr<MapObject>> MapEditor::FindNameMapObjects(const std::string& objName) const
{
	std::vector<std::weak_ptr<MapObject>> _mapObjects;

	for (const auto& _spObj : m_mapObjects)
	{
		std::string pureBase = _spObj->GetObjectName();
		size_t copyPos = pureBase.find(U8("_copy("));
		if (copyPos != std::string::npos)
		{
			pureBase = pureBase.substr(0, copyPos);
		}

		if (pureBase == objName)
		{
			_mapObjects.push_back(_spObj);
		}
	}

	return _mapObjects;
}

std::weak_ptr<MapObject> MapEditor::FindNameMapObject(const std::string& objName) const
{
	const auto _found = FindNameMapObjects(objName);
	return _found.empty() ? std::weak_ptr<MapObject>() : _found.front();
}

void MapEditor::DrawCollisionWire()
{
	if (!m_isShowCollision) return;

	if (!m_upDebugWire)
	{
		m_upDebugWire = std::make_unique<KdDebugWireFrame>();
	}

	for (auto& spObj : m_mapObjects)
	{
		const auto _spModel = spObj->GetModel();
		if (!_spModel || spObj->IsBroken()) continue;

		// COLノードを持たないモデルは、見た目 = 判定なので描かない
		const auto& _colNodes = _spModel->GetCollisionMeshNodeIndices();
		if (_colNodes == _spModel->GetDrawMeshNodeIndices()) continue;

		const auto& _nodes = _spModel->GetOriginalNodes();

		for (int nodeIdx : _colNodes)
		{
			const auto& _node = _nodes[nodeIdx];
			if (!_node.m_spMesh) continue;

			const Math::Matrix _mat = _node.m_worldTransform * spObj->GetMatrix();
			const auto& _positions = _node.m_spMesh->GetVertexPositions();

			for (const auto& face : _node.m_spMesh->GetFaces())
			{
				const Math::Vector3 _a = Math::Vector3::Transform(_positions[face.Idx[0]], _mat);
				const Math::Vector3 _b = Math::Vector3::Transform(_positions[face.Idx[1]], _mat);
				const Math::Vector3 _c = Math::Vector3::Transform(_positions[face.Idx[2]], _mat);

				m_upDebugWire->AddDebugLine(_a, _b, kGreenColor);
				m_upDebugWire->AddDebugLine(_b, _c, kGreenColor);
				m_upDebugWire->AddDebugLine(_c, _a, kGreenColor);
			}
		}
	}

	// COLは壁の見た目の内側にあるので、奥でも見えるよう深度テストを切る
	KdShaderManager::Instance().ChangeDepthStencilState(KdDepthStencilState::ZDisable);
	m_upDebugWire->Draw();
	KdShaderManager::Instance().UndoDepthStencilState();
}