#include "Player.h"

#include "AssetManager.h"

#include "../../Camera/TPSCamera/TPSCamera.h"

#include "../../../Action/Attack/Attack.h"

#include "../../../Scene/SceneManager.h"

#include "../../Weapon/Sword/Sword.h"

#include "../../../Editor/MapEditor/MapEditor.h"

#include "../../../GameSystem/SpriteEffect/SpriteEffectManager.h"

#include "../../../main.h"

void Player::Init()
{
	m_spModel = std::make_shared<KdModelWork>();
	m_spModel->SetModelData(ASSET_MGR.GetFilePath("Player"));

	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation("Idle", true, 0, 0);
	//PlayAnimation("Run", true, 0, 0);

	ASSET_MGR.LoadJson("PlayerData", m_json);
	ASSET_MGR.LoadJson("AttackAnimation", m_atkJson);

	m_hp = m_json["HP"];

	// 敵から「衝突対象」として検出されるようにする
	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypePlayer | KdCollider::Type::TypePlayerDamage;
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Player", Math::Vector3::Zero, m_BumpRadius, m_hitType);

	m_skillCool.Init(kSkillCoolTime);
	m_flurryCool.Init(kFlurryCoolTime);
}

void Player::Update()
{
	if (!m_spModel) return;
	if (m_isTitle)
	{
		m_upAnimator->AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
		m_spModel->CalcNodeMatrices();

		// ゲーム中と同じ向きになるよう、同じ式でワールド行列を作る
		m_mWorld =
			Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(180.0f)) *
			m_rotYMat *
			Math::Matrix::CreateTranslation(m_pos);

		return;
	}

	// クールタイムの更新
	const float _dt = Application::Instance().GetDeltaTime();
	
	// 攻撃が終わった瞬間にクールタイム開始
	if (m_isSkillWaitEnd && !(m_isAttack && m_attackType == Attack::skill))
	{
		m_isSkillWaitEnd = false;
		m_skillCool.Start();
	}
	if (m_isFlurryWaitEnd && !m_isFlurry)
	{
		m_isFlurryWaitEnd = false;
		m_flurryCool.Start();
	}

	m_skillCool.Update(_dt);
	m_flurryCool.Update(_dt);

	// ==================================
	// アニメーション更新処理
	// ノードの行列処理
	// ==================================
	m_upAnimator->AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
	m_spModel->CalcNodeMatrices();

	// 攻撃処理
	UpdateAttack();

	// 攻撃をしているか判定
	if (m_isFlurry)
	{
		// 次の乱撃へ移ってよいか(フレーム指定。未設定ならアニメーション終了を待つ)
		// 通常コンボと違い、判定の終了は待たずに指定フレームで切り替える
		bool canTransition = (m_cancelableFrame >= 0.0f)
			? (m_attackElapsedFrame >= m_cancelableFrame)
			: m_upAnimator->IsAnimationEnd();

		// 最後の乱撃が指定フレームに達したら、入力なしで〆の攻撃へ移る
		if (!m_isFinisher && m_flurryCnt >= m_FlurryCntMax && canTransition)
		{
			StartFinisher();
		}
		else if (m_isAttackNext && canTransition)
		{
			m_isAttackNext = false;
			++m_flurryCnt;
			UpdateFlurryAnimation();
		}
		else if (!m_isAttackNext && !m_spAttack && m_upAnimator->IsAnimationEnd())
		{
			// 次の入力が無ければ、ここで乱撃シーケンスを終える
			m_isAttack = false;
			m_isFlurry = false;
			m_isFinisher = false;
			m_comboBranch = ComboBranch::None;
			m_attackCnt = 0;
			m_flurryCnt = 0;
			m_animSpeed = kDefaultAnimSpeed;
			PlayAnimation("Idle", true, 5);
		}
	}
	else if (m_isAttack)
	{
		const nlohmann::json& comboJson = GetComboJson();

		if (!m_isAttackNext && !m_spAttack &&
			comboJson["Path"].size() == 4 && m_attackCnt == 2)
		{
			++m_attackCnt;
			m_isAttackNext = true;
		}

		// 次のコンボへ切り替えてよいかどうかの判定
		bool canCancel;
		if (m_cancelableFrame >= 0.0f)
		{
			// 設定あり：判定が出終わっていて、かつ指定フレームに達していたら切り替え可
			bool isHitWindowOver = !m_spAttack || m_spAttack->IsHitWindowOver();
			bool isFrameReached = m_attackElapsedFrame >= m_cancelableFrame;
			canCancel = isHitWindowOver && isFrameReached;
		}
		else
		{
			// 未設定：アニメーションが終わるまで待つ
			canCancel = m_upAnimator->IsAnimationEnd();
		}

		if (m_isAttackNext && m_attackCnt < (int)comboJson["Path"].size() && canCancel)
		{
			m_isAttackNext = false;
			UpdateAttackAnimation(comboJson);
		}
		else
		{
			if (m_upAnimator->IsAnimationEnd())
			{
				m_isAttack = false;
				m_isAttackNext = false;
				m_isSpecialAttack = false;
				m_comboBranch = ComboBranch::None;
				m_attackCnt = 0;
				m_animSpeed = kDefaultAnimSpeed;
				PlayAnimation("Idle", true, 5);
			}
		}
	}

	if (m_isHitSmall)
	{
		if (m_upAnimator->IsAnimationEnd())
		{
			m_isHitSmall = false;
			m_animSpeed = kDefaultAnimSpeed;
			PlayAnimation("Idle", true, 5);
		}
	}

	// 敗北中：跪くアニメーションが終わったら、跪いたままのループへ移る
	if (m_isDefeated)
	{
		m_defeatFrame += Application::Instance().GetDeltaTime() * 60;

		if (!m_isDefeatLoop && m_upAnimator->IsAnimationEnd())
		{
			m_isDefeatLoop = true;
			PlayAnimation("KnockDownLoop", true, 1);
		}
	}

	// 操作
	Control();

	// 攻撃による移動(JSONで設定した移動量・イージング)
	UpdateAttackMove();

	// ====================================================
	// 
	// 土埃
	// 
	// ====================================================
	if (m_upAnimator->GetAnimationName() == "Run")
	{
		if ((int)m_upAnimator->GetTime() % 10 == 0)
		{
			SpriteEffectManager::Instance().Play("RunDust", m_pos, Math::Vector3(KdRandom::GetFloat(-1, 1), KdRandom::GetFloat(-1, 1), KdRandom::GetFloat(-1, 1)));
		}
	}

	// ====================================================
	// 
	// 座標処理
	// 
	// ====================================================
	float speedScale = m_isEnemyAhead ? m_frontSlowSpeedScale : 1.0f;
	m_move = m_MoveSpeed * m_moveStartSpeed * speedScale;
	m_pos += m_mWorld.Forward() * m_move * (Application::Instance().GetDeltaTime() * 60);

	// 重力処理
	m_pos.y -= m_gravity * (Application::Instance().GetDeltaTime() * 60);

	m_gravity += 0.02f * (Application::Instance().GetDeltaTime() * 60);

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

	if (m_spAttack)
	{
		m_spAttack->SetMatrix(m_mWorld, m_angle);
	}
}

