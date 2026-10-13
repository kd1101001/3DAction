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
}

void ComboUI::Update()
{
	for (auto& _group : m_uiGroups)
	{
		for (auto& _ui : _group)
		{
			_ui.conditionType = ConditionType::eCoolTime;

			// 仮: 5秒かけて 1.0 → 0.0、終わったら 1.0 に戻す
			_ui.coolRatio -= Application::Instance().GetDeltaTime() / 5.0f;
			//if (_ui.coolRatio <= 0.0f) _ui.coolRatio = 1.0f;
		}
	}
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
}

void ComboUI::SetCoolRatio(UIGroup group, float ratio)
{
	for (auto& _ui : GetGroup(group))
	{
		_ui.coolRatio = ratio;
		_ui.conditionType = ratio > 0.0f ? ConditionType::eCoolTime : ConditionType::eReady;
	}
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
