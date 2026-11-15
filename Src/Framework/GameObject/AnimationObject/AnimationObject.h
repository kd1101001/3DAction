#pragma once

// ゲーム上に存在するすべてのオブジェクトの基底となるクラス
class AnimationObject : public KdGameObject
{
public:

	AnimationObject() {}
	virtual ~AnimationObject() override {}

	// アニメションの情報
	struct AnimationInfo
	{
		std::string name			= "";
		bool		isLoop			= false;
		float		blendTime		= 0.0f;
		float		startTime		= 0.0f;
		float		loopStartTime	= 0.0f;
	};

	// アニメーションを再生（アニメーション名）
	void PlayAnimation(const std::string& animName, bool isLoop = false, float blendTime = 0.0f, float startTime = 0.0f, float loopStartTime = 0.0f, bool isForce = false);
	void PlayAnimation(const AnimationInfo& animInfo);

	// モデルデータを取得
	const std::shared_ptr<KdModelWork>& GetModel()const { return m_spModel; }

protected:

	// モデルデータ
	std::shared_ptr<KdModelWork> m_spModel		 = nullptr;

	// アニメーション用変数
	std::unique_ptr<KdAnimator>  m_upAnimator	 = std::make_unique<KdAnimator>();

	// 再生速度
	float                        m_animSpeed	 = 1.0f;

	// ループ開始タイム
	float 						 m_loopStartTime = 0.0f;

};
