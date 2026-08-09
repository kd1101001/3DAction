#include "Player.h"

#include "AssetManager.h"

#include "../../Camera/TPSCamera/TPSCamera.h"

#include "../../../Action/Attack/Attack.h"

#include "../../../Scene/SceneManager.h"

#include "../../Weapon/Sword/Sword.h"

void Player::Init()
{
	m_spModel = std::make_shared<KdModelWork>();
	m_spModel->SetModelData(ASSET_MGR.GetFilePath("Player"));

	PlayAnimation("Idle", true, 0, 0);
	//PlayAnimation("Run", true, 0, 0);

	ASSET_MGR.LoadJson("AttackAnimation", m_atkJson);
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
			const nlohmann::json& atkTypeJson =
				(m_attackType == Attack::AttackType::light) ? m_atkJson["Light"] : m_atkJson["Heavy"];


			if (m_isAttackNext && m_attackCnt < atkTypeJson["Path"].size() && !m_spAttack)
			{
				m_isAttackNext = false;

				if (m_attackType == Attack::AttackType::light)
				{
					UpdateAttackAnimation(m_atkJson["Light"]);
				}
				else if (m_attackType == Attack::AttackType::heavy)
				{
					UpdateAttackAnimation(m_atkJson["Heavy"]);
				}
			}
			else
			{
				if (m_animator.IsAnimationEnd())
				{
					m_isAttack = false;
					m_isAttackNext = false;
					m_attackCnt = 0;
					PlayAnimation("Idle", true, 5);
				}
			}
		}
	}

	// 操作
	Control();

	// 座標更新処理
	m_pos += m_moveDir * m_MoveSpeed * m_moveStartSpeed;

	// 座標処理
	m_pos.y -= m_gravity;

	m_gravity += 0.02f;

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

	// ====================================================
	// 当たり判定：レイ
	// ====================================================
	// レイ判定用の変数を作成
	KdCollider::RayInfo ray;
	// レイの発射位置を設定
	ray.m_pos = m_pos;
	//// 足元からの位置にする
	//ray.m_pos.y += 0.5f;
	// 段差の許容範囲
	float enableStepHigh = 0.2f;
	ray.m_pos.y += enableStepHigh;
	// レイの発射方向を設置
	ray.m_dir = { 0,-1,0 };
	// レイの長さを設定
	ray.m_range = m_gravity + enableStepHigh;
	// 当たり判定をしたいタイプを設定
	ray.m_type = KdCollider::TypeGround;

	// ====================================================
	// デバッグワイヤー：レイ
	// ====================================================
	//m_pDebugWire->AddDebugLine(ray.m_pos, ray.m_dir, ray.m_range);

	// レイに当たったオブジェクト情報を格納するリスト
	std::list<KdCollider::CollisionResult>retRayList;

	// 全オブジェクトと当たり判定を行う
	for (auto& obj : SceneManager::Instance().GetGroundObjList())
	{
		// レイと当たり判定！！
		obj->Intersects(ray, &retRayList);
	}

	// レイに当たったリストから一番近いオブジェクトを探す
	float maxOverLap = 0;
	Math::Vector3 hitPos;
	bool isHit = false;

	for (auto& ret : retRayList)
	{
		// レイを遮断しオーバーした長さが一番長いものを探す
		if (maxOverLap < ret.m_overlapDistance)
		{
			// 更新
			maxOverLap = ret.m_overlapDistance;
			hitPos = ret.m_hitPos;
			isHit = true;
		}
	}

	if (isHit)
	{
		// 当たっていたら当たった座標をプレイヤー座標にセット
		m_pos = hitPos + Math::Vector3(0, 0.0f, 0);
		m_gravity = 0.0f;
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
	// 移動キー入力の初期化
	m_isMoveKey = false;

	if (!m_isAttack)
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
			m_isMoveKey = true;
		}
		else if (GetAsyncKeyState('S') & 0x8000)
		{
			// 後ろ
			m_moveDir += Math::Vector3::TransformNormal({ 0, 0, -1 }, camRotYMat);
			m_isMove = true;
			m_isMoveKey = true;
		}
		if (GetAsyncKeyState('D') & 0x8000)
		{
			// 右
			m_moveDir += Math::Vector3::TransformNormal({ 1, 0, 0 }, camRotYMat);
			m_isMove = true;
			m_isMoveKey = true;
		}
		else if (GetAsyncKeyState('A') & 0x8000)
		{
			// 左
			m_moveDir += Math::Vector3::TransformNormal({ -1, 0, 0 }, camRotYMat);
			m_isMove = true;
			m_isMoveKey = true;
		}

		// 移動ベクトルの正規化
		m_moveDir.Normalize();
	}

	if (m_isMove)
	{
		if (m_isMoveKey)
		{
			PlayAnimation("Run", true, 3);

			// アニメーションの速度が1.0fを超えないように制限
			if (m_animSpeed > 1.0f)
			{
				m_animSpeed = 1.0f;
			}

			// 移動方向と現在の向きの差
			Math::Vector3 dir = m_moveDir - m_mWorld.Forward();

			// 移動方向と現在の向きの差が小さい場合、移動開始時の速度を上げる
			if (dir.Length() < 0.8f)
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

		// =======================================================================
		// 攻撃中の移動処理
		// =======================================================================
		if (m_isAttack)
		{
			if (m_spAttack)
			{
				// 攻撃アニメーションの開始時間に達したら移動方向を設定
				if (m_animator.GetTime() >= m_atkJson["StartTime"][m_attackCnt])
				{
					// 攻撃中の移動方向を設定
					m_moveDir = m_mWorld.Forward();
					m_moveDir.Normalize();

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
				m_moveDir = Math::Vector3::Zero;
				m_moveStartSpeed = 0.0f;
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

bool Player::GetLastCombo() const
{
	// 最後の攻撃の時（３回目）
	if (m_attackCnt >= m_AttackCntMax)
	{
		return true;
	}
	else
	{
		return false;
	}
}

bool Player::GetAttack() const
{
	if (m_spAttack)return true;
	return false;
}

void Player::AttackControl()
{
	if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
	{
		if (!m_isKey)
		{
			if (!m_isAttack)
			{
				if (m_attackCoolTime <= 0)
				{
					// 攻撃タイプの設定（弱）
					m_attackType = Attack::light;
					UpdateAttackAnimation(m_atkJson["Light"]);
				}
			}
			else
			{
				if (m_spAttack)
				{
					if (!m_isAttackNext)
					{
						// 攻撃タイプの設定（弱）
						m_attackType = Attack::light;
						// 攻撃中に次の攻撃をする
						m_isAttackNext = true;
						// 攻撃回数を増やす
						++m_attackCnt;
					}
				}
			}

			m_isKey = true;
		}
	}
	else if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
	{
		if (!m_isKey)
		{
			if (!m_isAttack)
			{
				if (m_attackCoolTime <= 0)
				{
					// 攻撃タイプの設定（強）
					m_attackType = Attack::heavy;
					UpdateAttackAnimation(m_atkJson["Heavy"]);
				}
			}
			else
			{
				if (m_spAttack)
				{
					if (!m_isAttackNext)
					{
						// 攻撃タイプの設定（強）
						m_attackType = Attack::heavy;
						// 攻撃中に次の攻撃をする
						m_isAttackNext = true;
						// 攻撃回数を増やす
						++m_attackCnt;
					}
				}
			}

			m_isKey = true;
		}
	}
	else
	{
		m_isKey = false;
	}
}

void Player::UpdateAttack()
{
	// 上限値を設定
	if (m_attackCnt >= 2)
	{
		m_attackCnt = 2;
	}
	else
	{
		AttackControl();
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

void Player::UpdateAttackAnimation(const nlohmann::json _attackJson)
{
	// 攻撃の生成
	m_spAttack = std::make_shared<Attack>();
	m_spAttack->Init();
	m_spAttack->SetType((Attack::AttackType)m_attackType);
	m_spAttack->SetPlayerPos(m_pos);
	m_spAttack->SetAttackCnt(m_attackCnt, m_AttackCntMax);
	m_spAttack->SetEnableCnt(_attackJson["EnableCnt"][m_attackCnt]);
	m_spAttack->SetAttackEnableTime(_attackJson["AttackEnableTime"][m_attackCnt]);

	if(!m_wpSword.expired())
	{
		m_spAttack->SetSword(m_wpSword.lock());
		m_spAttack->SetSwordPos(m_wpSword.lock()->GetTipPos());
	}

	// クールタイムをセットする
	m_attackCoolTime = m_AttackCoolTimeMax;

	m_isMove = true;

	// 攻撃の設定
	m_isAttack = true;
	m_animSpeed = 1.3f;
	m_moveStartSpeed = 0.0f;

	// 攻撃アニメーションの再生
	PlayAnimation(_attackJson["Path"][m_attackCnt], false, 5, _attackJson["StartTime"][m_attackCnt]);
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
		if (angle > 8)
		{
			// 回転角度の上限を設定
			angle = 8;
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