#include "TPSCamera.h"

#include "../../../Editor/MapEditor/MapEditor.h"

#include "../../../main.h"

void TPSCamera::Init()
{
	// 親クラスの初期化呼び出し
	CameraBase::Init();

	m_localPos = m_LocalPos;

	// 注視点
	m_mLocalPos = Math::Matrix::CreateTranslation(m_localPos);

	SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);

	m_DegAng = m_DefaultDegAng;
	m_isMovie = false;

	// 技のカメラ固定の途中でシーンが変わっても、前の状態を持ち越さない
	m_isMovieWorld = false;
	m_isRoteByMouse = true;
	m_isMovieMouseLock = true;
	m_localOffset = Math::Vector3::Zero;
	m_shakeLocal = Math::Vector3::Zero;

	m_isRotateStop = false;
	m_isShaking = false;
	m_isFollowReady = false;
	m_isFollowEase = false;
	m_followMaxGap = kFollowMaxGap;
}

void TPSCamera::Update()
{
	if (m_isShaking)
	{
		ScreenShake();
	}
	m_mLocalPos = Math::Matrix::CreateTranslation(m_localPos);
}

void TPSCamera::PostUpdate()
{
	// ==================================================
	// エディターデバッグ
	// ==================================================
	if (!MapEditor::Instance().IsExpired()) { return; }

	// ムービー中も、マウスは画面中央に固定する(別のウィンドウへ出ていかないように)
	if ((m_isMovieWorld || m_isMovie) && m_isMovieMouseLock)
	{
		LockMouseToCenter();
	}

	// ワールド指定のムービー中は、位置と注視点からそのまま行列を作る
	if (m_isMovieWorld)
	{
		m_isFollowReady = false;	// 固定カメラ中。戻ったときは、プレイヤー位置から始める

		Math::Matrix _view = DirectX::XMMatrixLookAtLH(m_moviePos, m_movieLookAt, Math::Vector3::Up);
		m_mWorld = _view.Invert();
		// 揺れを、カメラの右・上方向へ足す
		m_mWorld.Translation(m_mWorld.Translation() + m_mWorld.Right() * m_shakeLocal.x + m_mWorld.Up() * m_shakeLocal.y);
		return;
	}

	// ターゲットの行列(カメラが追っている位置を使う)
	Math::Matrix								_targetMat = Math::Matrix::Identity;
	const std::shared_ptr<const KdGameObject>	_spTarget = m_wpTarget.lock();
	if (_spTarget)
	{
		UpdateFollowPos(_spTarget->GetPos(), m_isRotate && !m_isMovie, m_isFollowEase);
		_targetMat = Math::Matrix::CreateTranslation(m_followPos);
	}

	// カメラの回転
	if (m_isMovie)
	{
		// ムービー中は指定された姿勢をそのまま使う
		m_localOffset = Math::Vector3::Zero;
		m_mRotation = GetRotationMatrix();
	}
	else if (m_isRotate)
	{
		UpdateRotateByMouse();
		UpdateRotateByPad();
		m_mRotation = GetRotationMatrix();
	}
	else
	{
		if (!m_isRotateStop)
		{
			const float _dt = Application::Instance().GetDeltaFrame();
			m_movieDeg.x += kAutoSpinPitch * _dt;
			m_movieDeg.y += kAutoSpinYaw * _dt;

			const Math::Vector3 _drift = { 0.0f, kAutoDriftY, kAutoDriftZ };
			m_localPos += _drift * _dt;

			m_localOffset = m_localPos - m_LocalPos;
		}

		m_mRotation = Math::Matrix::CreateFromYawPitchRoll(
			DirectX::XMConvertToRadians(m_movieDeg.y),
			DirectX::XMConvertToRadians(m_movieDeg.x),
			DirectX::XMConvertToRadians(m_movieDeg.z));
	}

	m_mWorld = m_mLocalPos * m_mRotation * _targetMat;

	// ↓壁(障害物)に埋まらないための座標補正↓
	// プレイヤーからカメラへレイを飛ばし、壁に当たったらその手前までカメラを引き寄せる
	if (_spTarget)
	{
		Math::Vector3 _origin = _spTarget->GetPos();
		_origin.y += kChestHeight;	// プレイヤーの胸あたりから見る

		Math::Vector3 _toCam = m_mWorld.Translation() - _origin;
		const float _camDist = _toCam.Length();

		if (_camDist > kMinCamDist)
		{
			_toCam /= _camDist;

			KdCollider::RayInfo _wallRay;
			_wallRay.m_pos = _origin;
			_wallRay.m_dir = _toCam;
			_wallRay.m_range = _camDist + kWallMargin;	// カメラの少し後ろの壁も拾う
			_wallRay.m_type = KdCollider::TypeCameraWall;

			// 一番プレイヤーに近い壁を探す
			float _nearest = FLT_MAX;
			for (std::weak_ptr<KdGameObject> wpGameObj : m_wpHitObjectList)
			{
				std::shared_ptr<KdGameObject> _spGameObj = wpGameObj.lock();
				if (!_spGameObj) { continue; }

				std::list<KdCollider::CollisionResult> _retList;
				_spGameObj->Intersects(_wallRay, &_retList);

				for (auto& ret : _retList)
				{
					const float _hitDist = (ret.m_hitPos - _origin).Length();
					_nearest = std::min(_nearest, _hitDist);
				}
			}

			if (_nearest < FLT_MAX)
			{
				const float _newDist = std::max(_nearest - kWallMargin, kWallMinDistance);
				if (_newDist < _camDist)
				{
					SetPos(_origin + _toCam * _newDist);
				}
			}
		}
	}

	// ↓地面に埋まらないための座標補正↓
	// ①当たり判定(レイ判定)用の情報作成
	KdCollider::RayInfo _rayGround;

	// レイの発射位置を設定
	_rayGround.m_pos = GetPos();

	// レイの発射方向を設定
	_rayGround.m_dir = Math::Vector3::Down;

	// レイの長さを設定
	_rayGround.m_range = kGroundRayRange;

	if (_spTarget)
	{
		Math::Vector3 _targetPos = _spTarget->GetPos();
		_targetPos.y += kGroundTargetOffsetY;
		_rayGround.m_dir = _targetPos - GetPos();
		_rayGround.m_range = _rayGround.m_dir.Length();
		_rayGround.m_dir.Normalize();
	}

	// 当たり判定をしたいタイプを設定
	_rayGround.m_type = KdCollider::TypeGround;

	// ②HIT判定対象オブジェクトに総当たり
	for (std::weak_ptr<KdGameObject> wpGameObj : m_wpHitObjectList)
	{
		std::shared_ptr<KdGameObject> _spGameObj = wpGameObj.lock();
		if (_spGameObj)
		{
			std::list<KdCollider::CollisionResult> _retRayList;
			_spGameObj->Intersects(_rayGround, &_retRayList);

			// ③ 結果を使って座標を補完する
			// レイに当たったリストから一番近いオブジェクトを検出
			float _maxOverlap = 0;
			Math::Vector3 _hitPos = {};
			bool _isHit = false;
			for (auto& ret : _retRayList)
			{
				// レイを遮断しオーバーした長さが
				// 一番長いものを探す
				if (_maxOverlap < ret.m_overlapDistance)
				{
					_maxOverlap = ret.m_overlapDistance;
					_hitPos = ret.m_hitPos;
					_isHit = true;
				}
			}
			if (_isHit)
			{
				// 何かしらの障害物に当たっている
				SetPos(_hitPos + _rayGround.m_dir * kGroundPushDist);
			}
		}
	}
}

