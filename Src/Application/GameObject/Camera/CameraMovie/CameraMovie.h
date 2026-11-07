#pragma once

// カメラ演出用: 開始姿勢から終了姿勢まで滑らかに補間する
class CameraMovie
{
public:

	// カメラの姿勢(TPSCameraのローカル座標と角度)
	struct Pose
	{
		Math::Vector3 localPos = Math::Vector3::Zero;
		Math::Vector3 degAng = Math::Vector3::Zero;
	};

	// duration: 秒
	void Start(const Pose& from, const Pose& to, float duration);

	// ワールド座標のカメラ姿勢(位置と注視点)
	struct WorldPose
	{
		Math::Vector3 pos = Math::Vector3::Zero;
		Math::Vector3 lookAt = Math::Vector3::Zero;
		Math::Vector3 degAng = Math::Vector3::Zero;
	};

	enum class WayType
	{
		eGo,		// 行き
		eHold,		// 止まる
		eBack,		// 帰り
	};

	// from → to へ goTime 秒で直線移動 → holdTime 秒停止 → backTime 秒で from へ戻る
	void StartWorld(const WorldPose& from, const WorldPose& to, float goTime, float holdTime, float backTime);
	void UpdateWorld(float deltaTime);

	// 今の姿勢から、すぐに「戻り」へ移る(止まっている間でも、行きの途中でもよい)
	void BeginBack();

	void SetHoldPose(const WorldPose& pose) { m_toWorld = pose; m_nowWorld = pose; }

	// 戻り先の姿勢を更新する(戻っている間に、動く対象へ追従させる用)
	void SetReturnPose(const WorldPose& pose) { m_fromWorld = pose; }

	// 行き先の注視点を更新する(止まっている間に、動く対象を見続ける用)
	void SetTargetLookAt(const Math::Vector3& lookAt) { m_toWorld.lookAt = lookAt; }
	const WorldPose& GetWorldPose() const { return m_nowWorld; }

	// deltaTime: 秒
	void Update(float deltaTime);

	const Pose& GetPose() const { return m_nowPose; }

	bool IsPlaying()  const { return m_isPlaying; }
	bool IsFinished() const { return m_isFinished; }
	bool IsGoing()const { return m_wayType == WayType::eBack ? false : true; }
	bool IsHolding()const { return m_wayType == WayType::eHold ? true : false; }
	bool IsPlayMovie(const std::shared_ptr<KdGameObject>& spTarget);

private:

	// デバッグ情報クラス
	std::unique_ptr<KdDebugWireFrame> m_pDebugWire = nullptr;

	Pose m_fromPose = {};
	Pose m_toPose = {};
	Pose m_nowPose = {};

	WorldPose m_fromWorld = {};
	WorldPose m_toWorld = {};
	WorldPose m_nowWorld = {};

	float m_goTime = 1.0f;
	float m_holdTime = 0.0f;
	float m_backTime = 1.0f;

	WayType m_wayType = WayType::eGo;

	float m_duration = 1.0f;
	float m_elapsed = 0.0f;

	bool m_isPlaying = false;
	bool m_isFinished = false;
};