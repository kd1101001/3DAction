#pragma once

// アニメーションキー(クォータニオン
struct KdAnimKeyQuaternion
{
	float				m_time = 0;		// 時間
	Math::Quaternion	m_quat;			// クォータニオンデータ
};

// アニメーションキー(ベクトル
struct KdAnimKeyVector3
{
	float				m_time = 0;		// 時間
	Math::Vector3		m_vec;			// 3Dベクトルデータ
};

//============================
// アニメーションデータ
//============================
struct KdAnimationData
{
	// アニメーション名
	std::string		m_name;
	// アニメの長さ
	float			m_maxLength = 0;

	// １ノードのアニメーションデータ
	struct Node
	{
		int			m_nodeOffset = -1;	// 対象モデルノードのOffset値

		// 各チャンネル
		std::vector<KdAnimKeyVector3>		m_translations;	// 位置キーリスト
		std::vector<KdAnimKeyQuaternion>	m_rotations;	// 回転キーリスト
		std::vector<KdAnimKeyVector3>		m_scales;		// 拡縮キーリスト

		void Interpolate(Math::Matrix& rDst, float time);
		bool InterpolateTranslations(Math::Vector3& result, float time);
		bool InterpolateRotations(Math::Quaternion& result, float time);
		bool InterpolateScales(Math::Vector3& result, float time);
	};

	// 全ノード用アニメーションデータ
	std::vector<Node>	m_nodes;
};

class KdAnimator
{
public:

	// rData		 … 再生するアニメーションデータ
	// isLoop		 … ループ再生するか
	// blendTime	 … 前のアニメーションから何時間かけて滑らかに繋げるか(0ならブレンドなし・即切り替え)
	// startTime	 … アニメーション開始フレーム
	// loopStartTime … ループ開始フレーム
	// isForce		 … 強制的にアニメーションを切り替えるか
	inline void SetAnimation(const std::shared_ptr<KdAnimationData>& rData, bool isLoop = true, float blendTime = 0.0f, float startTime = 0.0f, float loopStartTime = 0.0f, bool isForce = false)
	{
		// 同じアニメーションを指定された場合は何もしない(ブレンドが途切れて逆にガクつくため)
		if (m_spAnimation == rData && !isForce) { return; }

		// 既に何かのアニメーションを再生中 かつ ブレンド時間が指定されている場合のみブレンド開始
		if (m_spAnimation && blendTime > 0.0f)
		{
			m_isBlending		= true;
			m_needBlendCapture	= true;		// 次のAdvanceTimeで現在の姿勢をスナップショットする
			m_blendTime			= 0.0f;
			m_blendDuration		= blendTime;
		}
		else
		{
			m_isBlending = false;
		}

		m_spAnimation	= rData;			// モデルデータ
		m_isLoop		= isLoop;			// ループフラグ
		m_loopStartTime	= loopStartTime;	// ループ開始時間セット
		m_time			= startTime;		// 初期再生時間セット
	}

	// アニメーションが終了してる？
	bool IsAnimationEnd() const
	{
		if (m_spAnimation == nullptr) { return true; }
		if (m_time >= m_spAnimation->m_maxLength) { return true; }

		return false;
	}

	// タイムを取得
	const float GetTime() const { return m_time; }

	// 
	const float GetBlendTime() const { return m_blendTime; }

	// ブレンドしているか
	// false : ブレンドしていない
	const bool IsBlendTime() const { return m_isBlending; }

	// アニメーションの更新
	void AdvanceTime(std::vector<KdModelWork::Node>& rNodes, float speed = 1.0f);

	// アニメーション名を取得
	std::string_view GetAnimationName() const
	{
		return m_spAnimation ? std::string_view(m_spAnimation->m_name) : std::string_view();
	}

private:

	std::shared_ptr<KdAnimationData>	m_spAnimation = nullptr;	// 再生するアニメーションデータ

	float m_time			= 0.0f;
	float m_loopStartTime	= 0.0f;
	bool  m_isLoop			= false;

	//====================
	// ブレンド用パラメータ
	//====================
	bool  m_isBlending		 = false;	// ブレンド中か
	bool  m_needBlendCapture = false;	// 次のAdvanceTimeで旧ポーズをキャプチャする必要があるか
	float m_blendTime		 = 0.0f;	// ブレンド開始からの経過時間
	float m_blendDuration	 = 0.0f;	// ブレンドにかける時間

	std::vector<Math::Matrix> m_blendSrcTransforms;	// ブレンド開始時点(旧アニメーションの最終姿勢)の各ノードのローカル行列

};