void Player::PostUpdate()
{
	if (m_isTitle)return;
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

	// ====================================================
	// 当たり判定：衝突
	// -----
	// 敵の押しのけ
	// 壁の当たり判定
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Radius = m_BumpRadius;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Center.y += m_BumpRadius;
	sphere.m_type = KdCollider::TypeBump;

	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	// このフレームで押している敵がいたかどうかをリセットしてから判定する
	m_isPushingEnemy = false;

	for (auto& wpObj : m_nearByBumpCache)
	{
		std::shared_ptr<KdGameObject> obj = wpObj.lock();
		if (!obj) continue;
		if (obj.get() == this) continue;

		if (!obj->IsPush())
		{
			// 押しのけられない相手は、逆にプレイヤーが押し出される
			std::list<KdCollider::CollisionResult> solidRet;
			if (obj->Intersects(sphere, &solidRet))
			{
				for (auto& ret : solidRet)
				{
					if (ret.m_overlapDistance < 0.01f) continue;

					ret.m_hitDir.y = 0;
					ret.m_hitDir.Normalize();

					// m_hitDirは「相手から見て、プレイヤーがいる方向」なので、+方向へ動けば離れる
					m_pos += ret.m_hitDir * (ret.m_overlapDistance * 0.5f);
				}
			}
			continue;
		}

		std::list<KdCollider::CollisionResult> singleRet;

		if (obj->Intersects(sphere, &singleRet))
		{
			for (auto& ret : singleRet)
			{
				//if (!obj->IsPush()) continue;
				if (ret.m_overlapDistance < 0.01f) continue;

				// 自分(プレイヤー)ではなく、相手(敵)を押しのける
				PushOther(obj, ret);

				// 押しているフラグを立てる
				m_isPushingEnemy = true;
			}
		}
	}

	sphere.m_type = KdCollider::TypeBumpObject;
	std::list<KdCollider::CollisionResult> retBumpObjList;
	for (auto& mapObj : MapEditor::Instance().GetMapObject())
	{
		if (!mapObj) continue;

		mapObj->Intersects(sphere, &retBumpObjList);
	}

	//MapEditor::Instance().ClearLog();
	//MapEditor::Instance().AddLog("%d", (int)retBumpObjList.size());

	for (auto&& ret : retBumpObjList)
	{
		// 少しのめり込みは処理しない
		if (ret.m_overlapDistance < 0.01f) continue;

		// １フレームにどれだけ解決するか
		const float resolveRatio = 0.5f;

		// 当たった面から押し返す
		m_pos += ret.m_hitNDir * (ret.m_overlapDistance * resolveRatio);
	}

	// 前方に敵がいるかどうかを判定する
	CheckEnemyAhead();
}

