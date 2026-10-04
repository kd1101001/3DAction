#pragma once

// ゲーム上に存在するすべてのオブジェクトの基底となるクラス
class AnimationObject : public KdGameObject
{
public:

	AnimationObject() {}
	virtual ~AnimationObject() override {}

	// アニメーションを再生（アニメーション名）
	void PlayAnimation(const std::string& animName, bool isLoop = false, float blendTime = 0.0f, float startTime = 0.0f, float loopStartTime = 0.0f, bool isForce = false);

	// モデルデータを取得
	const std::shared_ptr<KdModelWork>& GetModel()const { return m_spModel; }

	// 当たり判定：衝突フラグの取得
	bool IsPush()const override { return m_isPush; }

protected:

	// モデルデータ
	std::shared_ptr<KdModelWork> m_spModel		 = nullptr;

	// アニメーション用変数
	KdAnimator                   m_animator;

	// 再生速度
	float                        m_animSpeed	 = 1.0f;

	// ループ開始タイム
	float 						 m_loopStartTime = 0.0f;

	// 当たり判定：衝突を判定するかフラグ
	bool						 m_isPush = false;

};
