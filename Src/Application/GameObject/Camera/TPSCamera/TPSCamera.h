#pragma once
#include "../CameraBase.h"

class TPSCamera : public CameraBase
{
public:
	TPSCamera() {}
	~TPSCamera()			override {}

	void Init()				override;
	void Update()			override;
	void PostUpdate()		override;
	void PreDraw()			override;
	void TriggerShake(const float strength = 1.0f);

	// カメラの回転処理をするか
	void SetRotateFlg(const bool isRotate, const float angle)
	{
		m_isRotate = isRotate;
		m_isRotateStop = false;
		m_isMovieWorld = false;	// 固定されたままのカメラを解く
		m_isRoteByMouse = true;
		m_movieDeg =
		{
			0,
			45 - angle,
			0
		};
		m_localPos = m_LocalPos;
	}
	void SetRoteStop(const bool isRotateStop)
	{
		m_isRotateStop = isRotateStop;
	}

	// ワールド座標で位置と注視点を直接指定するムービー(壁補正・マウス回転は無効)
	void SetMovieWorld(const Math::Vector3& pos, const Math::Vector3& lookAt, const Math::Vector3& degAng)
	{
		m_isMovieWorld = true;
		m_moviePos = pos;
		m_movieLookAt = lookAt;
		m_DegAng = degAng;
	}

	// マウスでカメラ回転
	// マウスを中央で固定
	// true : 処理中
	void SetRotateByMouse(bool isFlg)
	{
		m_isRoteByMouse = isFlg;
	}

	// ムービー: 外からローカル座標と角度を指定する(マウス操作は無効)
	void SetMoviePose(const Math::Vector3& localPos, const Math::Vector3& degAng)
	{
		m_isMovie = true;
		m_localPos = localPos;
		m_DegAng = degAng;
	}

	// 追従のイージング(遅れて追う・止まったら固定位置へ戻る)を使うか
	// false の間は、プレイヤーにぴったり追従する(技のデータで指定された技の間だけ true にする)
	// maxGap: 遅れてよい最大の距離。0以下なら既定値
	void SetFollowEase(bool isEase, float maxGap = 0.0f)
	{
		m_isFollowEase = isEase;
		m_followMaxGap = maxGap > 0.0f ? maxGap : kFollowMaxGap;
	}

	// ムービー中にマウスを画面中央へ固定するか
	// (タイトルのように、ムービー用のカメラでもマウスを使う画面では false にする)
	void SetMovieMouseLock(bool isLock) { m_isMovieMouseLock = isLock; }

	// ムービー終了: 現在の角度のまま通常のTPSカメラへ戻す
	void EndMovie();

	// 通常のTPSカメラなら今どこにあるか(位置と注視点)を返す。ムービー中でも使える
	// (ムービーを終えたあと、動いた対象の背後へ滑らかに戻るために使う)
	void GetNormalPose(Math::Vector3& pos, Math::Vector3& lookAt);

	// 通常時のカメラ姿勢(ムービーの終了位置に使う)
	const Math::Vector3& GetDefaultLocalPos() const { return m_LocalPos; }
	const Math::Vector3& GetDefaultDegAng()   const { return m_DefaultDegAng; }

	Math::Vector3 GetForward()const;

private:
	void ScreenShake();

	// カメラのローカル座標
	Math::Vector3 m_localPos = {};

	// カメラのローカル座標の初期値
	const Math::Vector3 m_LocalPos = { 0.5f, 1.5f, -3.75f };

	// ヒットストップの調整用
	Math::Vector3 m_localOffset = {};

	const Math::Vector3 m_rightUp = { 0.015f,0.015f,0.0f };

	Math::Vector3 m_shakeLocal = {};

	bool  m_isShaking = false;
	float m_shakeStrength = 1.0f;
	float m_elapsedTime = 0.0f;

	// 演出中のカメラの回転処理
	Math::Vector3 m_movieDeg = {};

	// 回転するかフラグで管理する
	bool m_isRotate = true;

	// 演出中の回転を止める
	bool m_isRotateStop = false;

	// ムービーフラグ
	bool m_isMovie = false;
	// 通常時の角度
	const Math::Vector3 m_DefaultDegAng = { 10.0f, 180.0f, 0.0f };

	// ムービー中にマウスを中央へ固定するか
	bool m_isMovieMouseLock = true;

	bool m_isMovieWorld = false;
	Math::Vector3 m_moviePos = {};
	Math::Vector3 m_movieLookAt = {};

