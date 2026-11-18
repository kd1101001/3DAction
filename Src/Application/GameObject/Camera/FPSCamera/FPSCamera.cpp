#include "FPSCamera.h"

#include "../../../main.h"

#include "../../../Editor/MapEditor/MapEditor.h"

void FPSCamera::Init()
{
	// 親クラスの初期化呼び出し
	CameraBase::Init();

	// 基準点(ターゲット)の目線
	m_mLocalPos = Math::Matrix::CreateTranslation(0, 0.0f, 0.0f);

	SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);
}

void FPSCamera::PostUpdate()
{
	// ==================================================
	// エディターデバッグ
	// ==================================================
	if (MapEditor::Instance().IsExpired()) { return; }

	// ターゲットの行列(有効な場合利用する)
	Math::Matrix								_targetMat = Math::Matrix::Identity;
	const std::shared_ptr<const KdGameObject>	_spTarget = m_wpTarget.lock();
	if (_spTarget)
	{
		_targetMat = Math::Matrix::CreateTranslation(_spTarget->GetPos());
	}

	// ====================================================
	// カメラの移動処理
	// ====================================================
	// 今向いている方向ベクトル

	// マウスの中ボタンが押されている間だけ回転する
	if (GetAsyncKeyState(VK_MBUTTON) & 0x8000)
	{
		if (!m_isMButtonOnce)
		{
			// ↓マウスを中心座標へ
			m_FixMousePos.x = 640;
			m_FixMousePos.y = 360;

			// マウス座標をセットする
			SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);

			m_isMButtonOnce = true;
		}

		// =====================================
		// カメラの回転
		// =====================================
		UpdateRotateByMouse();
	}
	else
	{
		m_isMButtonOnce = false;
	}

	// パン・ドリーの方向計算に使うため、ここで一旦回転行列を更新
	m_mRotation = GetRotationMatrix();

	// =====================================
	// カメラの平行移動(右クリックドラッグ)
	// =====================================
	if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
	{
		if (!m_isRButtonOnce)
		{
			m_FixMousePos.x = 640;
			m_FixMousePos.y = 360;
			SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);
			m_isRButtonOnce = true;
		}

		UpdatePanByMouse();
	}
	else
	{
		m_isRButtonOnce = false;
	}

	// =====================================
	// カメラの前後移動(ホイール)
	// =====================================
	// カメラ回転中はホイールでの前後移動を無効化する
	if (!m_isMButtonOnce)
	{
		UpdateDollyByWheel();
	}

	m_mRotation = GetRotationMatrix();
	m_mWorld = m_mRotation * m_mLocalPos * _targetMat;

	//MapEditor::Instance().ClearLog();
	//MapEditor::Instance().AddLog("%f,%f,%f\n", m_mLocalPos.Translation().x, m_mLocalPos.Translation().y, m_mLocalPos.Translation().z);
	//MapEditor::Instance().AddLog("%f,%f,%f", m_DegAng.x, m_DegAng.y, m_DegAng.z);
}

void FPSCamera::PreDraw()
{
	if (!m_spCamera) { return; }

	m_spCamera->SetCameraMatrix(m_mWorld);
	m_spCamera->SetToShader();
}

void FPSCamera::CreateMatrix()
{
	m_mWorld = GetRotationMatrix() * m_mLocalPos;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 右クリックドラッグでカメラを上下左右に平行移動させる処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void FPSCamera::UpdatePanByMouse()
{
	POINT _nowPos;
	GetCursorPos(&_nowPos);

	POINT _mouseMove{};
	_mouseMove.x = _nowPos.x - m_FixMousePos.x;
	_mouseMove.y = _nowPos.y - m_FixMousePos.y;

	SetCursorPos(m_FixMousePos.x, m_FixMousePos.y);

	// カメラの右方向・上方向(現在の向きを基準に取得)
	Math::Vector3 right = m_mRotation.Right();
	Math::Vector3 up = m_mRotation.Up();

	// 感度調整用
	const float panSpeed = 0.02f;

	// 右にドラッグ→カメラは左へ、上にドラッグ→カメラは下へ(掴んで引っ張る感覚)
	Math::Vector3 move = (-right * static_cast<float>(_mouseMove.x) + up * static_cast<float>(_mouseMove.y)) * panSpeed;

	m_mLocalPos.Translation(m_mLocalPos.Translation() + move);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// マウスホイールでカメラを前後に移動させる処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void FPSCamera::UpdateDollyByWheel()
{
	// ImGuiパネル上でのスクロール操作と衝突しないようにする
	if (ImGui::GetIO().WantCaptureMouse) { return; }

	float wheel = static_cast<float>(Application::Instance().GetMouseWheelValue());
	if (wheel == 0.0f) { return; }

	// カメラの前方向(Backwardの逆)
	Math::Vector3 forward = m_mRotation.Backward();
	forward.Normalize();

	// 感度調整用
	const float dollySpeed = 0.05f;

	m_mLocalPos.Translation(m_mLocalPos.Translation() + forward * wheel * dollySpeed);
}