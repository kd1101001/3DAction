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
	_root["Version"]	= 1;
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

	m_placements	= std::move(_loaded);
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
			if (ImGui::Selectable(_label, i == m_selectedIndex)) { m_selectedIndex = i; }
			ImGui::PopID();
		}

		ImGui::Separator();

		// 選択中の編集欄(範囲内のときだけ)
		if (m_selectedIndex >= 0 && m_selectedIndex < (int)m_placements.size())
		{
			auto& _p = m_placements[m_selectedIndex];

			ImGui::Text(U8("ID：%d"), _p.id);

			const char* _typeNames[]	= { U8("一列"), U8("円形"), U8("まばら") };
			int			_type			= (int)_p.type;
			bool		_isChanged		= false;

			if (ImGui::Combo(U8("種別"), &_type, _typeNames, IM_ARRAYSIZE(_typeNames)))
			{
				_p.type = (FormationType)_type;
				_isChanged = true;
			}
			_isChanged |= ImGui::DragFloat3(U8("座標"), &_p.pos.x, 0.1f);
			_isChanged |= ImGui::DragFloat(U8("向きY"), &_p.angY, 1.0f, 0.0f, 360.0f);
			_isChanged |= ImGui::DragInt(U8("数"), &_p.spawnNum, 1.0f, 1, 1000);
			_isChanged |= ImGui::InputInt(U8("Seed"), &_p.seed);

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
		const auto&			_shape = m_debugShapes[i];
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

void FormationEditor::AddPlacement()
{
	FormationPlacement _placement;
	_placement.id = GetNextId();
	m_placements.push_back(_placement);
	m_selectedIndex = (int)m_placements.size() - 1;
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
		_local.pos	= Math::Vector3::Zero;
		_local.angY = 0.0f;

		DebugShape _shape;
		const auto _positions = FormationGenerator::CreatePositions(_local);

		if (!_positions.empty())
		{
			Math::Vector3	_min		= _positions.front();
			Math::Vector3	_max		= _positions.front();
			float			_maxDist	= 0.0f;

			const Math::Matrix _rot = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(placement.angY));
			const Math::Matrix _trans = Math::Matrix::CreateTranslation(placement.pos);

			for (const auto& pos : _positions)
			{
				_min = Math::Vector3::Min(_min, pos);
				_max = Math::Vector3::Max(_max, pos);
				_maxDist = std::max(_maxDist, pos.Length());

				// 配置内の位置 → 回転 → 配置の座標、の順。ゲーム側の生成位置と同じ結果になる
				m_previewWorlds.push_back(Math::Matrix::CreateTranslation(pos) * _rot * _trans);
			}

			if (placement.type == FormationType::Line)
			{
				Math::Vector3 _center = (_min + _max) * 0.5f;
				_center.y += kEnemyHalfHeight;	// 地面に立たせる

				_shape.m_isBox = true;
				_shape.m_halfSize = (_max - _min) * 0.5f + Math::Vector3(kEnemyRadius, kEnemyHalfHeight, kEnemyRadius);
				_shape.m_matrix = Math::Matrix::CreateTranslation(_center) * _rot * _trans;
			}
			else
			{
				_shape.m_radius = _maxDist + kEnemyRadius;
				_shape.m_matrix = _trans;
			}
		}

		m_debugShapes.push_back(_shape);
	}

	m_isShapeDirty = false;
}
