#include "FormationEditor.h"

#include "../MapEditor/MapEditor.h"

#include "../../GameObject/Character/Enemy/Formation/FormationGenerator.h"

#include "AssetManager.h"

void FormationEditor::Init()
{
	m_upDebugWire = std::make_unique<KdDebugWireFrame>();

	m_spEnemyModel = KdAssets::Instance().m_modeldatas.GetData(ASSET_MGR.GetFilePath("EnemyLOD3"));

	LoadJson(m_pathBuf);
}

void FormationEditor::SaveJson(const std::string& path)
{
	nlohmann::json _root;
	_root["Version"] = 1;
	_root["Placements"] = m_placements;

	// --- ファイルの書き込み ---
	std::ofstream _ofs(path);
	if (!_ofs)
	{
		MapEditor::Instance().AddLog(U8("保存失敗: %s\n"), path.c_str());
		return;
	}

	_ofs << _root.dump(1, '\t');
	MapEditor::Instance().AddLog(U8("保存しました: %s\n"), path.c_str());
}

void FormationEditor::LoadJson(const std::string& path)
{
	// --- ファイルの読み込み ---
	std::ifstream _ifs(path);
	if (!_ifs)
	{
		MapEditor::Instance().AddLog(U8("読み込み失敗(ファイルが開けません): %s\n"), path.c_str());
		return;
	}

	std::vector<FormationPlacement> _loaded;
	try
	{
		nlohmann::json _json;
		_ifs >> _json;	// 書き方の誤りがあれば、ここで例外
		_loaded = _json.at("Placements").get<std::vector<FormationPlacement>>();	// キーがない、型が違う場合も例外
	}
	catch (const std::exception& e)
	{
		MapEditor::Instance().AddLog(U8("JSON解析エラー: %s\n"), e.what());
		return;
	}

	m_placements = std::move(_loaded);
	m_selectedIndex = -1;
}