void Player::DrawLit()
{
	if (!m_spModel) return;

	KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullNone);

	// リムライトの有効化・設定
	KdShaderManager::Instance().m_StandardShader.SetRimLightEnable(true);
	KdShaderManager::Instance().m_StandardShader.SetRimLight(Math::Vector3(0.5f, 1.0f, 1.0f), 2.0f, 0.4f);

	// モデルの描画
	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);

	// リムライトを無効化
	KdShaderManager::Instance().m_StandardShader.SetRimLightEnable(false);

	KdShaderManager::Instance().UndoRasterizerState();
}

void Player::GenerateDepthMapFromLight()
{
	if (!m_spModel) return;

	// モデルの描画
	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

void Player::DrawDebug()
{
	if (!m_spAttack) return;

	//m_spAttack->DrawDebug();
}

void Player::OnHit(const Math::Vector3& _hitDir, bool _isLastCombo, int _attackType, int dmg)
{
	if (m_hp <= 0) return;

	m_hp -= dmg;

	if (m_hp < 0)
	{
		m_hp = 0;
		StartDefeat();
		return;
	}

	if (!m_isAttack && !m_isHitSmall)
	{
		PlayAnimation("Hit", false, 1, 0, 0, true);
		m_isHitSmall = true;
		m_isMove = false;
	}
}

void Player::Control()
{
	// 移動キー入力の初期化
	m_isMoveKey = false;

	if (!m_isAttack && !m_isHitSmall && !m_isDefeated)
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

	// 被弾硬直・敗北中は、今のアニメーションを維持する(下のelseでIdleに上書きしない)
	if (m_isHitSmall || m_isDefeated)
	{
		m_moveDir = Math::Vector3::Zero;
		m_moveStartSpeed = 0.0f;

		if (!m_wpRunSE.expired())
		{
			m_wpRunSE.lock()->Stop();
			m_isRunSE = false;
		}
	}
	else if (m_isMove)
	{
		if (m_isMoveKey)
		{
			PlayAnimation("Run", true, 3);

			m_animSpeed = 1.3f;
			m_moveEase.add = 0.01f;
			m_moveEase.mul = 1.05f;

			// 移動方向と現在の向きの差
			Math::Vector3 dir = m_moveDir - m_mWorld.Forward();

			m_moveStartSpeed += m_moveEase.add * (Application::Instance().GetDeltaTime() * 60);
			m_moveStartSpeed *= std::pow(m_moveEase.mul, (Application::Instance().GetDeltaTime() * 60));
			// 移動開始時の速度が1.0fを超えないように制限
			if (m_moveStartSpeed > 1.0f)
			{
				m_moveStartSpeed = 1.0f;
			}

			if (m_moveStartSpeed > 0.3f)
			{
				if (!m_isRunSE)
				{
					m_wpRunSE = KdAudioManager::Instance().Play("Asset/Sound/SE/Character/RunSE.wav", true);
					m_isRunSE = true;
				}
			}
		}

		// =======================================================================
		// 攻撃中の移動は UpdateAttackMove()(JSON駆動)が担当するため、
		// 従来の前進(m_moveStartSpeedによる加速)は行わない
		// =======================================================================
		if (m_isAttack)
		{
			m_moveDir = Math::Vector3::Zero;
			m_moveStartSpeed = 0.0f;
		}
	}
	else
	{
		m_animSpeed = kDefaultAnimSpeed;
		PlayAnimation("Idle", true, 5);

		m_moveStartSpeed = 0.0f;

		if (!m_wpRunSE.expired())
		{
			m_wpRunSE.lock()->Stop();
			m_isRunSE = false;
		}
	}

	if (m_isAttack)
	{
		if (!m_wpRunSE.expired())
		{
			m_wpRunSE.lock()->Stop();
			m_isRunSE = false;
		}
	}
}

void Player::SetParam(const Math::Vector3& _pos, float angle, bool isTitle)
{
	m_pos = _pos;
	m_angle = angle;
	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(angle));
	m_mWorld = m_rotYMat * Math::Matrix::CreateTranslation(m_pos);
	m_isTitle = isTitle;
}

void Player::PlayIdle()
{
	PlayAnimation("Idle", true, 5);
	m_isMove = false;
	m_isMoveKey = false;

	if (auto runSE = m_wpRunSE.lock())
	{
		runSE->Stop();
		m_isRunSE = false;
	}
}

int Player::GetAttackType() const
{
	return m_attackType;
}

bool Player::GetLastCombo() const
{
	return m_attackCnt >= m_attackCntMax;
}

bool Player::GetAttack() const
{
	if (m_spAttack)return true;
	return false;
}