void TPSCamera::PreDraw()
{
	if (!m_spCamera) { return; }

	// ==================================================
	// エディターデバッグ
	// ==================================================
	if (!MapEditor::Instance().IsExpired()) { return; }

	m_spCamera->SetCameraMatrix(m_mWorld);
	m_spCamera->SetToShader();
}

void TPSCamera::TriggerShake(const float strength)
{
	m_shakeStrength = strength;
	m_elapsedTime = 0.0f;
	m_isShaking = true;
}

void TPSCamera::EndMovie()
{
	m_isMovieWorld = false;
	m_isMovie = false;
	m_localPos = m_LocalPos;

	// マウス回転の基準位置に戻す(開始時にカメラが飛ばないように)
	// 別のウィンドウを触っているときは、マウスを動かさない
	if (IsGameWindowActive())
	{
		SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);
	}
}

void TPSCamera::GetNormalPose(Math::Vector3& pos, Math::Vector3& lookAt)
{
	// PostUpdate の通常時と同じ計算(ローカル座標 → 回転 → ターゲット位置)
	Math::Matrix _targetMat = Math::Matrix::Identity;
	if (const std::shared_ptr<const KdGameObject> _spTarget = m_wpTarget.lock())
	{
		_targetMat = Math::Matrix::CreateTranslation(_spTarget->GetPos());
	}

	const Math::Matrix _world = Math::Matrix::CreateTranslation(m_LocalPos) * GetRotationMatrix() * _targetMat;

	pos = _world.Translation();
	lookAt = pos + _world.Backward() * kLookAtDistance;
}

Math::Vector3 TPSCamera::GetForward() const
{
	// このカメラは +Z(Backward)の向きを見る
	Math::Vector3 _dir = m_mWorld.Backward();
	_dir.Normalize();
	return _dir;
}

void TPSCamera::ScreenShake()
{
	if (!m_isShaking) return;

	// kShakeDuration: 揺れの持続時間
	// kShakeFrequency: 揺れの速さ（1秒あたりの振動回数の目安）
	// kShakeAmplitude: 揺れの最大振幅

	// _progress: 0.0(開始) ～ 1.0(終了) に正規化した経過時間
	float _progress = m_elapsedTime / kShakeDuration; // 0～1
	_progress = std::min(_progress, 1.0f);

	// 減衰カーブ：OutSineを反転させて「強→弱」にする
	const float _decay = 1.0f - KdEase::OutSine(_progress);

	// 揺れ本体：sinで振動を作る（時間経過に応じて位相を進める）
	const float _wave = sin(m_elapsedTime * kShakeFrequency);

	// 最終的なオフセット
	const float _shakeOffset = kShakeAmplitude * _decay * _wave;

	m_localPos = m_LocalPos + m_localOffset + m_rightUp * _shakeOffset * m_shakeStrength;
	m_shakeLocal = m_rightUp * _shakeOffset * m_shakeStrength;

	m_elapsedTime += Application::Instance().GetDeltaTime(); // フレームごとの時間経過を加算

	if (_decay <= 0.0f)
	{
		m_localPos = m_LocalPos + m_localOffset;
		m_shakeLocal = Math::Vector3::Zero;
		m_isShaking = false;
	}
}

