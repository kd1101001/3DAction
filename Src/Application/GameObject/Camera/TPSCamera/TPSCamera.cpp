#include "TPSCamera.h"

#include "../../../Editor/MapEditor/MapEditor.h"

void TPSCamera::Init()
{
	// 親クラスの初期化呼び出し
	CameraBase::Init();

	m_localPos = m_LocalPos;

	// 注視点
	m_mLocalPos = Math::Matrix::CreateTranslation(m_localPos);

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
	UpdateRotateByMouse();
	m_mRotation = GetRotationMatrix();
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

void TPSCamera::TriggerShake(const int durationFrames, const float strength)
{
	m_isShaking = true;
	m_shakeCnt = 0;
	m_shakeDuration = durationFrames;
	m_shakeStrength = strength;
}

void TPSCamera::ScreenShake()
{
	if (m_shakeCnt >= m_shakeDuration)
	{
		m_localPos = m_LocalPos;
		m_isShaking = false;
		m_shakeCnt = 0;
		return;
	}

	Math::Vector3 offset = (m_shakeCnt % 2 == 0) ? m_rightUp : m_leftDwn;
	m_localPos = m_LocalPos + offset * m_shakeStrength;

	m_shakeCnt++;
}