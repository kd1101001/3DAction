#include "ComboUI.h"

#include "AssetManager.h"

#include "../../../main.h"

void ComboUI::Init()
{
	ASSET_MGR.LoadJson("ComboUI", m_uiJson);

	CreateComboUI(UIGroup::eSkill);
	CreateComboUI(UIGroup::eFlurry);
	CreateComboUI(UIGroup::eSpecial1);
	CreateComboUI(UIGroup::eSpecial2);
	CreateComboList(UIGroup::eSkill);
}

void ComboUI::Update()
{
	// 1フレーム0.1 ＝ 60FPS換算で毎秒6.0。FPSが変わっても同じ速さになるよう秒で計算する
	constexpr float kGuideFadeSpeed = 6.0f;

	const float _dt = Application::Instance().GetDeltaTime();
	m_guideAlpha += (m_isGuideActive ? kGuideFadeSpeed : -kGuideFadeSpeed) * _dt;
	m_guideAlpha = std::clamp(m_guideAlpha, 0.0f, 1.0f);
}

void ComboUI::DrawSprite()
{
	for (auto& _group : m_uiGroups)
	{
		for (auto& _ui : _group)
		{
			UINT _index = _ui.wpTex.size() - 1;
			_index > 0 && _ui.coolRatio >= 0.0f ?
				_index = static_cast<UINT>(_ui.conditionType) :
				_index = 0;

			auto _tex = _ui.wpTex[_index].lock();

			if (!_tex) continue;

			KdShaderManager::Instance().m_spriteShader.DrawTex(_tex, _ui.pos.x, _ui.pos.y);

			_tex = _ui.wpTex[_ui.wpTex.size() - 1].lock();

			if (!_tex) continue;

			// クールタイム中のアイコンには、残り割合ぶんのマスクを重ねる
			if (_ui.uiType == eIcon && _index > 0)
			{
				auto _spMask = _ui.wpTex[_ui.wpTex.size() - 1].lock();
				if (!_spMask) continue;

				const int _w = static_cast<int>(_spMask->GetWidth());
				const int _h = static_cast<int>(_spMask->GetHeight());

				// 残り割合ぶんの高さ(1.0 → 全体、0.0 → 消える)
				const int _visibleH = static_cast<int>(_h * std::clamp(_ui.coolRatio, 0.0f, 1.0f));
				if (_visibleH <= 0) continue;

				// 画像の下側だけを使う(上を切り落とす)
				Math::Rectangle _rect(0, _h - _visibleH, _w, _visibleH);

				// アイコン(中心基準で描画)の下端
				const int _bottomY = static_cast<int>(_ui.pos.y - _h * 0.5f);

				// pivot (0.5, 0.0) = 下端中央を (x, y) に置く
				KdShaderManager::Instance().m_spriteShader.DrawTex(
					_spMask, static_cast<int>(_ui.pos.x), _bottomY, _w, _visibleH, &_rect, nullptr, Math::Vector2(0.5f, 0.0f));
			}
		}
	}

	if (m_guideAlpha <= 0.0f) return;

	for (auto& _guide : m_uiGuides)
	{
		for (auto& _ui : _guide)
		{
			if (_ui.wpTex.empty()) continue;

			size_t _texIndex = 0;

			switch (_ui.uiType)
			{
			case ePipGuide:
				if (static_cast<int>(_ui.slotNum) >= m_guideMax) continue;       // 段数ぶんだけ出す
				_texIndex = (static_cast<int>(_ui.slotNum) < m_guideDone) ? 1 : 0; // 0=Empty 1=Done
				break;

			case eArrowGuide:
				if (m_guideNextKey[0] < 0) continue;   // 次がなければ矢印も消す
				break;

			case eKeyGuide:
			{
				if (_ui.slotNum >= 2) continue;
				const int _key = m_guideNextKey[_ui.slotNum];
				if (_key < 0) continue;
				_texIndex = static_cast<size_t>(_key);   // 0=左 1=右 2=E
				break;
			}

			default:
				break;
			}

			if (_texIndex >= _ui.wpTex.size()) continue;

			auto _tex = _ui.wpTex[_texIndex].lock();
			if (!_tex) continue;

			DrawGuideTex(_tex, _ui.pos, m_guideAlpha);
		}
	}
}

void ComboUI::SetCoolRatio(UIGroup group, float ratio)
{
	for (auto& _ui : GetGroup(group))
	{
		_ui.coolRatio = ratio;
		_ui.conditionType = ratio > 0.0f ? ConditionType::eCoolTime : ConditionType::eReady;
	}
}

void ComboUI::SetComboGuide(bool isActive, int maxCnt, int doneCnt, int nextKey0, int nextKey1)
{
	m_isGuideActive = isActive;

	// フェードアウト中は、直前の表示内容(Pipの数など)を保つ
	if (!isActive) return;

	m_guideMax = maxCnt;
	m_guideDone = doneCnt;
	m_guideNextKey[0] = nextKey0;
	m_guideNextKey[1] = nextKey1;
}

void ComboUI::CreateComboUI(UIGroup group)
{
	int _index = static_cast<int>(group);
	const std::string _jsonName = m_uiJson["JsonName"][_index];
	const nlohmann::json& _json = m_uiJson[_jsonName];

	for (int i = 0;i < 3;++i)
	{
		UIData _data;

		_data.texNum = _json["Tex"][i].size();
		_data.pos = Math::Vector2(_json["PosX"][i], _json["PosY"][i]);
		_data.uiType = _json["UIType"][i];

		for (int k = 0;k < _data.texNum; k++)
		{
			_data.wpTex.push_back(KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(_json["Tex"][i][k])));
		}

		_data.texNum = static_cast<int>(ConditionType::eReady);

		GetGroup(group).push_back(_data);
	}
}

void ComboUI::CreateComboList(UIGroup group)
{
	const nlohmann::json& _json = m_uiJson["ComboGuide"];

	for (int i = 0; i < eGuideCount; ++i)
	{
		const std::string _texKey = _json["TexName"][i];    // "GuideTex" など
		const std::string _posKey = _json["PosXName"][i];   // "Plate" など

		const nlohmann::json& _texList = _json[_texKey];           // 画像名の配列
		const nlohmann::json& _posList = _json["PosX"][_posKey];   // X座標の配列

		// 座標の数だけ UI を作る(Pip なら 4 個)
		for (size_t k = 0; k < _posList.size(); ++k)
		{
			UIData _data;

			_data.pos = Math::Vector2(_posList[k], _json["PosY"]);
			_data.slotNum = static_cast<UINT>(k);
			_data.uiType = static_cast<UINT>(i);

			// そのグループが使う画像をすべて持たせる(Pip なら Empty と Done)
			for (const auto& _texName : _texList)
			{
				_data.wpTex.push_back(KdAssets::Instance().m_textures.GetData(
					ASSET_MGR.GetFilePath(_texName.get<std::string>())));
			}

			_data.texNum = static_cast<UINT>(_data.wpTex.size());

			GetGuide(group).push_back(_data);
		}
	}
}

void ComboUI::DrawGuideTex(const std::weak_ptr<KdTexture>&wpTex, const Math::Vector2 & pos, float alpha)
{
	auto _tex = wpTex.lock();
	if (!_tex) return;

	const Math::Color _color(1.0f, 1.0f, 1.0f, alpha);

	KdShaderManager::Instance().m_spriteShader.DrawTex(
		_tex, static_cast<int>(pos.x), static_cast<int>(pos.y), nullptr, &_color);
}
