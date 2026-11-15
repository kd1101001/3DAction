#include "AnimationObject.h"

// アニメーション名で再生
void AnimationObject::PlayAnimation(const std::string& animName, bool isLoop, float blendTime, float startTime, float loopStartTime, bool isForce)
{
	if (!m_spModel) return;

	const auto& spAnimData = m_spModel->GetAnimation(animName);

	if (!spAnimData) return;

	// Blender のフレーム数 を VisualStudio のフレーム数に変換
	const float FrameChange = 1 / 24.0f * 60.0f;

	// 変換
	float _blendTime = blendTime * FrameChange;
	float _startTime = startTime * FrameChange;
	float _loopStartTime = loopStartTime * FrameChange;

	m_upAnimator->SetAnimation(spAnimData, isLoop, _blendTime, _startTime, _loopStartTime, isForce);
}

void AnimationObject::PlayAnimation(const AnimationInfo& animInfo)
{
	if (!m_spModel) return;

	const auto& spAnimData = m_spModel->GetAnimation(animInfo.name);

	if (!spAnimData) return;

	// Blender のフレーム数 を VisualStudio のフレーム数に変換
	const float FrameChange = 1 / 24.0f * 60.0f;

	// 変換
	float _blendTime	 = animInfo.blendTime * FrameChange;
	float _startTime	 = animInfo.startTime * FrameChange;
	float _loopStartTime = animInfo.loopStartTime * FrameChange;

	m_upAnimator->SetAnimation(spAnimData, animInfo.isLoop, _blendTime, _startTime, _loopStartTime, false);
}