	void UpdateFollowPos(const Math::Vector3& targetPos, bool isNormal, bool isEase);
	void UpdateFollowMoving(const Math::Vector3& targetPos, float playerSpeed, float dt);
	void StartFollowReturn(const Math::Vector3& targetPos);
	void UpdateFollowReturning(const Math::Vector3& targetPos, float dt);
	void SnapFollow(const Math::Vector3& targetPos);	// 遅れなしで、プレイヤーの位置に合わせる

	// カメラの追従の状態
	enum class FollowState
	{
		Fixed,		// 固定位置(プレイヤーにぴったり)
		Moving,		// 突進技で動いている(カメラは遅れて、同じ速さで追う)
		Returning,	// 突進が終わった・止まった(カメラは固定位置へ戻る)
	};

	// --- 追従(技のデータで指定された技の間だけ、動き出しは遅く、終わったら固定位置へ戻る) ---
	static constexpr float kFollowStartSpeed = 1.0f;	// これ以上の速さで動いたら「移動中」(単位/秒)
	static constexpr float kFollowStopSpeed = 0.5f;		// これ以下になったら「止まった」(単位/秒)
	static constexpr float kFollowRampTime = 0.25f;		// カメラがプレイヤーと同じ速さになるまでの時間(秒)
	static constexpr float kFollowMaxGap = 2.5f;		// カメラが遅れてよい最大の距離
	static constexpr float kReturnMinTime = 0.2f;		// 止まってから固定位置へ戻る時間の下限(秒)
	static constexpr float kReturnMaxTime = 0.8f;		// 同じく上限(秒)
	static constexpr float kTeleportDist = 10.0f;		// 1フレームでこれ以上動いたら、ワープとみなす

	// --- 回転しない演出用カメラ(タイトルなど)の自動の動き(60fps基準) ---
	static constexpr float kAutoSpinPitch = 0.3f;		// 上下の回転(度/フレーム)
	static constexpr float kAutoSpinYaw = 1.0f;			// 左右の回転(度/フレーム)
	static constexpr float kAutoDriftY = 0.0015f;		// 上へ動く速さ(単位/フレーム)
	static constexpr float kAutoDriftZ = -0.1f;			// 前後へ動く速さ(単位/フレーム)

	// --- 壁・地面に埋まらないための補正 ---
	static constexpr float kWallMargin = 0.3f;			// 壁からカメラを離す距離(m)
	static constexpr float kWallMinDistance = 0.4f;		// プレイヤーに寄せすぎない最短距離(m)
	static constexpr float kChestHeight = 1.0f;			// 壁の判定で、プレイヤーの胸の高さ(m)
	static constexpr float kMinCamDist = 0.001f;		// これより近いときは、壁の判定をしない(m)
	static constexpr float kGroundRayRange = 100.0f;	// 地面の判定で、ターゲットがいないときのレイの長さ(m)
	static constexpr float kGroundTargetOffsetY = 0.1f;	// 地面の判定で、ターゲットの足元から上げる高さ(m)
	static constexpr float kGroundPushDist = 0.4f;		// 地面に当たったとき、ターゲット側へ寄せる距離(m)

	// --- その他 ---
	static constexpr float kLookAtDistance = 10.0f;		// GetNormalPose で、注視点をカメラの前に置く距離(m)

	// --- 画面の揺れ ---
	static constexpr float kShakeDuration = 0.8f;		// 揺れの持続時間(秒)
	static constexpr float kShakeFrequency = 45.0f;		// 揺れの速さ(1秒あたりの振動回数の目安)
	static constexpr float kShakeAmplitude = 6.0f;		// 揺れの最大振幅

	FollowState m_followState = FollowState::Fixed;
	Math::Vector3 m_followPos = {};			// カメラが追っている位置(固定中はプレイヤーの座標と同じ)
	Math::Vector3 m_prevTargetPos = {};		// 前フレームのプレイヤーの座標
	Math::Vector3 m_returnStartPos = {};	// 戻り始めたときの、カメラの位置
	float m_camSpeed = 0.0f;				// 今のカメラの速さ(単位/秒)
	float m_moveTime = 0.0f;				// 動き出してからの時間(秒)
	float m_returnTime = 0.0f;				// 戻り始めてからの時間(秒)
	float m_returnDuration = 0.0f;			// 戻りにかける時間(秒)
	bool  m_isFollowReady = false;			// 通常のカメラとして追従できているか
	bool  m_isFollowEase = false;			// 追従のイージングを使うか(技のデータで指定された技の間だけ true)
	float m_followMaxGap = kFollowMaxGap;	// 今の、遅れてよい最大の距離
};