void FormationEditor::DrawGui()
{
	if (ImGui::Begin(U8("敵の配置")))
	{
		// 保存・読み込み
		ImGui::InputText(U8("保存先/読み込み元"), m_pathBuf, sizeof(m_pathBuf));
		if (ImGui::Button(U8("保存"))) { SaveJson(m_pathBuf); }
		ImGui::SameLine();
		if (ImGui::Button(U8("読み込み"))) { LoadJson(m_pathBuf); }

		ImGui::Separator();

		// 追加・削除
		if (ImGui::Button(U8("追加"))) { AddPlacement(); }
		ImGui::SameLine();
		if (ImGui::Button(U8("削除"))) { DeleteSelected(); }

		// ウェーブごとの合計
		for (int wave = 0; wave < kWaveCount; ++wave)
		{
			ImGui::Text(U8("ウェーブ%d：%d体"), wave + 1, GetWaveTotalCount(wave));
		}

		ImGui::Separator();

		// 一覧
		for (int i = 0; i < (int)m_placements.size(); ++i)
		{
			char _label[64];
			snprintf(_label, sizeof(_label), "ID:%d  W%d  x%d",
				m_placements[i].id, m_placements[i].wave + 1, m_placements[i].spawnNum);

			ImGui::PushID(i);
			if (ImGui::Selectable(_label, i == m_selectedIndex)) { m_selectedIndex = i; m_isSelectionChanged = true; }
			ImGui::PopID();
		}

		ImGui::Separator();

		// 選択中の編集欄(範囲内のときだけ)
		if (m_selectedIndex >= 0 && m_selectedIndex < (int)m_placements.size())
		{
			auto& _p = m_placements[m_selectedIndex];

			ImGui::Text(U8("ID：%d"), _p.id);

			const char* _typeNames[] = { U8("一列"), U8("円形"), U8("まばら"), U8("四角形") };
			int			_type = (int)_p.type;
			bool		_isChanged = false;

			if (ImGui::Combo(U8("種別"), &_type, _typeNames, IM_ARRAYSIZE(_typeNames)))
			{
				_p.type = (FormationType)_type;
				_isChanged = true;
			}

			// 敵の種類
			const char* _enemyTypeNames[] = { U8("足軽"), U8("門番"), U8("将軍") };
			int			_enemyType = (int)_p.enemyType;
			if (ImGui::Combo(U8("敵の種類"), &_enemyType, _enemyTypeNames, IM_ARRAYSIZE(_enemyTypeNames)))
			{
				_p.enemyType = (EnemyType)_enemyType;
				_isChanged = true;
			}

			_isChanged |= ImGui::DragFloat3(U8("座標"), &_p.pos.x, 0.1f);
			_isChanged |= ImGui::DragFloat(U8("配置の角度Y"), &_p.angY, 1.0f, 0.0f, 360.0f);

			// 敵同士の距離(まばらは、この1.5倍が最低距離になる)
			_isChanged |= ImGui::DragFloat(U8("敵同士の距離"), &_p.spacing, 0.05f, kMinFormationSpacing, 10.0f);
			ImGui::TextDisabled(U8("※足軽の距離。門番・将軍は大きさに合わせて自動で広がります"));

			if (_p.enemyType == EnemyType::Shogun)
			{
				// 将軍は1体だけ
				_p.spawnNum = 1;
				ImGui::TextDisabled(U8("※将軍は1体だけ出せます"));
			}
			else
			{
				_isChanged |= ImGui::DragInt(U8("数"), &_p.spawnNum, 1.0f, 1, 1000);
			}

			// 四角形のときだけ、横の数を編集する(縦の数は 数 ÷ 横 で自動)
			if (_p.type == FormationType::Rect)
			{
				_isChanged |= ImGui::DragInt(U8("横の数"), &_p.columns, 0.2f, 1, 100);
				_p.columns = std::max(1, _p.columns);

				const int _cols = std::clamp(_p.columns, 1, std::max(1, _p.spawnNum));
				ImGui::Text(U8("縦の数：%d"), (_p.spawnNum + _cols - 1) / _cols);
			}

			// 敵の向き
			const char* _facingNames[] = { U8("配置の角度と同じ"), U8("固定"), };
			int			_facing = (int)_p.facingMode;
			if (ImGui::Combo(U8("敵の向き"), &_facing, _facingNames, IM_ARRAYSIZE(_facingNames)))
			{
				_p.facingMode = (FacingMode)_facing;
				_isChanged = true;
			}
			if (_p.facingMode == FacingMode::Fixed)
			{
				_isChanged |= ImGui::DragFloat(U8("敵の向きY"), &_p.enemyAngY, 1.0f, 0.0f, 360.0f);
			}

			// まばらのときだけ、散らばり方と範囲を編集する
			if (_p.type == FormationType::Sparse)
			{
				_isChanged |= ImGui::InputInt(U8("配置パターン"), &_p.seed);
				_isChanged |= ImGui::DragFloat(U8("散らばる範囲(半径)"), &_p.sparseRadius, 0.1f, 1.0f, 200.0f);
				ImGui::TextDisabled(U8("※範囲が狭すぎる場合は、自動で広がります"));
			}


			const char* _waveNames[] = { U8("ウェーブ1"), U8("ウェーブ2"), U8("ウェーブ3") };
			ImGui::Combo(U8("ウェーブ"), &_p.wave, _waveNames, IM_ARRAYSIZE(_waveNames));

			if (_isChanged) { m_isShapeDirty = true; }
		}
	}
	ImGui::End();
}

void FormationEditor::DrawDebug()
{
	if (!m_upDebugWire) return;

	if (m_isShapeDirty || m_debugShapes.size() != m_placements.size())
	{
		RebuildCache();
	}

	for (int i = 0; i < (int)m_debugShapes.size(); ++i)
	{
		const auto& _shape = m_debugShapes[i];
		const Math::Color	_color = (i == m_selectedIndex) ? kWhiteColor : kRedColor;

		if (_shape.m_isBox)
		{
			m_upDebugWire->AddDebugBox(_shape.m_matrix, _shape.m_halfSize, Math::Vector3::Zero, true, _color);
		}
		else
		{
			m_upDebugWire->AddDebugSphere(_shape.m_matrix.Translation(), _shape.m_radius, _color);
		}
	}

	m_upDebugWire->Draw();
}

void FormationEditor::DrawLitMDInstanced()
{
	UpdateCache();

	if (!m_spEnemyModel || m_previewWorlds.empty()) return;

	KdShaderManager::Instance().m_StandardShader.DrawStaticModelInstanced(m_spEnemyModel, m_previewWorlds);
}

