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
};