float Player::GetKnockBackSpeed() const
{
	// 乱撃(2回目以降)はFlurryノード(フラット形式)を参照する
	if (m_isFlurry && m_flurryCnt > 0)
	{
		const nlohmann::json& flurryJson = m_atkJson["Flurry"];
		return flurryJson.contains("KnockBackSpeed")
			? (float)flurryJson["KnockBackSpeed"] : kDefaultKnockBackSpeed;
	}

	// 通常コンボ・浮かせ攻撃：現在の攻撃タイプ・分岐のノードから、現在の段の値を取る
	const nlohmann::json& comboJson = GetComboJson();
	if (comboJson.contains("KnockBackSpeed") &&
		m_attackCnt < (int)comboJson["KnockBackSpeed"].size())
	{
		return comboJson["KnockBackSpeed"][m_attackCnt];
	}

	if (m_isFinisher)
	{
		const nlohmann::json& finisherJson = m_atkJson["Finisher"];
		if (finisherJson.contains("KnockBackSpeed") && !finisherJson["KnockBackSpeed"].empty())
		{
			return finisherJson["KnockBackSpeed"][0];
		}
		return kDefaultKnockBackSpeed;
	}

	return kDefaultKnockBackSpeed;
}



Player::ComboGuideInfo Player::GetComboGuideInfo() const
{
	ComboGuideInfo _info;

	// 乱撃：浮かせ(1回目のQ)＋乱撃3回 ＝ 4段として数える
	if (m_isFlurry)
	{
		_info.isActive = true;
		_info.maxCnt = m_FlurryCntMax + 1;
		_info.doneCnt = std::min(m_flurryCnt + 1, _info.maxCnt);

		// 〆の攻撃は自動で出るので、乱撃を打ち切るまでの間だけQを出す
		if (!m_isFinisher && m_flurryCnt < m_FlurryCntMax) _info.nextKey[0] = 3;   // Q
		return _info;
	}

	// 通常攻撃・スキルのコンボ中だけ表示(乱撃・必殺は対象外)
	if (!m_isAttack || m_isFlurry || m_isSpecialAttack) return _info;
	if (m_attackType != Attack::light && m_attackType != Attack::heavy && m_attackType != Attack::skill) return _info;

	const int _next = m_attackCnt + 1;   // 次の段

	if (m_attackType == Attack::skill)
	{
		const int _size = static_cast<int>(m_atkJson["Skill"]["Path"].size());

		_info.isActive = true;
		_info.maxCnt = _size;
		_info.doneCnt = std::min(_next, _size);
		if (_next < _size) _info.nextKey[0] = 2;   // E
		return _info;
	}

	const char* _name = (m_attackType == Attack::light) ? "Light" : "Heavy";
	const int _size1 = static_cast<int>(m_atkJson[_name]["Branch1"]["Path"].size());
	const int _size2 = static_cast<int>(m_atkJson[_name]["Branch2"]["Path"].size());

	if (m_comboBranch == ComboBranch::None)
	{
		// 分岐前：左・右どちらにも続けられるなら両方出す
		_info.maxCnt = std::max(_size1, _size2);

		int _slot = 0;
		if (_next < _size1) _info.nextKey[_slot++] = 0;
		if (_next < _size2) _info.nextKey[_slot++] = 1;
	}
	else
	{
		const bool _isBranch1 = (m_comboBranch == ComboBranch::Branch1);
		const int _size = _isBranch1 ? _size1 : _size2;

		_info.maxCnt = _size;
		if (_next < _size) _info.nextKey[0] = _isBranch1 ? 0 : 1;
	}

	_info.isActive = true;
	_info.doneCnt = std::min(_next, _info.maxCnt);
	return _info;
}

void Player::AttackControl()
{
	if (m_isDefeated) return;

	bool isLeft = GetAsyncKeyState(VK_LBUTTON) & 0x8000;
	bool isRight = GetAsyncKeyState(VK_RBUTTON) & 0x8000;
	bool isE = GetAsyncKeyState('E') & 0x8000;
	bool isQ = GetAsyncKeyState('Q') & 0x8000;

	if (!(isLeft || isRight || isE || isQ))
	{
		m_isKey = false;
		return;
	}

	if (m_isKey) return;
	m_isKey = true;

	if (isLeft)
	{
		HandleComboInput(Attack::light, true);
	}
	else if (isRight)
	{
		HandleComboInput(Attack::heavy, false);
	}
	else if (isE)
	{
		HandleComboInput(Attack::skill, true);
	}
	else if (isQ)
	{
		HandleFlurryInput();
	}
}