void FormationEditor::DrawGizmo(const Math::Matrix& view, const Math::Matrix& proj)
{
	if (!HasSelection()) return;

	auto& _p = m_placements[m_selectedIndex];

	// 配置の座標を原点とする行列(移動のみ)
	Math::Matrix _world = Math::Matrix::CreateTranslation(_p.pos);

	// Ctrlキー押下中は 0.1 刻み(マップオブジェクトと同じ)
	const float		_snap[3] = { 0.1f, 0.1f, 0.1f };
	const float* _pSnap = ImGui::GetIO().KeyCtrl ? _snap : nullptr;

	ImGuizmo::SetOrthographic(false);

	if (ImGuizmo::Manipulate(
		&view.m[0][0],
		&proj.m[0][0],
		ImGuizmo::TRANSLATE,
		ImGuizmo::WORLD,
		&_world.m[0][0],
		nullptr,
		_pSnap))
	{
		_p.pos = _world.Translation();
		m_isShapeDirty = true;
	}
}

void FormationEditor::AddPlacement()
{
	FormationPlacement _placement;
	_placement.id = GetNextId();
	m_placements.push_back(_placement);
	m_selectedIndex = (int)m_placements.size() - 1;
	m_isSelectionChanged = true;
}

void FormationEditor::DeleteSelected()
{
	if (m_selectedIndex < 0 || m_selectedIndex >= (int)m_placements.size()) return;
	m_placements.erase(m_placements.begin() + m_selectedIndex);
	m_selectedIndex = -1;
}

int FormationEditor::GetNextId() const
{
	int _id = -1;

	for (const auto& placement : m_placements)
	{
		_id = std::max(_id, placement.id);
	}

	return _id + 1;
}

int FormationEditor::GetWaveTotalCount(int wave) const
{
	int _count = 0;
	for (const auto& placement : m_placements)
	{
		if (placement.wave == wave)
		{
			_count += placement.spawnNum;
		}
	}

	return _count;
}

void FormationEditor::UpdateCache()
{
	if (m_isShapeDirty || m_debugShapes.size() != m_placements.size())
	{
		RebuildCache();
	}
}

void FormationEditor::RebuildCache()
{
	m_debugShapes.clear();
	m_debugShapes.reserve(m_placements.size());
	m_previewWorlds.clear();

	for (const auto& placement : m_placements)
	{
		FormationPlacement _local = placement;
		_local.pos = Math::Vector3::Zero;
		_local.angY = 0.0f;

		DebugShape _shape;
		const auto _positions = FormationGenerator::CreatePositions(_local);

		if (!_positions.empty())
		{
			Math::Vector3	_min = _positions.front();
			Math::Vector3	_max = _positions.front();
			float			_maxDist = 0.0f;

			const Math::Matrix _rot = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(placement.angY));
			const Math::Matrix _trans = Math::Matrix::CreateTranslation(placement.pos);

			// 敵の種類による体の大きさ(プレビューとワイヤーの大きさに反映する)
			const float _scale = GetEnemyBodyScale(placement.enemyType);
			const float _radius = kEnemyRadius * _scale;
			const float _halfHeight = kEnemyHalfHeight * _scale;

			// 敵モデルの向き(配置の角度とは別)
			const Math::Matrix _enemyRot = Math::Matrix::CreateRotationY(
				DirectX::XMConvertToRadians(FormationGenerator::GetEnemyAngY(placement)));

			for (const auto& pos : _positions)
			{
				_min = Math::Vector3::Min(_min, pos);
				_max = Math::Vector3::Max(_max, pos);
				_maxDist = std::max(_maxDist, pos.Length());

				// 位置は 配置内の位置 → 配置の回転 → 配置の座標。モデルの向きは敵の向きで別に回す
				const Math::Vector3 _worldPos = Math::Vector3::Transform(pos, _rot) + placement.pos;
				m_previewWorlds.push_back(Math::Matrix::CreateScale(_scale) * _enemyRot * Math::Matrix::CreateTranslation(_worldPos));
			}

			if (placement.type == FormationType::Line || placement.type == FormationType::Rect)
			{
				Math::Vector3 _center = (_min + _max) * 0.5f;
				_center.y += _halfHeight;	// 地面に立たせる

				_shape.m_isBox = true;
				_shape.m_halfSize = (_max - _min) * 0.5f + Math::Vector3(_radius, _halfHeight, _radius);
				_shape.m_matrix = Math::Matrix::CreateTranslation(_center) * _rot * _trans;
			}
			else
			{
				_shape.m_radius = _maxDist + _radius;
				_shape.m_matrix = _trans;
			}
		}

		m_debugShapes.push_back(_shape);
	}

	m_isShapeDirty = false;
}
