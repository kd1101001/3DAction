#include "ComboData.h"

namespace
{
	void LogError(const std::string& message)
	{
		OutputDebugStringA(("[ComboData] " + message + "\n").c_str());
	}

	Attack::AttackType ToAttackType(const std::string& name)
	{
		static const std::unordered_map<std::string, Attack::AttackType> _table =
		{
			{ "light",   Attack::light },
			{ "heavy",   Attack::heavy },
			{ "special", Attack::special },
			{ "skill",   Attack::skill },
			{ "flurry",  Attack::flurry },
			{ "launch",  Attack::launch },
			{ "finish",  Attack::finish },
		};

		auto _it = _table.find(name);
		if (_it == _table.end())
		{
			LogError("未知の Type です: " + name);
			return Attack::light;
		}

		return _it->second;
	}

	bool ToComboInput(const std::string& name, ComboInput& out)
	{
		if (name == "Weak") { out = ComboInput::Weak;    return true; }
		if (name == "Strong") { out = ComboInput::Strong;  return true; }
		if (name == "Special") { out = ComboInput::Special; return true; }

		return false;
	}

	// 技1つ分のJSONを読み込む
	bool ParseAttack(const std::string& id, const nlohmann::json& j, AttackData& out)
	{
		// 項目が無いときの値は、AttackDataの初期値をそのまま使う
		out = AttackData();
		out.id = id;

		out.anim = j.value("Anim", std::string(""));
		if (out.anim.empty())
		{
			LogError(id + " に Anim がありません");
			return false;
		}

		out.type = ToAttackType(j.value("Type", std::string("light")));
		out.isKnockdown = j.value("Knockdown", out.isKnockdown);

		out.startFrame = j.value("StartFrame", out.startFrame);
		out.blendTime = j.value("BlendTime", out.blendTime);
		out.animSpeed = j.value("AnimSpeed", out.animSpeed);
		if (out.animSpeed <= 0.0f)
		{
			LogError(id + " に AnimSpeed が不正です");
			out.animSpeed = 1.0f;
		}

		// フレーム数を実際の時間に変換
		auto _toRealPoint = [&](float& value)
			{
				if (value < 0.0f) return;

				value = (value - out.startFrame) / out.animSpeed;
				value = std::max(0.0f, value);
			};

		// 長さを実際の時間に変換
		auto _toRealLength = [&](float& value)
			{
				value /= out.animSpeed;
			};

		out.enableCnt = j.value("EnableCnt", out.enableCnt);
		_toRealPoint(out.enableCnt);
		// InputStart が無ければ、従来どおり EnableCnt の4割
		if (j.contains("InputStart"))
		{
			out.inputStart = j.value("InputStart", out.enableCnt * 0.4f);
			_toRealPoint(out.inputStart);
		}
		else
		{
			out.inputStart = out.enableCnt * 0.4f;
		}
		out.inputEnd = j.value("InputEnd", out.inputEnd);
		_toRealPoint(out.inputEnd);
		out.cancelableFrame = j.value("CancelableFrame", out.cancelableFrame);
		_toRealPoint(out.cancelableFrame);
		out.isWaitHitEnd = j.value("WaitHitEnd", out.isWaitHitEnd);

		out.hitStartFrame = j.value("HitStartFrame", out.hitStartFrame);
		_toRealPoint(out.hitStartFrame);
		out.hitFrame = j.value("HitFrame", out.hitFrame);
		_toRealLength(out.hitFrame);

		if (j.contains("HitWindows"))
		{
			// 区間を1つずつ指定する形式(乱撃)
			for (const auto& _w : j["HitWindows"])
			{
				Attack::HitWindow _hw;
				_hw.startFrame = _w.value("HitStartFrame", 0.0f);
				_toRealPoint(_hw.startFrame);
				_hw.hitFrame = _w.value("HitFrame", 0.0f);
				_toRealLength(_hw.hitFrame);
				_hw.seFrame = _w.value("SEFrame", -1.0f);
				_toRealPoint(_hw.seFrame);
				_hw.seName = _w.value("SEName", std::string(""));
				out.hitWindows.push_back(_hw);
			}
		}
		else
		{
			// HitCount が2以上なら、HitInterval の間隔で同じ区間を並べる
			const int _hitCount = j.value("HitCount", 1);
			float _interval = j.value("HitInterval", 0.0f);
			_toRealLength(_interval);

			if (_hitCount >= 2)
			{
				for (int _i = 0; _i < _hitCount; ++_i)
				{
					Attack::HitWindow _hw;
					_hw.startFrame = out.hitStartFrame + _interval * _i;
					_hw.hitFrame = out.hitFrame;
					out.hitWindows.push_back(_hw);
				}
			}
		}

		out.damage = j.value("Damage", out.damage);
		out.knockBackSpeed = j.value("KnockBackSpeed", out.knockBackSpeed);

		if (j.contains("BoxSize"))
		{
			const nlohmann::json& _b = j["BoxSize"];
			out.boxSize = Math::Vector3(_b.value("X", 0.0f), _b.value("Y", 0.0f), _b.value("Z", 0.0f));
		}

		if (j.contains("Move"))
		{
			// オブジェクト1つ(1区間)でも、配列(複数区間)でもよい
			auto _parseMove = [&](const nlohmann::json& _m)
				{
					MoveSegment _seg;
					_seg.distance = _m.value("Distance", 0.0f);
					_seg.ease = _m.value("Ease", _seg.ease);
					_seg.startFrame = _m.value("StartFrame", 0.0f);
					_toRealPoint(_seg.startFrame);
					_seg.endFrame = _m.value("EndFrame", 0.0f);
					_toRealPoint(_seg.endFrame);
					_seg.angle = _m.value("Angle", 0.0f);

					if (_seg.distance != 0.0f) out.moves.push_back(_seg);
				};

			if (j["Move"].is_array())
			{
				for (const auto& _m : j["Move"]) _parseMove(_m);
			}
			else
			{
				_parseMove(j["Move"]);
			}
		}

		if (j.contains("Camera"))
		{
			const nlohmann::json& _c = j["Camera"];

			auto _toVector = [](const nlohmann::json& _v)
				{
					return Math::Vector3(_v.value("X", 0.0f), _v.value("Y", 0.0f), _v.value("Z", 0.0f));
				};

			out.isCamera = true;
			if (_c.contains("Pos")) out.camera.pos = _toVector(_c["Pos"]);

			const std::string _space = _c.value("Space", std::string("World"));
			if (_space == "Player")      out.camera.space = CameraFixData::Space::Player;
			else if (_space == "Camera") out.camera.space = CameraFixData::Space::Camera;
			else                         out.camera.space = CameraFixData::Space::World;

			out.camera.isKeepLook = (_c.value("Look", std::string("Player")) == "Keep");
			out.camera.pitch = _c.value("Pitch", 0.0f);

			if (_c.contains("LookAt"))
			{
				out.camera.isLookAt = true;
				out.camera.lookAt = _toVector(_c["LookAt"]);
			}

			out.camera.lookHeight = _c.value("LookHeight", out.camera.lookHeight);
			out.camera.goTime = _c.value("GoTime", out.camera.goTime);
			out.camera.backTime = _c.value("BackTime", out.camera.backTime);
		}

		if (j.contains("Hit"))
		{
			const nlohmann::json& _h = j["Hit"];
			out.isHitEffect = true;
			out.hit.shake = _h.value("Shake", 0.0f);
			out.hit.radialBlurDuration = _h.value("RadialBlur", 0.0f);
			out.hit.hitStop = _h.value("HitStop", 0.0f);

			if (_h.contains("ChromaticAberration"))
			{
				const nlohmann::json& _c = _h["ChromaticAberration"];
				out.hit.chromaticDuration = _c.value("Duration", 0.0f);
				out.hit.chromaticStrength = _c.value("Strength", 0.0f);
			}
		}

		if (j.contains("SE"))
		{
			const nlohmann::json& _s = j["SE"];
			out.seName = _s.value("Name", std::string(""));
			out.seStartFrame = _s.value("StartFrame", 0.0f);
			_toRealPoint(out.seStartFrame);
			out.seNum = _s.value("Num", 0);
		}

		if (j.contains("SlashEffect"))
		{
			const nlohmann::json& _s = j["SlashEffect"];
			out.isSlashEffect = true;
			out.slash.name = _s.value("Name", std::string(""));
			out.slash.countMin = _s.value("CountMin", out.slash.countMin);
			out.slash.countMax = _s.value("CountMax", out.slash.countMax);
			out.slash.radiusMin = _s.value("RadiusMin", out.slash.radiusMin);
			out.slash.radiusMax = _s.value("RadiusMax", out.slash.radiusMax);
			out.slash.heightMin = _s.value("HeightMin", out.slash.heightMin);
			out.slash.heightMax = _s.value("HeightMax", out.slash.heightMax);
		}

		return true;
	}
}

