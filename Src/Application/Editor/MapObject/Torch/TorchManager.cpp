#include "TorchManager.h"

#include "../MapObject.h"
#include "../../MapEditor/MapEditor.h"

#include "../../../GameSystem/SpriteEffect/SpriteEffectManager.h"

#include "../../../GameObject/Camera/TPSCamera/TPSCamera.h"

#include "../../../main.h"

namespace
{
	constexpr const char* kTorchName = "@Torch";
	constexpr const char* kFireName = "TorchFire";

	constexpr float kActiveDistance = 30.0f;
	constexpr float kForwardDist = 30.0f;

	constexpr float kEmitInterval = 0.35f;

	const Math::Vector3 kFirePos = { 0.0f, 2.1f, 0.0f };
}

void TorchManager::Init()
{
	m_fireDatas.clear();
	auto _wpTorches = MapEditor::Instance().FindNameMapObjects(kTorchName);
	for (auto& _wpObj : _wpTorches)
	{
		if (auto _spObj = _wpObj.lock())
		{
			FireData _data;
			_data.pos		= Math::Vector3::Transform(kFirePos, _spObj->GetMatrix());
			_data.coolTime	= KdRandom::GetFloat(0.0f, kEmitInterval);
			m_fireDatas.push_back(_data);
		}
	}
}

void TorchManager::Update()
{
	const auto _spTarget = m_wpTarget.lock();
	if (!_spTarget) return;

	const float _dt = Application::Instance().GetDeltaTime();
	const Math::Vector3 _viewPos = _spTarget->GetPos();
	Math::Vector3 _viewDir = _spTarget->GetForward();
	_viewDir.y = 0.0f;
	_viewDir.Normalize();
	const Math::Vector3 _viewCenter = _viewPos + _viewDir * kForwardDist;
	constexpr float kActiveDistanceSq = kActiveDistance * kActiveDistance;

	for (auto& _effect : m_fireDatas)
	{
		// 遠いトーチは、炎を出さない(平方根を避けるため、距離の2乗で比べる)
		if (Math::Vector3::DistanceSquared(_effect.pos, _viewCenter) > kActiveDistanceSq) continue;

		if (_effect.coolTime <= 0.0f)
		{
			_effect.coolTime = kEmitInterval;
			SpriteEffectManager::Instance().Play(kFireName, _effect.pos, Math::Vector3::Up);
		}
		else
		{
			_effect.coolTime -= _dt;
		}
	}
}
