#pragma once

class Player : public KdGameObject
{
public:
	Player()				 {}
	~Player()		override {}

	void Init()		override;
	void Update()	override;
	void DrawLit()	override;

private:

	// アニメーション名で再生
	void PlayAnimation(const std::string& animName, bool isLoop = false, float blendTime = 0.0f, float startTime = 0.0f, float loopStartTime = 0.0f);

	std::shared_ptr<KdModelWork> m_spModelWork	 = nullptr;
	KdAnimator                   m_animator;
	float                        m_animSpeed	 = 1.0f;
	float 						 m_loopStartTime = 0.0f;


};