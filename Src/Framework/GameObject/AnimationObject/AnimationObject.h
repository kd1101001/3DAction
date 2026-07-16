#pragma once

// ゲーム上に存在するすべてのオブジェクトの基底となるクラス
class AnimationObject : public KdGameObject
{
public:

	AnimationObject() {}
	virtual ~AnimationObject() override {}

	// アニメーションを再生（アニメーション名）
	void PlayAnimation(const std::string& animName, bool isLoop = false, float blendTime = 0.0f, float startTime = 0.0f, float loopStartTime = 0.0f);

protected:

	// モデルデータ
	std::shared_ptr<KdModelWork> m_spModel		 = nullptr;

	KdAnimator                   m_animator;				// アニメーション用変数
	float                        m_animSpeed	 = 1.0f;	// 再生速度
	float 						 m_loopStartTime = 0.0f;	// ループ開始タイム

};
