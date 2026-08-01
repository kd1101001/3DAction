#include "Player.h"

#include "AssetManager.h"

#include "../../Camera/TPSCamera/TPSCamera.h"

#include "../../../Action/Attack/Attack.h"

void Player::Init()
{
	m_spModel = std::make_shared<KdModelWork>();
	m_spModel->SetModelData(ASSET_MGR.GetFilePath("Player"));

	PlayAnimation("Idle", true, 0, 0);
	//PlayAnimation("Run", true, 0, 0);
}

void Player::Update()
{
	if (!m_spModel) return;

	// 攻撃処理
	UpdateAttack();

	// アニメーション更新処理
	// ノードの行列処理
	m_animator.AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
	m_spModel->CalcNodeMatrices();

	// 攻撃をしているか判定
	{
		if (m_isAttack)
		{
			if (m_animator.IsAnimationEnd())
			{
				m_isAttack = false;
				PlayAnimation("Idle", true, 5);
			}
		}
	}

	// 操作
	Control();

	// 座標更新処理
	m_pos += m_moveDir * m_MoveSpeed * m_moveStartSpeed;

	// プレイヤーの回転方向を更新
	UpdateRotateDir();

	// ===========================================
	// 行列処理
	// ===========================================

	// 回転
	Math::Matrix mRote = Math::Matrix::Identity;
	if (!m_wpCamera.expired())
	{
		mRote =
			Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(180.0f)) *
			m_rotYMat;
	}
	
	// 座標
	Math::Matrix mTrans = Math::Matrix::CreateTranslation(m_pos);

	// 行列合成
	m_mWorld = mRote * mTrans;
}

void Player::PostUpdate()
{
	if (m_spAttack)
	{
		// 攻撃の後更新処理
		m_spAttack->PostUpdate();
	}
}