bool ComboData::Load(const nlohmann::json& json)
{
	m_attacks.clear();
	m_nodes.clear();

	if (!json.contains("Attacks") || !json.contains("Nodes"))
	{
		LogError("Attacks か Nodes がありません");
		return false;
	}

	// ----------------------------------------------------
	// 技
	// ----------------------------------------------------
	for (const auto& _item : json["Attacks"].items())
	{
		AttackData _data;
		if (!ParseAttack(_item.key(), _item.value(), _data)) return false;

		m_attacks[_item.key()] = _data;
	}

	// ----------------------------------------------------
	// ノード(1回目: 箱を作る。Start を必ず先頭=添字0にする)
	// ----------------------------------------------------
	const nlohmann::json& _nodesJson = json["Nodes"];

	if (!_nodesJson.contains("Start"))
	{
		LogError("Nodes に Start がありません");
		return false;
	}

	std::unordered_map<std::string, int> _nodeIndex;

	auto _addNode = [&](const std::string& id)
		{
			ComboNode _node;
			_node.id = id;
			_nodeIndex[id] = (int)m_nodes.size();
			m_nodes.push_back(_node);
		};

	_addNode("Start");
	for (const auto& _item : _nodesJson.items())
	{
		if (_item.key() != "Start") _addNode(_item.key());
	}

	// ----------------------------------------------------
	// ノード(2回目: 技とつながりを、添字やアドレスに直す)
	// ----------------------------------------------------
	auto _findNode = [&](const std::string& from, const std::string& to, int& out)
		{
			auto _it = _nodeIndex.find(to);
			if (_it == _nodeIndex.end())
			{
				LogError(from + " のつながり先 " + to + " というノードがありません");
				return false;
			}

			out = _it->second;
			return true;
		};

	for (const auto& _item : _nodesJson.items())
	{
		const std::string& _id = _item.key();
		const nlohmann::json& _j = _item.value();
		ComboNode& _node = m_nodes[_nodeIndex[_id]];

		if (_j.contains("Attack"))
		{
			const std::string _attackId = _j["Attack"].get<std::string>();

			auto _it = m_attacks.find(_attackId);
			if (_it == m_attacks.end())
			{
				LogError(_id + " の Attack " + _attackId + " という技がありません");
				return false;
			}

			_node.pAttack = &_it->second;
		}
		else if (_id != "Start")
		{
			LogError(_id + " に Attack がありません");
			return false;
		}

		if (_j.contains("Next"))
		{
			for (const auto& _next : _j["Next"].items())
			{
				ComboInput _input;
				if (!ToComboInput(_next.key(), _input))
				{
					LogError(_id + " の Next に未知の入力 " + _next.key() + " があります");
					return false;
				}

				if (!_findNode(_id, _next.value().get<std::string>(), _node.next[(int)_input])) return false;
			}
		}

		if (_j.contains("Auto"))
		{
			if (!_findNode(_id, _j["Auto"].get<std::string>(), _node.autoNext)) return false;
		}
	}

	return true;
}

void ComboData::ReloadAttacks(const nlohmann::json& json)
{
	if (!json.contains("Attacks")) return;

	for (const auto& _item : json["Attacks"].items())
	{
		// 新しい技はつながりが無いので無視する(つながりが変わるときは、全体を読み直す)
		auto _it = m_attacks.find(_item.key());
		if (_it == m_attacks.end()) continue;

		// 同じ場所に代入するので、ノードが持つアドレスは変わらない
		AttackData _data;
		if (ParseAttack(_item.key(), _item.value(), _data))
		{
			_it->second = _data;
		}
	}
}

const AttackData* ComboData::FindAttack(const std::string& id) const
{
	auto _it = m_attacks.find(id);

	return (_it != m_attacks.end()) ? &_it->second : nullptr;
}

const ComboNode* ComboData::GetNode(int index) const
{
	if (index < 0 || index >= (int)m_nodes.size()) return nullptr;

	return &m_nodes[index];
}