void TPSCamera::SnapFollow(const Math::Vector3& targetPos)
{
	m_followPos = targetPos;
	m_prevTargetPos = targetPos;
	m_followState = FollowState::Fixed;
	m_camSpeed = 0.0f;
	m_moveTime = 0.0f;
}

void TPSCamera::UpdateFollowPos(const Math::Vector3& targetPos, bool isNormal, bool isEase)
{
	// 通常のカメラでない間は、プレイヤーの位置に合わせておく(戻ったときに飛ばないように)
	if (!isNormal || !m_isFollowReady)
	{
		SnapFollow(targetPos);
		m_isFollowReady = isNormal;
		return;
	}

	const float _dt = Application::Instance().GetDeltaTime();
	if (_dt <= 0.0f) return;	// ヒットストップ中は、カメラも止める

	// プレイヤーの速度(水平方向)を、前のフレームからの移動量で求める
	Math::Vector3 _step = targetPos - m_prevTargetPos;
	_step.y = 0.0f;
	m_prevTargetPos = targetPos;

	// ワープしたときは、カメラも即座に合わせる
	if (_step.Length() > kTeleportDist)
	{
		SnapFollow(targetPos);
		return;
	}

	const float _speed = _step.Length() / _dt;

	// 状態の切り替え
	// イージングを使う間だけ「移動中」になる。使わなくなったら、遅れた分を滑らかに戻す
	if (isEase && _speed > kFollowStartSpeed && m_followState != FollowState::Moving)
	{
		m_followState = FollowState::Moving;
		m_moveTime = 0.0f;
	}
	else if (m_followState == FollowState::Moving && (!isEase || _speed < kFollowStopSpeed))
	{
		StartFollowReturn(targetPos);
	}

	switch (m_followState)
	{
	case FollowState::Fixed:
		m_followPos = targetPos;
		break;

	case FollowState::Moving:
		UpdateFollowMoving(targetPos, _speed, _dt);
		break;

	case FollowState::Returning:
		UpdateFollowReturning(targetPos, _dt);
		break;
	}
}

void TPSCamera::UpdateFollowMoving(const Math::Vector3& targetPos, float playerSpeed, float dt)
{
	m_moveTime += dt;
	const float _t = std::min(m_moveTime / kFollowRampTime, 1.0f);

	// カメラの速さ: 0 → プレイヤーと同じ速さ(始めはゆっくり、だんだん速く)
	m_camSpeed = playerSpeed * KdEase::InSine(_t);

	// プレイヤーのほうへ、その速さで進む(行き過ぎない)
	Math::Vector3 _gap = targetPos - m_followPos;
	float _gapLen = _gap.Length();
	if (_gapLen > 0.0f)
	{
		m_followPos += _gap * (std::min(m_camSpeed * dt, _gapLen) / _gapLen);
	}

	// 離れすぎたら、プレイヤーが画面から出ないよう引き戻す
	_gap = targetPos - m_followPos;
	_gapLen = _gap.Length();
	if (_gapLen > m_followMaxGap)
	{
		m_followPos = targetPos - _gap * (m_followMaxGap / _gapLen);
	}
}

void TPSCamera::StartFollowReturn(const Math::Vector3& targetPos)
{
	m_followState = FollowState::Returning;
	m_returnStartPos = m_followPos;
	m_returnTime = 0.0f;

	// OutSineの出だしの速さ(距離 × π/2 ÷ 時間)が、止まる直前のカメラの速さと同じになる時間
	// (止まった瞬間にカメラの速さが飛ばないようにする)
	const float _gapLen = (targetPos - m_followPos).Length();
	const float _duration = _gapLen * DirectX::XM_PIDIV2 / std::max(m_camSpeed, FLT_EPSILON);
	m_returnDuration = std::clamp(_duration, kReturnMinTime, kReturnMaxTime);
}

void TPSCamera::UpdateFollowReturning(const Math::Vector3& targetPos, float dt)
{
	m_returnTime += dt;
	const float _t = std::min(m_returnTime / m_returnDuration, 1.0f);

	// 固定位置(今のプレイヤーの位置)へ: 最初は速く、最後はゆっくり
	m_followPos = Math::Vector3::Lerp(m_returnStartPos, targetPos, KdEase::OutSine(_t));

	if (_t >= 1.0f)
	{
		m_followPos = targetPos;
		m_followState = FollowState::Fixed;
		m_camSpeed = 0.0f;
	}
}