void Player::DrawLit()
{
	if (!m_spModel) return;

	// モデルの描画
	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

void Player::DrawDebug()
{
	if (!m_spAttack) return;

	m_spAttack->DrawDebug();
}

void Player::Control()
{
	if (m_isAttack) return;

	// 回転行列（Y軸）
	Math::Matrix camRotYMat;

	if (!m_wpCamera.expired())
	{
		// カメラの回転座標（Y軸）を取得
		camRotYMat = m_wpCamera.lock()->GetRotationYMatrix();
	}

	// 移動ベクトルの初期化
	m_moveDir = Math::Vector3::Zero;

	// 移動中フラグの初期化
	m_isMove = false;

	// =======================================================================
	// 移動処理：キー操作
	// =======================================================================
	if (GetAsyncKeyState('W') & 0x8000)
	{
		// 前
		m_moveDir += Math::Vector3::TransformNormal({ 0, 0, 1 }, camRotYMat);
		m_isMove = true;
	}
	if (GetAsyncKeyState('S') & 0x8000)
	{
		// 後ろ
		m_moveDir += Math::Vector3::TransformNormal({ 0, 0, -1 }, camRotYMat);
		m_isMove = true;
	}
	if (GetAsyncKeyState('A') & 0x8000)
	{
		// 左
		m_moveDir += Math::Vector3::TransformNormal({ -1, 0, 0 }, camRotYMat);
		m_isMove = true;
	}
	if (GetAsyncKeyState('D') & 0x8000)
	{
		// 右
		m_moveDir += Math::Vector3::TransformNormal({ 1, 0, 0 }, camRotYMat);
		m_isMove = true;
	}

	// 移動ベクトルの正規化
	m_moveDir.Normalize();

	if (m_isMove)
	{
		PlayAnimation("Run", true, 3);

		// 移動開始時の速度を徐々に上げる
		m_animSpeed += 0.02f;

		// アニメーションの速度が1.0fを超えないように制限
		if (m_animSpeed > 1.0f)
		{
			m_animSpeed = 1.0f;
		}

		// 移動方向と現在の向きの差
		Math::Vector3 dir = m_moveDir - m_mWorld.Forward();

		// 移動方向と現在の向きの差が小さい場合、移動開始時の速度を上げる
		if (dir.Length() < 0.5f)
		{
			m_moveStartSpeed += 0.01f;
			m_moveStartSpeed *= 1.05f;
			// 移動開始時の速度が1.0fを超えないように制限
			if (m_moveStartSpeed > 1.0f)
			{
				m_moveStartSpeed = 1.0f;
			}
		}
	}
	else
	{
		PlayAnimation("Idle", true, 5);

		m_moveStartSpeed = 0.0f;
		m_animSpeed = 1.0f;
	}
}

int Player::GetAttackType() const
{
	return m_attackType;
}

bool Player::GetAttack() const
{
	if (m_spAttack)return true;
	return false;
}

void Player::UpdateAttack()
{
	if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
	{
		if (m_attackCoolTime <= 0)
		{
			if (!m_isAttack)
			{
				// 座標の算術
				Math::Vector3 targetPos = m_pos + m_mWorld.Forward() * 5.0f;
				m_attackType = Attack::light;

				// 攻撃の生成
				m_spAttack = std::make_shared<Attack>();
				m_spAttack->Init();
				m_spAttack->SetType((Attack::AttackType)m_attackType);
				m_spAttack->SetPos(targetPos);
				m_spAttack->SetPlayerPos(m_pos);

				// クールタイムをセットする
				m_attackCoolTime = m_AttackCoolTimeMax;

				// プレイヤーの移動を止める
				m_moveDir = Math::Vector3::Zero;

				// 攻撃の設定
				m_isAttack = true;
				m_animSpeed = 1.0f;
				PlayAnimation("LightAttack", false, 10);
			}
		}
	}
	if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
	{
		if (m_attackCoolTime <= 0)
		{
			if (!m_spAttack)
			{
				// 座標の算術
				Math::Vector3 targetPos = m_pos + m_mWorld.Forward() * 5.0f;
				m_attackType = Attack::heavy;

				// 攻撃の生成
				m_spAttack = std::make_shared<Attack>();
				m_spAttack->Init();
				m_spAttack->SetType((Attack::AttackType)m_attackType);
				m_spAttack->SetPos(targetPos);
				m_spAttack->SetPlayerPos(m_pos);

				// クールタイムをセットする
				m_attackCoolTime = m_AttackCoolTimeMax;
			}
		}
	}

	if (m_spAttack)
	{
		// 攻撃更新処理
		m_spAttack->Update();

		// 有効期限が切れた場合
		if (m_spAttack->IsExpired())
		{
			m_spAttack = nullptr;
		}
	}
	else
	{
		if (m_attackCoolTime > 0)
		{
			// クールタイムを減らす
			--m_attackCoolTime;
		}
	}
}

void Player::UpdateRotateDir()
{
	if (!m_isMove) return;

	if (m_isAttack) return;

	// 向きたい方向
	Math::Vector3 toDir = m_moveDir;

	// 内積を求める（ここから！）
	float dot = m_mWorld.Forward().Dot(toDir);
	//	  ↑cos（なす角）

	// 角度を出す（ラジアン角）
	float angle = acos(dot);

	angle = DirectX::XMConvertToDegrees(angle);

	// 求めた角度が少しでもあるなら
	if (angle >= 0.1)
	{
		if (angle > 6)
		{
			// 回転角度の上限を設定
			angle = 6;
		}

		// 外積：２つのベクトルに対し垂直なベクトルを算出
		Math::Vector3 cross = m_mWorld.Forward().Cross(toDir);

		if (cross.y >= 0)
		{
			// 外積が上を向いている
			m_angle += angle;
			if (m_angle > 360)
			{
				m_angle -= 360;
			}
		}
		else
		{
			// 外積が下を向いている
			m_angle -= angle;
			if (m_angle < -360)
			{
				m_angle += 360;
			}
		}
	}

	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}