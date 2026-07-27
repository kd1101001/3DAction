#include "Player.h"

#include "AssetManager.h"

#include "../../Camera/TPSCamera/TPSCamera.h"

#include "../../../Action/Attack/Attack.h"

void Player::Init()
{
	m_spModel = std::make_shared<KdModelWork>();
	m_spModel->SetModelData(ASSET_MGR.GetFilePath("DanceTagaku"));

	//PlayAnimation("Run", true, 0, 0, 5.0f);
	//PlayAnimation("HappyJump", true, 5.0f);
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

	// 操作
	Control();

	// 座標更新処理
	m_pos += m_moveDir * m_MoveSpeed;

	// ===========================================
	// 行列処理
	// ===========================================

	// 回転
	Math::Matrix mRote = Math::Matrix::Identity;
	if (!m_wpCamera.expired())
	{
		mRote =
			Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(270.0f)) *
			m_wpCamera.lock()->GetRotationYMatrix();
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
	// 回転行列（Y軸）
	Math::Matrix camRotYMat;

	if (!m_wpCamera.expired())
	{
		// カメラの回転座標（Y軸）を取得
		camRotYMat = m_wpCamera.lock()->GetRotationYMatrix();
	}

	// 移動ベクトルの初期化
	m_moveDir = Math::Vector3::Zero;

	// =======================================================================
	// 移動処理：キー操作
	// =======================================================================
	if (GetAsyncKeyState('W') & 0x8000)
	{
		// 前
		m_moveDir += Math::Vector3::TransformNormal({ 0, 0, 1 }, camRotYMat);
	}
	if (GetAsyncKeyState('S') & 0x8000)
	{
		// 後ろ
		m_moveDir += Math::Vector3::TransformNormal({ 0, 0, -1 }, camRotYMat);
	}
	if (GetAsyncKeyState('A') & 0x8000)
	{
		// 左
		m_moveDir += Math::Vector3::TransformNormal({ -1, 0, 0 }, camRotYMat);
	}
	if (GetAsyncKeyState('D') & 0x8000)
	{
		// 右
		m_moveDir += Math::Vector3::TransformNormal({ 1, 0, 0 }, camRotYMat);
	}

	// 移動ベクトルの正規化
	m_moveDir.Normalize();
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
			if (!m_spAttack)
			{
				// 座標の算術
				Math::Vector3 targetPos = m_pos + m_mWorld.Right() * 5.0f;
				m_attackType = Attack::light;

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
	if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
	{
		if (m_attackCoolTime <= 0)
		{
			if (!m_spAttack)
			{
				// 座標の算術
				Math::Vector3 targetPos = m_pos + m_mWorld.Right() * 5.0f;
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