void Player::UpdateAttack()
{
	AttackControl();

	// ====================================
	// 
	// カメラの回転処理
	// 
	// ====================================
	if (m_isSpecialAttack)
	{
		if (m_upAnimator->GetTime() >= m_atkJson["Special"]["HitStartFrame"][0])
		{
			if (!m_isChangeCam)
			{
				m_isChangeCam = true;

				Application::Instance().StartSlowMotion(0.01f);
			}

			if (!m_wpCamera.expired())
			{
				m_wpCamera.lock()->SetRoteStop(true);
			}
		}
	}
	if (m_isChangeCam)
	{
		m_changeCamCnt += (Application::Instance().GetDeltaTime() * 60) * m_animSpeed;
		if (m_changeCamCnt > (40 + m_atkJson["Special"]["HitFrame"][0]))
		{
			m_changeCamCnt = 0;

			if (!m_wpCamera.expired())
			{
				m_isChangeCam = false;
				m_wpCamera.lock()->SetRotateFlg(true, 0);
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

void Player::UpdateAttackAnimation(const nlohmann::json _attackJson)
{
	// 攻撃の生成
	m_attackCntMax = (int)_attackJson["Path"].size() - 1;   // 追加

	LoadAttackMove(_attackJson);

	m_spAttack = std::make_shared<Attack>();
	m_spAttack->Init();
	m_spAttack->SetType((Attack::AttackType)m_attackType);
	m_spAttack->SetPlayerPos(m_pos);
	m_spAttack->SetMatrix(m_mWorld, m_angle);
	m_spAttack->SetAttackCnt(m_attackCnt, m_attackCntMax, _attackJson["Damage"][m_attackCnt]);
	m_spAttack->SetEnableCnt(_attackJson["EnableCnt"][m_attackCnt]);
	m_spAttack->SetHitStartFrame(_attackJson["HitStartFrame"][m_attackCnt]);
	m_spAttack->SetHitFrame(_attackJson["HitFrame"][m_attackCnt]);

	// 1段で複数回ヒットさせる場合(HitCountが2以上)は、ヒット区間を等間隔に並べて設定する
	int hitCount = 1;
	if (_attackJson.contains("HitCount") && m_attackCnt < (int)_attackJson["HitCount"].size())
	{
		hitCount = _attackJson["HitCount"][m_attackCnt];
	}

	if (hitCount >= 2)
	{
		const float hitStart = _attackJson["HitStartFrame"][m_attackCnt];
		const float hitFrame = _attackJson["HitFrame"][m_attackCnt];

		float hitInterval = 0.0f;
		if (_attackJson.contains("HitInterval") && m_attackCnt < (int)_attackJson["HitInterval"].size())
		{
			hitInterval = _attackJson["HitInterval"][m_attackCnt];
		}

		std::vector<Attack::HitWindow> windows;
		for (int i = 0; i < hitCount; ++i)
		{
			Attack::HitWindow hw;
			hw.startFrame = hitStart + hitInterval * i;
			hw.hitFrame = hitFrame;
			windows.push_back(hw);
		}
		m_spAttack->SetHitWindows(windows);
	}

	m_spAttack->SetSEStartFrame(_attackJson["AttackSEName"][m_attackCnt], _attackJson["SEStartFrame"][m_attackCnt], _attackJson["AttackSENum"][m_attackCnt]);
	m_spAttack->SetAttackPath(_attackJson["Path"][m_attackCnt]);
	Math::Vector3 boxSize =
	{
		_attackJson["BoxSize"]["X"][m_attackCnt],
		_attackJson["BoxSize"]["Y"][m_attackCnt],
		_attackJson["BoxSize"]["Z"][m_attackCnt]
	};
	m_spAttack->SetBoxSize(boxSize);

	if (!m_wpSword.expired())
	{
		m_spAttack->SetSword(m_wpSword.lock());
		m_spAttack->SetSwordPos(m_wpSword.lock()->GetTipPos());
	}

	if (!m_wpCamera.expired())
	{
		m_spAttack->SetCamera(m_wpCamera.lock());
	}

	// キャンセル可能フレームを読み込む(未設定なら-1のまま)
	if (_attackJson.contains("CancelableFrame"))
	{
		m_cancelableFrame = _attackJson["CancelableFrame"][m_attackCnt];
	}
	else
	{
		m_cancelableFrame = -1.0f;
	}

	// クールタイムをセットする
	m_attackCoolTime = m_AttackCoolTimeMax;

	m_isMove = true;

	// 攻撃の設定
	m_isAttack = true;
	m_moveStartSpeed = 0.0f;

	// アニメーション速度もJSONで管理する(未設定なら既定値)
	m_animSpeed = kDefaultAnimSpeed;
	if (_attackJson.contains("AnimSpeed") &&
		m_attackCnt < (int)_attackJson["AnimSpeed"].size())
	{
		m_animSpeed = _attackJson["AnimSpeed"][m_attackCnt];
	}

	// ブレンドタイムはJSONで管理する(未設定なら既定値)
	float blendTime = kDefaultBlendTime;
	if (_attackJson.contains("BlendTime") &&
		m_attackCnt < (int)_attackJson["BlendTime"].size())
	{
		blendTime = _attackJson["BlendTime"][m_attackCnt];
	}

	// 攻撃アニメーションの再生
	PlayAnimation(_attackJson["Path"][m_attackCnt], false, blendTime, _attackJson["StartFrame"][m_attackCnt]);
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
			m_angle += angle * (Application::Instance().GetDeltaTime() * 60);
			if (m_angle > 360)
			{
				m_angle -= 360;
			}
		}
		else
		{
			// 外積が下を向いている
			m_angle -= angle * (Application::Instance().GetDeltaTime() * 60);
			if (m_angle < -360)
			{
				m_angle += 360;
			}
		}
	}

	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}

void Player::PushOther(const std::shared_ptr<KdGameObject>& _target, KdCollider::CollisionResult& _ret)
{
	_ret.m_hitDir.y = 0;
	_ret.m_hitDir.Normalize();

	const float resolveRaito = 0.8f;

	// m_hitDirは「相手(敵)から見て、判定を呼んだ側(プレイヤー)がいる方向」のはずなので、
	// 敵を押しのけるには"逆方向"(-m_hitDir)へ敵を動かす
	Math::Vector3 pushDir = -_ret.m_hitDir;

	Math::Vector3 newPos = _target->GetPos() + pushDir * (_ret.m_overlapDistance * resolveRaito);
	_target->SetPos(newPos);
}

void Player::CheckEnemyAhead()
{
	m_isEnemyAhead = false;

	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	Math::Vector3 forwardDir = m_mWorld.Forward();
	forwardDir.Normalize();

	for (auto& wpObj : m_nearByBumpCache)
	{
		std::shared_ptr<KdGameObject> obj = wpObj.lock();
		if (!obj) continue;
		if (obj.get() == this) continue;

		Math::Vector3 toObj = obj->GetPos() - m_pos;
		float dist = toObj.Length();

		if (dist > m_frontCheckDistance) continue;

		toObj.Normalize();

		// 自分の前方方向と、相手への方向がどれだけ近いか(内積)
		float dot = forwardDir.Dot(toObj);

		if (dot > m_frontCheckDotThreshold)
		{
			m_isEnemyAhead = true;
			break;
		}
	}
}

const nlohmann::json& Player::GetComboJson() const
{
	switch (m_attackType)
	{
	case Attack::light:
		return (m_comboBranch == ComboBranch::Branch2) ? m_atkJson["Light"]["Branch2"] : m_atkJson["Light"]["Branch1"];
	case Attack::heavy:
		return (m_comboBranch == ComboBranch::Branch2) ? m_atkJson["Heavy"]["Branch2"] : m_atkJson["Heavy"]["Branch1"];
	case Attack::skill:
		return m_atkJson["Skill"];
	default:
		return m_atkJson["Light"]["Branch1"];
	}
}

void Player::HandleComboInput(int type, bool pressedLeft)
{
	// ---- 新規攻撃の開始 ----
	if (!m_isAttack && !m_isSpecialAttack && !m_isHitSmall && !m_isFlurry)
	{
		if (m_attackCoolTime > 0) return;
		if (type == Attack::skill && !m_skillCool.IsReady()) return;

		m_attackType = type;
		m_comboBranch = ComboBranch::None;
		m_attackCnt = 0;

		m_moveEase.add = 0.01f;
		m_moveEase.mul = 1.04f;

		UpdateAttackAnimation(GetComboJson());

		if (type == Attack::skill) m_isSkillWaitEnd = true;
		return;
	}

	// ---- コンボ継続 ----
	// スキル(E)・乱撃(Q)は、それぞれ専用の呼び出し元から来るので type と一致するはず。
	// 光/重の場合、継続中はボタンの左右(pressedLeft)だけで判定し、typeは見ない。
	if (type == Attack::skill && m_attackType != Attack::skill) return;
	// (light/heavy同士の継続は、type比較をせず下へ進む)

	if (!m_spAttack) return;
	if (m_isAttackNext) return;

	// 攻撃時間が一定になるまで次のコンボを受けつけない
	if (!CanAcceptNextInput()) return;

	if (m_comboBranch == ComboBranch::None)
	{
		m_comboBranch = (m_attackType == Attack::skill) ? ComboBranch::Branch1
			: (pressedLeft ? ComboBranch::Branch1 : ComboBranch::Branch2);
	}
	else if (m_attackType != Attack::skill)
	{
		bool isCorrectKey =
			(m_comboBranch == ComboBranch::Branch1 && pressedLeft) ||
			(m_comboBranch == ComboBranch::Branch2 && !pressedLeft);

		if (!isCorrectKey) return;
	}

	const nlohmann::json& comboJson = GetComboJson();
	if (m_attackCnt + 1 >= (int)comboJson["Path"].size()) return;

	++m_attackCnt;
	m_isAttackNext = true;
}

void Player::HandleFlurryInput()
{
	// ---- 1回目のQ：浮かせ(HeavyAttackCombo11)を再生する ----
	if (!m_isFlurry)
	{
		if (m_isAttack || m_isSpecialAttack || m_isHitSmall) return;
		if (m_attackCoolTime > 0) return;
		if (!m_flurryCool.IsReady()) return;

		m_attackType = Attack::heavy;
		m_comboBranch = ComboBranch::Branch2;
		m_attackCnt = 0;
		m_isFlurry = true;
		m_isFinisher = false;
		m_flurryCnt = 0;

		m_moveEase.add = 0.01f;
		m_moveEase.mul = 1.04f;

		UpdateAttackAnimation(m_atkJson["Heavy"]["Branch2"]);   // index0 = HeavyAttackCombo11
		m_spAttack->SetType(Attack::launch);

		// 浮かせ攻撃から乱撃へ移るフレーム(Flurryノードで管理)。未設定なら-1(アニメ終了待ち)
		const nlohmann::json& flurryJson = m_atkJson["Flurry"];
		m_cancelableFrame = flurryJson.contains("LaunchTransitionFrame")
			? (float)flurryJson["LaunchTransitionFrame"] : -1.0f;

		m_isFlurryWaitEnd = true;
		return;
	}

	// ---- 2回目以降のQ：乱撃(FlurryAttack)の再生を予約する ----
	if (m_flurryCnt >= m_FlurryCntMax) return;
	if (!m_spAttack) return;
	if (m_isAttackNext) return;

	// 攻撃時間が一定になるまで次のコンボを受けつけない
	if (!CanAcceptNextInput()) return;

	m_isAttackNext = true;
}

void Player::UpdateFlurryAnimation()
{
	const nlohmann::json& flurryJson = m_atkJson["Flurry"];

	m_attackElapsedFrame = 0.0f;
	m_attackMoveDistance = 0.0f;

	// 乱撃から次の乱撃へ移るフレーム。未設定なら-1(アニメ終了待ち)
	m_cancelableFrame = flurryJson.contains("TransitionFrame")
		? (float)flurryJson["TransitionFrame"] : -1.0f;

	m_spAttack = std::make_shared<Attack>();
	m_spAttack->Init();
	m_spAttack->SetType(Attack::flurry);
	m_spAttack->SetPlayerPos(m_pos);
	m_spAttack->SetMatrix(m_mWorld, m_angle);
	m_spAttack->SetAttackCnt(m_flurryCnt, m_FlurryCntMax, flurryJson["Damage"]);
	m_spAttack->SetEnableCnt(flurryJson["EnableCnt"]);
	m_spAttack->SetSEStartFrame(flurryJson["AttackSEName"], flurryJson["SEStartFrame"], flurryJson["AttackSENum"]);
	m_spAttack->SetAttackPath(flurryJson["Path"]);

	// 複数ヒット区間を設定する(4区間)
	std::vector<Attack::HitWindow> windows;
	for (auto& w : flurryJson["HitWindows"])
	{
		Attack::HitWindow hw;
		hw.startFrame = w["HitStartFrame"];
		hw.hitFrame = w["HitFrame"];
		hw.seFrame = w.contains("SEFrame") ? (float)w["SEFrame"] : -1.0f;
		hw.seName = w.contains("SEName") ? w["SEName"].get<std::string>() : "";
		windows.push_back(hw);
	}
	m_spAttack->SetHitWindows(windows);

	// 斬撃エフェクト(任意)：JSONに"SlashEffect"があれば設定する
	if (flurryJson.contains("SlashEffect"))
	{
		const nlohmann::json& slashJson = flurryJson["SlashEffect"];

		Attack::SlashEffectParam _slash;
		_slash.name = slashJson.value("Name", std::string(""));
		_slash.countMin = slashJson.value("CountMin", 2);
		_slash.countMax = slashJson.value("CountMax", 3);
		_slash.radiusMin = slashJson.value("RadiusMin", 1.2f);
		_slash.radiusMax = slashJson.value("RadiusMax", 2.4f);
		_slash.heightMin = slashJson.value("HeightMin", 0.4f);
		_slash.heightMax = slashJson.value("HeightMax", 2.0f);
		m_spAttack->SetSlashEffect(_slash);
	}

	Math::Vector3 boxSize =
	{
		flurryJson["BoxSize"]["X"],
		flurryJson["BoxSize"]["Y"],
		flurryJson["BoxSize"]["Z"]
	};
	m_spAttack->SetBoxSize(boxSize);

	if (!m_wpSword.expired())
	{
		m_spAttack->SetSword(m_wpSword.lock());
		m_spAttack->SetSwordPos(m_wpSword.lock()->GetTipPos());
	}

	if (!m_wpCamera.expired())
	{
		m_spAttack->SetCamera(m_wpCamera.lock());
	}

	m_attackCoolTime = m_AttackCoolTimeMax;

	m_isMove = true;
	m_isAttack = true;
	m_moveStartSpeed = 0.0f;

	m_animSpeed = flurryJson.contains("AnimSpeed") ? (float)flurryJson["AnimSpeed"] : kDefaultAnimSpeed;

	// 毎回アニメーションを最初から再生する
	float blendTime = flurryJson.contains("BlendTime") ? (float)flurryJson["BlendTime"] : kDefaultBlendTime;
	PlayAnimation(flurryJson["Path"], false, blendTime, 0, 0, true);
}

void Player::LoadAttackMove(const nlohmann::json& _attackJson)
{
	// 段が変わるたびに初期化する
	m_attackElapsedFrame = 0.0f;
	m_attackMovePrevEased = 0.0f;
	m_attackMoveDistance = 0.0f;

	// 移動設定が無い、または段数が足りない場合は移動しない
	if (!_attackJson.contains("MoveDistance")) return;
	if (m_attackCnt >= (int)_attackJson["MoveDistance"].size()) return;

	m_attackMoveDistance = _attackJson["MoveDistance"][m_attackCnt];
	m_attackMoveStartFrame = _attackJson["MoveStartFrame"][m_attackCnt];
	m_attackMoveEndFrame = _attackJson["MoveEndFrame"][m_attackCnt];

	const std::string easeName = _attackJson["MoveEase"][m_attackCnt];
	if (easeName == "InSine")    m_attackMoveEase = AttackMoveEase::InSine;
	else if (easeName == "OutSine")   m_attackMoveEase = AttackMoveEase::OutSine;
	else if (easeName == "InOutSine") m_attackMoveEase = AttackMoveEase::InOutSine;
	else if (easeName == "OutBounce") m_attackMoveEase = AttackMoveEase::OutBounce;
	else                              m_attackMoveEase = AttackMoveEase::Linear;

	// 方向はその段の開始時点の向きで固定する
	m_attackMoveDir = m_mWorld.Forward();
	m_attackMoveDir.y = 0.0f;
	m_attackMoveDir.Normalize();
}

void Player::UpdateAttackMove()
{
	if (!m_isAttack) return;

	m_attackElapsedFrame += Application::Instance().GetDeltaTime() * 60;

	if (m_attackMoveDistance == 0.0f) return;

	// 開始〜終了フレームの間の進行度(0〜1)
	float progress;
	if (m_attackMoveEndFrame <= m_attackMoveStartFrame)
	{
		progress = (m_attackElapsedFrame >= m_attackMoveEndFrame) ? 1.0f : 0.0f;
	}
	else
	{
		progress = (m_attackElapsedFrame - m_attackMoveStartFrame) /
			(m_attackMoveEndFrame - m_attackMoveStartFrame);
	}
	progress = std::clamp(progress, 0.0f, 1.0f);

	float eased = progress;
	switch (m_attackMoveEase)
	{
	case AttackMoveEase::InSine:    eased = KdEase::InSine(progress);    break;
	case AttackMoveEase::OutSine:   eased = KdEase::OutSine(progress);   break;
	case AttackMoveEase::InOutSine: eased = KdEase::InOutSine(progress); break;
	case AttackMoveEase::OutBounce: eased = KdEase::OutBounce(progress); break;
	default: break;
	}

	// 差分だけ動かす(壁に押し戻された位置から続きを動けるよう、絶対座標は上書きしない)
	m_pos += m_attackMoveDir * m_attackMoveDistance * (eased - m_attackMovePrevEased);
	m_attackMovePrevEased = eased;
}

void Player::StartFinisher()
{
	m_isFinisher = true;
	m_attackCnt = 0;   // Finisherノードは1要素の配列なので、index 0を使う

	UpdateAttackAnimation(m_atkJson["Finisher"]);
	m_spAttack->SetType(Attack::finish);   // 敵が〆の攻撃だと判別できるようにする
}

void Player::StartDefeat()
{
	m_isDefeated = true;
	m_isDefeatLoop = false;
	m_defeatFrame = 0.0f;

	// 進行中の攻撃・被弾硬直・乱撃を打ち切る
	m_isAttack = false;
	m_isAttackNext = false;
	m_isSpecialAttack = false;
	m_isFlurry = false;
	m_isFinisher = false;
	m_isHitSmall = false;
	m_comboBranch = ComboBranch::None;
	m_attackCnt = 0;
	m_flurryCnt = 0;
	m_spAttack = nullptr;
	m_attackMoveDistance = 0.0f;   // 攻撃による移動も止める

	// 移動も止める
	m_moveDir = Math::Vector3::Zero;
	m_moveStartSpeed = 0.0f;
	m_isMove = false;
	m_animSpeed = kDefaultAnimSpeed;

	if (m_pCollider)
	{
		m_pCollider->SetEnableAll(false);   // 倒れた後は、敵の攻撃を受けない
	}

	if (!m_wpRunSE.expired())
	{
		m_wpRunSE.lock()->Stop();
		m_isRunSE = false;
	}

	// 跪くまでのアニメーション
	PlayAnimation("KnockDownStart", false, 3, 0, 0, true);
}

bool Player::CanAcceptNextInput() const
{
	float _enableCnt;

	if (m_isFlurry && m_flurryCnt > 0)
	{
		// 乱撃2発目以降は Flurry ノード(単独の値)
		_enableCnt = m_atkJson["Flurry"]["EnableCnt"];
	}
	else
	{
		// 通常コンボ・浮かせ攻撃は、現在の段の値(配列)
		_enableCnt = GetComboJson()["EnableCnt"][m_attackCnt];
	}

	return m_attackElapsedFrame >= _enableCnt * kNextInputRatio;
}
