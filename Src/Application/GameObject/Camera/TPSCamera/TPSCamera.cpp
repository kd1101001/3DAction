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

	m_FixMousePos.x = 640;
	m_FixMousePos.y = 360;

	SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);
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

	// ターゲットの行列(有効な場合利用する)
	Math::Matrix								_targetMat = Math::Matrix::Identity;
	const std::shared_ptr<const KdGameObject>	_spTarget = m_wpTarget.lock();
	if (_spTarget)
	{
		_targetMat = Math::Matrix::CreateTranslation(_spTarget->GetPos());
	}

	// カメラの回転
	if (m_isRotate)
	{
		m_localOffset = Math::Vector3::Zero;
		UpdateRotateByMouse();
		m_mRotation = GetRotationMatrix();
	}
	else
	{
		if (!m_isRotateStop)
		{
			m_movieDeg.x += 0.3f * (Application::Instance().GetDeltaTime() * 60);
			m_movieDeg.y += (Application::Instance().GetDeltaTime() * 60);

			Math::Vector3 add = { 0.0f, 0.0015f, -0.1f };
			m_localPos += add * (Application::Instance().GetDeltaTime() * 60);

			m_localOffset = m_localPos - m_LocalPos;
		}

		m_mRotation = Math::Matrix::CreateFromYawPitchRoll(
			DirectX::XMConvertToRadians(m_movieDeg.y),
			DirectX::XMConvertToRadians(m_movieDeg.x),
			DirectX::XMConvertToRadians(m_movieDeg.z));
	}

	m_mWorld = m_mLocalPos * m_mRotation * _targetMat;

	// ↓めり込み防止の為の座標補正計算↓
	// ①当たり判定(レイ判定)用の情報作成
	KdCollider::RayInfo rayInfo;
	// レイの発射位置を設定
	rayInfo.m_pos = GetPos();

	// レイの発射方向を設定
	rayInfo.m_dir = Math::Vector3::Down;
	// レイの長さを設定
	rayInfo.m_range = 1000.f;
	if (_spTarget)
	{
		Math::Vector3 _targetPos = _spTarget->GetPos();
		_targetPos.y += 0.1f;
		rayInfo.m_dir = _targetPos - GetPos();
		rayInfo.m_range = rayInfo.m_dir.Length();
		rayInfo.m_dir.Normalize();
	}

	// 当たり判定をしたいタイプを設定
	rayInfo.m_type = KdCollider::TypeGround;

	// ②HIT判定対象オブジェクトに総当たり
	for (std::weak_ptr<KdGameObject> wpGameObj : m_wpHitObjectList)
	{
		std::shared_ptr<KdGameObject> spGameObj = wpGameObj.lock();
		if (spGameObj)
		{
			std::list<KdCollider::CollisionResult> retRayList;
			spGameObj->Intersects(rayInfo, &retRayList);

			// ③ 結果を使って座標を補完する
			// レイに当たったリストから一番近いオブジェクトを検出
			float maxOverLap = 0;
			Math::Vector3 hitPos = {};
			bool hit = false;
			for (auto& ret : retRayList)
			{
				// レイを遮断しオーバーした長さが
				// 一番長いものを探す
				if (maxOverLap < ret.m_overlapDistance)
				{
					maxOverLap = ret.m_overlapDistance;
					hitPos = ret.m_hitPos;
					hit = true;
				}
			}
			if (hit)
			{
				// 何かしらの障害物に当たっている
				Math::Vector3 _hitPos = hitPos;
				_hitPos += rayInfo.m_dir * 0.4f;
				SetPos(_hitPos);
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
	m_elapsedTime	= 0.0f;
	m_isShaking		= true;
}

void TPSCamera::ScreenShake()
{
	if (!m_isShaking) return;

	// duration: 揺れの持続時間
	// frequency: 揺れの速さ（1秒あたりの振動回数の目安）
	// amplitude: 揺れの最大振幅
	float duration  = 0.8f;
	float frequency = 45.0f;
	float amplitude = 6.0f;

	// progress: 0.0(開始) ～ 1.0(終了) に正規化した経過時間
	float progress = m_elapsedTime / duration; // 0～1
	progress = std::min(progress, 1.0f);

	// 減衰カーブ：OutSineを反転させて「強→弱」にする
	float decay = 1.0f - KdEase::OutSine(progress);

	// 揺れ本体：sinで振動を作る（時間経過に応じて位相を進める）
	float wave = sin(m_elapsedTime * frequency);

	// 最終的なオフセット
	float shakeOffset = amplitude * decay * wave;

	m_localPos = m_LocalPos + m_localOffset + m_rightUp * shakeOffset * m_shakeStrength;

	m_elapsedTime += Application::Instance().GetDeltaTime(); // フレームごとの時間経過を加算

	if (decay <= 0.0f)
	{
		m_localPos = m_LocalPos + m_localOffset;
		m_isShaking = false;
	}
}