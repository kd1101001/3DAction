#include "AnimationObject.h"

// アニメーション名で再生
void AnimationObject::PlayAnimation(const std::string& animName, bool isLoop, float blendTime, float startTime, float loopStartTime, bool isForce)
{
	if (!m_spModel) return;

	const auto& spAnimData = m_spModel->GetAnimation(animName);

	if (!spAnimData) return;

	// Blender のフレーム数 を ゲーム側（60fps）のフレーム数に変換
	constexpr float kFrameChange = 1 / 24.0f * 60.0f;

	// 変換
	float _blendTime	 = blendTime * kFrameChange;
	float _startTime	 = startTime * kFrameChange;
	float _loopStartTime = loopStartTime * kFrameChange;

	m_upAnimator->SetAnimation(spAnimData, isLoop, _blendTime, _startTime, _loopStartTime, isForce);
}

void AnimationObject::PlayAnimation(const AnimationInfo& animInfo)
{
	PlayAnimation(animInfo.name, animInfo.isLoop, animInfo.blendTime, animInfo.startTime, animInfo.loopStartTime, animInfo.isForce);
}
