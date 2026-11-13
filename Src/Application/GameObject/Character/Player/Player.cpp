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
	// コンボ(技とつながり)
	ASSET_MGR.LoadJson("ComboData", m_comboJson);
	ReloadComboData();

	m_hp = m_json["HP"];

	// 敵から「衝突対象」として検出されるようにする
	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypePlayer | KdCollider::Type::TypePlayerDamage;
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Player", Math::Vector3::Zero, m_BumpRadius, m_hitType);
}

void Player::Update()
{
	// マップエディターを開いている間は動かさない
	if (!MapEditor::Instance().IsExpired()) return;

	const float _dt = Application::Instance().GetDeltaTime() * 60;

	if (!m_spModel) return;
	if (m_isTitle)
	{
		// アニメーション速度をデフォルト値へ
		m_animSpeed = kDefaultAnimSpeed;

		// 走るSEを消す
		if (auto se = m_wpRunSE.lock())
		{
			se->Stop();
			m_isRunSE = false;
		}

		// ノックダウン以外はアイドル状態へ
		if (!m_isDefeated)
		{
			PlayAnimation("Idle", true, 5);
		}

		m_upAnimator->AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
		m_spModel->CalcNodeMatrices();

		// ゲーム中と同じ向きになるよう、同じ式でワールド行列を作る
		m_mWorld =
			Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(180.0f)) *
			m_rotYMat *
			Math::Matrix::CreateTranslation(m_pos);

		return;
	}

	// ==================================
	// アニメーション更新処理
	// ノードの行列処理
	// ==================================
	m_upAnimator->AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
	m_spModel->CalcNodeMatrices();

	if (m_hitEffectAlpha > 0.0f)
	{
		m_hitEffectAlpha -= _dt * 0.01f;
	}

	if (m_hitEffectAlpha <= 0.0f)
	{
		m_hitEffectAlpha = 0.0f;
	}

	// 攻撃処理
	UpdateAttack();

	// 連続ヒット数: 最後のヒットから一定時間たったら0に戻す
	if (m_hitTimer > 0.0f)
	{
		m_hitTimer -= _dt;
		if (m_hitTimer <= 0.0f)
		{
			m_hitTimer = 0.0f;
			m_hitCount = 0;
		}
	}

	// 必殺技のクールタイム
	if (m_specialCoolTime > 0.0f)
	{
		m_specialCoolTime = std::max(0.0f, m_specialCoolTime - _dt);
	}

	// コンボの進行(次の技へ移るか、終わるか)
	if (m_combo.IsActive())
	{
		const bool _isHitWindowOver = !m_spAttack || m_spAttack->IsHitWindowOver();

		const ComboController::Result _result =
			m_combo.Update(_dt, _isHitWindowOver, m_upAnimator->IsAnimationEnd());

		if (_result.type == ComboController::Result::Type::StartAttack)
		{
			StartAttack(*_result.pAttack);
		}
		else if (_result.type == ComboController::Result::Type::End)
		{
			EndCombo();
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

	// カメラ固定(技の間だけ)
	UpdateCameraFix();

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
	if (auto spCamera = m_wpCamera.lock())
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

void Player::DrawSprite()
{
	if (auto _spTex = m_wpHitEffectTex.lock())
	{
		const Math::Color col = { 1,1,1,m_hitEffectAlpha };
		KdShaderManager::Instance().m_spriteShader.DrawTex(_spTex, 0, 0, nullptr, &col);
	}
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

	m_hitEffectAlpha = 1.0f;
	m_hp > 30 ?
		m_wpHitEffectTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("DamageEffectTex1")) :
		m_wpHitEffectTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("DamageEffectTex2"));

	if (m_hp <= 0)
	{
		m_hp = 0;
		StartDefeat();
		return;
	}

	if (!m_isAttack && !m_isHitSmall)
	{
		PlayAnimation("Hit", false, 1);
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

		if (auto spCamera = m_wpCamera.lock())
		{
			// カメラの回転座標（Y軸）を取得
			camRotYMat = spCamera->GetRotationYMatrix();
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

		if (auto runSE = m_wpRunSE.lock())
		{
			runSE->Stop();
			m_isRunSE = false;
		}
	}
	else if (m_isMove)
	{
		if (m_isMoveKey)
		{
			PlayAnimation("Run", true, 3);

			m_animSpeed = 1.3f;
			m_moveEase.add = 0.02f;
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
					if (auto se = m_wpRunSE.lock()) { se->SetVolume(0.08f); }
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

		if (auto runSE = m_wpRunSE.lock())
		{
			runSE->Stop();
			m_isRunSE = false;
		}
	}

	if (m_isAttack)
	{
		if (auto runSE = m_wpRunSE.lock())
		{
			runSE->Stop();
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

void Player::StopForEvent()
{
	// コンボ・攻撃判定・攻撃移動を打ち切る
	m_combo.Reset();
	m_spAttack = nullptr;
	m_attackMoves.clear();
	m_isAttack = false;
	m_isSpecialAttack = false;
	m_isHitSmall = false;

	// 技のカメラ固定は戻さずに手放す(この後ムービーがカメラを引き継ぐ)
	m_isCameraFix = false;
	m_isCameraOrbit = false;

	// 移動を止める
	m_moveDir = Math::Vector3::Zero;
	m_moveStartSpeed = 0.0f;
	m_isMove = false;
	m_isMoveKey = false;

	// ボタンを押したままムービーが明けても、攻撃が出ないようにする
	for (bool& _isKey : m_isPrevAttackKey) { _isKey = true; }

	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation("Idle", true, 5);

	if (auto _spRunSE = m_wpRunSE.lock())
	{
		_spRunSE->Stop();
		m_isRunSE = false;
	}
}

int Player::GetAttackType() const
{
	return m_attackType;
}

bool Player::GetLastCombo() const
{
	const AttackData* _pAttack = m_combo.GetCurrentAttack();

	return _pAttack ? _pAttack->isKnockdown : false;
}

bool Player::GetAttack() const
{
	if (m_spAttack)return true;
	return false;
}

float Player::GetKnockBackSpeed() const
{
	const AttackData* _pAttack = m_combo.GetCurrentAttack();

	return _pAttack ? _pAttack->knockBackSpeed : kDefaultKnockBackSpeed;
}

void Player::ReloadComboAttacks()
{
	if (m_spComboData) m_spComboData->ReloadAttacks(m_comboJson);
}

bool Player::ReloadComboData()
{
	// 新しいデータで読み込み、成功したときだけ差し替える(失敗しても今のコンボは壊れない)
	auto _spNew = std::make_shared<ComboData>();
	if (!_spNew->Load(m_comboJson)) return false;

	m_spComboData = _spNew;
	m_combo.SetData(m_spComboData);

	// データが入れ替わったので、攻撃中だった場合は打ち切る
	if (m_isAttack) EndCombo();

	return true;
}

void Player::AttackControl()
{
	if (m_isAttackLock) return;
	if (m_isDefeated) return;

	// 論理入力へ変換する(キーボード。コントローラーは後で追加する)
	// TODO: コントローラー X=弱 / Y=強 / 必殺ボタンは未定
	bool _isDown[(int)ComboInput::Count] = {};
	_isDown[(int)ComboInput::Weak] = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	_isDown[(int)ComboInput::Strong] = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
	_isDown[(int)ComboInput::Special] = (GetAsyncKeyState('F') & 0x8000) != 0;

	// 押した瞬間だけ反応する。同じフレームに複数押されたら、最初の1つだけ扱う
	bool _isHandled = false;

	for (int _i = 0; _i < (int)ComboInput::Count; ++_i)
	{
		const bool _isPressed = _isDown[_i] && !m_isPrevAttackKey[_i];
		m_isPrevAttackKey[_i] = _isDown[_i];

		if (_isPressed && !_isHandled)
		{
			_isHandled = true;
			HandleAttackInput((ComboInput)_i);
		}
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

			if (auto spCamera = m_wpCamera.lock())
			{
				spCamera->SetRoteStop(true);
			}
		}
	}
	if (m_isChangeCam)
	{
		m_changeCamCnt += (Application::Instance().GetDeltaTime() * 60) * m_animSpeed;
		if (m_changeCamCnt > (40 + m_atkJson["Special"]["HitFrame"][0]))
		{
			m_changeCamCnt = 0;

			if (auto spCamera = m_wpCamera.lock())
			{
				m_isChangeCam = false;
				spCamera->SetRotateFlg(true, 0);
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

void Player::HandleAttackInput(ComboInput _input)
{
	// 必殺技はクールタイム中は出せない
	if (_input == ComboInput::Special && m_specialCoolTime > 0.0f) return;

	// ---- コンボ中：先行入力として覚える ----
	if (m_combo.IsActive())
	{
		m_combo.PushInput(_input);
		if (_input == ComboInput::Special) { m_specialCoolTime = kSpecialCoolFrame; }
		return;
	}

	// ---- 新規にコンボを始める ----
	if (m_isAttack || m_isSpecialAttack || m_isHitSmall) return;
	if (m_attackCoolTime > 0) return;

	const AttackData* _pAttack = m_combo.Start(_input);
	if (!_pAttack) return;

	// 必殺技を始めたら、クールタイムを始める
	if (_input == ComboInput::Special) { m_specialCoolTime = kSpecialCoolFrame; }

	// 新しいコンボの始まり: ヒット数は0から数え直す
	m_hitCount = 0;
	m_hitTimer = 0.0f;

	m_moveEase.add = 0.01f;
	m_moveEase.mul = 1.04f;

	StartAttack(*_pAttack);
}

void Player::StartAttack(const AttackData& _data)
{
	LoadAttackMove(_data);

	m_attackType = (int)_data.type;

	m_spAttack = std::make_shared<Attack>();
	m_spAttack->Init();
	m_spAttack->SetType(_data.type);
	m_spAttack->SetPlayerPos(m_pos);
	m_spAttack->SetMatrix(m_mWorld, m_angle);
	m_spAttack->SetAttackCnt(0, 0, _data.damage);
	m_spAttack->SetKnockdown(_data.isKnockdown);
	m_spAttack->SetEnableCnt(std::lround(_data.enableCnt));
	m_spAttack->SetHitStartFrame(_data.hitStartFrame);
	m_spAttack->SetHitFrame(_data.hitFrame);

	// 複数回ヒットする技は、ヒット区間を設定する
	if (!_data.hitWindows.empty())
	{
		m_spAttack->SetHitWindows(_data.hitWindows);
	}

	m_spAttack->SetSEStartFrame(_data.seName, _data.seStartFrame, _data.seNum);
	m_spAttack->SetAttackPath(_data.anim);
	m_spAttack->SetBoxSize(_data.boxSize);
	if (_data.isEarlyBox) m_spAttack->SetEarlyBoxSize(_data.earlyBoxSize);

	if (_data.isSlashEffect)
	{
		m_spAttack->SetSlashEffect(_data.slash);
	}

	// 技ごとのエフェクト(フレーム指定・ヒット時)。ヒット時の指定が無い技には、既定のヒットエフェクトが出る
	m_spAttack->SetFx(_data.fx);

	// 敵に当たるたびにヒット数を増やす
	m_spAttack->SetOnHit([this]() { AddHitCount(); });

	// カメラ固定(その技の間だけ)。カメラ指定が無い技へ移ったら、戻し始める
	if (_data.isCamera)
	{
		StartCameraFix(_data.camera);
	}
	else
	{
		ReleaseCameraFix();
	}

	// ヒット演出(ヒットストップ・ブラー・色収差・揺れ)
	if (_data.isHitEffect)
	{
		m_spAttack->SetHitEffect(_data.hit);
	}

	if (auto spSword = m_wpSword.lock())
	{
		m_spAttack->SetSword(spSword);
		m_spAttack->SetSwordPos(spSword->GetTipPos());

		// 剣の軌跡の色(技ごと)
		spSword->SetTrailColor(_data.trailTip, _data.trailBase);
	}

	if (auto spCamera = m_wpCamera.lock())
	{
		m_spAttack->SetCamera(spCamera);
	}

	// クールタイムをセットする
	m_attackCoolTime = m_AttackCoolTimeMax;

	m_isMove = true;

	// 攻撃の設定
	m_isAttack = true;
	m_moveStartSpeed = 0.0f;

	m_animSpeed = _data.animSpeed;

	// 攻撃アニメーションの再生(同じ技が続いても、毎回最初から)
	PlayAnimation(_data.anim, false, _data.blendTime, _data.startFrame, 0, true);
}

void Player::EndCombo()
{
	m_combo.Reset();
	ReleaseCameraFix();

	m_isAttack = false;
	m_isSpecialAttack = false;
	m_attackMoves.clear();
	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation("Idle", true, 5);
}

bool Player::CanAttackInput(ComboInput input) const
{
	if (m_isAttackLock || m_isDefeated || m_isTitle || !m_spComboData) return false;

	if (input == ComboInput::Special && m_specialCoolTime > 0.0f) return false;

	// コンボ中は今のノード、そうでなければ最初のノードから、次につながるか
	const ComboNode* _pNode = m_combo.IsActive()
		? m_combo.GetCurrentNode()
		: m_spComboData->GetNode(ComboData::kStartNode);

	return _pNode && _pNode->next[(int)input] >= 0;
}

void Player::AddHitCount()
{
	++m_hitCount;
	m_hitTimer = kHitKeepFrame;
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

void Player::LoadAttackMove(const AttackData& _data)
{
	// 技が変わるたびに作り直す
	m_attackMoves.clear();

	// 方向は技の開始時点の向きで固定する
	Math::Vector3 _forward = m_mWorld.Forward();
	_forward.y = 0.0f;
	_forward.Normalize();

	for (const MoveSegment& _seg : _data.moves)
	{
		ActiveMove _move;
		_move.distance = _seg.distance;
		_move.startFrame = _seg.startFrame;
		_move.endFrame = _seg.endFrame;

		if (_seg.ease == "InSine")         _move.ease = AttackMoveEase::InSine;
		else if (_seg.ease == "OutSine")   _move.ease = AttackMoveEase::OutSine;
		else if (_seg.ease == "InOutSine") _move.ease = AttackMoveEase::InOutSine;
		else if (_seg.ease == "OutBounce") _move.ease = AttackMoveEase::OutBounce;
		else                               _move.ease = AttackMoveEase::Linear;

		// Angle(度)だけ、正面から左右へずらす
		_move.dir = (_seg.angle == 0.0f)
			? _forward
			: Math::Vector3::TransformNormal(_forward, Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(_seg.angle)));

		m_attackMoves.push_back(_move);
	}
}

void Player::UpdateAttackMove()
{
	if (!m_isAttack) return;

	// 経過フレームはコンボ側が数えている
	const float _elapsed = m_combo.GetElapsedFrame();

	// 今フレームの移動量(区間ごとの移動をまとめる)
	Math::Vector3 _moveVec = Math::Vector3::Zero;

	for (ActiveMove& _move : m_attackMoves)
	{
		// 開始〜終了フレームの間の進行度(0〜1)
		float _progress;
		if (_move.endFrame <= _move.startFrame)
		{
			_progress = (_elapsed >= _move.endFrame) ? 1.0f : 0.0f;
		}
		else
		{
			_progress = (_elapsed - _move.startFrame) / (_move.endFrame - _move.startFrame);
		}
		_progress = std::clamp(_progress, 0.0f, 1.0f);

		float _eased = _progress;
		switch (_move.ease)
		{
		case AttackMoveEase::InSine:    _eased = KdEase::InSine(_progress);    break;
		case AttackMoveEase::OutSine:   _eased = KdEase::OutSine(_progress);   break;
		case AttackMoveEase::InOutSine: _eased = KdEase::InOutSine(_progress); break;
		case AttackMoveEase::OutBounce: _eased = KdEase::OutBounce(_progress); break;
		default: break;
		}

		// 差分だけ動かす(壁に押し戻された位置から続きを動けるよう、絶対座標は上書きしない)
		_moveVec += _move.dir * _move.distance * (_eased - _move.prevEased);
		_move.prevEased = _eased;
	}

	// 動かない(または移動量がほぼ0)なら、何もしない
	if (_moveVec.LengthSquared() < 0.000001f) return;

	// 壁の手前までに制限してから動かす(高速移動で壁を貫通しないように)
	m_pos += LimitMoveByWall(_moveVec);

	// 斜めに当たったときなど、壁に残ったわずかなめり込みを完全に押し出す
	ResolveWallCollision(1.0f);
}

// ===========================================================================
// 移動する方向へレイを1本飛ばし、壁に当たったら移動量を制限する
// PostUpdateの壁判定は「動いた後の位置」だけを調べるため、1フレームの移動量が大きいと
// 壁を飛び越えたり、壁の向こう側へ押し出されたりする。
// ===========================================================================
Math::Vector3 Player::LimitMoveByWall(const Math::Vector3& moveVec) const
{
	// 水平方向の移動だけを調べる(高さは、重力と地面判定に任せる)
	Math::Vector3 _horizontal = moveVec;
	_horizontal.y = 0.0f;

	const float _length = _horizontal.Length();
	if (_length < 0.0001f) return moveVec;

	const Math::Vector3 _dir = _horizontal / _length;

	// 壁の判定に使っている球の中心の高さから、移動する方向へレイを飛ばす
	const Math::Vector3 _rayStart = m_pos + Math::Vector3(0.0f, m_BumpRadius, 0.0f);

	// 球の半径ぶん手前で止めたいので、レイは「移動量 + 半径」まで伸ばす
	const float _range = _length + m_BumpRadius;

	// レイの情報を作る(タイプ・レイの始点・方向・長さ)
	KdCollider::RayInfo _ray(KdCollider::TypeBumpObject, _rayStart, _dir, _range);

	std::list<KdCollider::CollisionResult> _retList;
	for (auto& mapObj : MapEditor::Instance().GetMapObject())
	{
		if (!mapObj) continue;

		mapObj->Intersects(_ray, &_retList);
	}

	// 一番近い壁までの距離(当たらなければ _range のまま)
	float _nearest = _range;
	for (auto& ret : _retList)
	{
		// 重なり量 = レイの長さ - 当たるまでの距離
		const float _hitDist = _range - ret.m_overlapDistance;
		_nearest = std::min(_nearest, _hitDist);
	}

	// 壁に当たらなければ、そのまま動く
	if (_nearest >= _range) return moveVec;

	// 壁の手前(球の半径ぶん手前)まで動く
	const float _allowed = std::max(0.0f, _nearest - m_BumpRadius);

	// 水平方向だけ短くする(高さの移動量はそのまま)
	Math::Vector3 _limited = _dir * _allowed;
	_limited.y = moveVec.y;

	return _limited;
}

// ===========================================================================
// 壁(マップオブジェクト)へのめり込みを押し出す
// PostUpdateの壁判定と同じ判定。押し出す割合だけを引数にしている
// ===========================================================================
void Player::ResolveWallCollision(float resolveRatio)
{
	KdCollider::SphereInfo _sphere;
	_sphere.m_sphere.Radius = m_BumpRadius;
	_sphere.m_sphere.Center = m_pos;
	_sphere.m_sphere.Center.y += m_BumpRadius;
	_sphere.m_type = KdCollider::TypeBumpObject;

	std::list<KdCollider::CollisionResult> _retList;
	for (auto& mapObj : MapEditor::Instance().GetMapObject())
	{
		if (!mapObj) continue;

		mapObj->Intersects(_sphere, &_retList);
	}

	for (auto& ret : _retList)
	{
		// 少しのめり込みは処理しない
		if (ret.m_overlapDistance < 0.01f) continue;

		// 当たった面から押し返す
		m_pos += ret.m_hitNDir * (ret.m_overlapDistance * resolveRatio);
	}
}

void Player::StartCameraFix(const CameraFixData& _data)
{
	if (m_isCameraFix)
	{
		if (_data.isOrbit)
		{
			auto _spCam = m_wpCamera.lock();
			if (_spCam) StartCameraOrbit(_data, _spCam->GetPos());
		}
		return;
	}

	auto _spCamera = m_wpCamera.lock();
	if (!_spCamera) return;

	// 開始: 今のカメラ位置と向き
	CameraMovie::WorldPose _from;
	_from.pos = _spCamera->GetPos();
	_from.lookAt = _from.pos + _spCamera->GetMatrix().Backward() * 10.0f;
	_from.degAng = _spCamera->GetDegAng();

	m_cameraDegAng = _from.degAng;
	m_cameraLookHeight = _data.lookHeight;
	m_isCameraLookFixed = _data.isLookAt || _data.isKeepLook || _data.isFixedLook;

	// 固定する位置(ワールド座標、またはプレイヤー基準の相対)
	CameraMovie::WorldPose _to;
	_to.degAng = _from.degAng;

	switch (_data.space)
	{
	case CameraFixData::Space::Player:
	{
		Math::Vector3 _forward = m_mWorld.Forward();
		_forward.y = 0.0f;
		_forward.Normalize();

		_to.pos = m_pos + m_mWorld.Right() * _data.pos.x + Math::Vector3::Up * _data.pos.y + _forward * _data.pos.z;
		break;
	}
	case CameraFixData::Space::Camera:
		// 今のカメラ位置から、指定した量だけ動かす
		_to.pos = _from.pos + _data.pos;
		break;
	default:
		_to.pos = _data.pos;
		break;
	}

	if (_data.isLookAt)
	{
		_to.lookAt = _data.lookAt;
	}
	else if (_data.isKeepLook)
	{
		// 向きは変えず、位置だけ平行に動かす(Pitch があれば、その分だけ下を向く)
		Math::Vector3 _dir = _from.lookAt - _from.pos;
		const float _length = _dir.Length();
		_dir.Normalize();

		// 今の上下の角度から、Pitch(度)だけ下げる
		const float _newPitch = asinf(std::clamp(_dir.y, -1.0f, 1.0f)) - DirectX::XMConvertToRadians(_data.pitch);

		Math::Vector3 _horizontal(_dir.x, 0.0f, _dir.z);
		if (_horizontal.LengthSquared() > 0.0f) _horizontal.Normalize();

		_dir = _horizontal * cosf(_newPitch) + Math::Vector3::Up * sinf(_newPitch);

		_to.lookAt = _to.pos + _dir * _length;
	}
	else
	{
		_to.lookAt = m_pos + Math::Vector3(0.0f, _data.lookHeight, 0.0f);
	}

	// 止まっている時間は、技が終わるまで(ReleaseCameraFix で戻りへ移る)
	constexpr float kHoldForever = 1.0e9f;
	m_cameraMovie.StartWorld(_from, _to, _data.goTime, kHoldForever, _data.backTime);

	_spCamera->SetRotateByMouse(false);
	_spCamera->SetMovieWorld(_from.pos, _from.lookAt, m_cameraDegAng);

	m_isCameraFix = true;
	m_isEnemyFade = _data.isEnemyFade;
	m_isCameraOrbit = false;
	if (_data.isOrbit) StartCameraOrbit(_data, _to.pos);   // 切り替え先から周回を始める
}

void Player::UpdateCameraFix()
{
	if (!m_isCameraFix) return;

	auto _spCamera = m_wpCamera.lock();
	if (!_spCamera)
	{
		m_isCameraFix = false;
		return;
	}

	if (m_cameraMovie.IsGoing())
	{
		if (m_isCameraOrbit)
		{
			// 技の経過フレームから、周回の進み具合(0〜1)を出す。終わったら、その位置で止まる
			const float _end = std::max(m_orbitData.orbitEndFrame, 0.001f);
			const float _t = std::clamp(m_combo.GetElapsedFrame() / _end, 0.0f, 1.0f);
			const float _e = KdEase::InOutSine(_t);

			const float _angle = m_orbitStartAngle + DirectX::XMConvertToRadians(m_orbitData.orbitDegrees) * _e;
			const float _radius = m_orbitStartRadius + (m_orbitData.orbitRadius - m_orbitStartRadius) * _e;
			const float _height = m_orbitStartHeight + (m_orbitData.orbitHeight - m_orbitStartHeight) * _e;

			CameraMovie::WorldPose _pose;
			_pose.pos = m_pos + Math::Vector3(sinf(_angle) * _radius, _height, cosf(_angle) * _radius);
			_pose.lookAt = m_pos + Math::Vector3(0.0f, m_cameraLookHeight, 0.0f);
			_pose.degAng = m_cameraDegAng;
			m_cameraMovie.SetHoldPose(_pose);
		}
		else if (!m_isCameraLookFixed)
		{
			m_cameraMovie.SetTargetLookAt(m_pos + Math::Vector3(0.0f, m_cameraLookHeight, 0.0f));
		}
	}
	else
	{
		// 戻っている間: 動いたプレイヤーの、通常のカメラ位置へ向かう
		CameraMovie::WorldPose _return;
		_spCamera->GetNormalPose(_return.pos, _return.lookAt);
		_return.degAng = m_cameraDegAng;
		m_cameraMovie.SetReturnPose(_return);
	}

	m_cameraMovie.UpdateWorld(Application::Instance().GetDeltaTime());

	const CameraMovie::WorldPose& _pose = m_cameraMovie.GetWorldPose();
	_spCamera->SetMovieWorld(_pose.pos, _pose.lookAt, m_cameraDegAng);

	if (m_cameraMovie.IsFinished())
	{
		_spCamera->EndMovie();
		_spCamera->SetRotateByMouse(true);
		m_isCameraOrbit = false;
		m_isCameraFix = false;
	}
}

void Player::ReleaseCameraFix()
{
	if (!m_isCameraFix) return;

	m_isCameraOrbit = false;

	// 通常カメラの向きを、プレイヤーの正面に揃える(= 背後に戻る)
	Math::Vector3 _forward = m_mWorld.Forward();
	_forward.y = 0.0f;
	if (_forward.LengthSquared() > 0.0001f)
	{
		_forward.Normalize();
		m_cameraDegAng.y = DirectX::XMConvertToDegrees(atan2f(_forward.x, _forward.z));
	}

	m_cameraMovie.BeginBack();
}

void Player::StartDefeat()
{
	m_isDefeated = true;
	m_isDefeatLoop = false;
	m_defeatFrame = 0.0f;

	// 進行中の攻撃・被弾硬直・乱撃を打ち切る
	m_isAttack = false;
	m_isSpecialAttack = false;
	m_isHitSmall = false;
	m_combo.Reset();
	ReleaseCameraFix();
	m_spAttack = nullptr;
	m_attackMoves.clear();   // 攻撃による移動も止める

	// 移動も止める
	m_moveDir = Math::Vector3::Zero;
	m_moveStartSpeed = 0.0f;
	m_isMove = false;
	m_animSpeed = kDefaultAnimSpeed;

	if (m_pCollider)
	{
		m_pCollider->SetEnableAll(false);   // 倒れた後は、敵の攻撃を受けない
	}

	if (auto runSE = m_wpRunSE.lock())
	{
		runSE->Stop();
		m_isRunSE = false;
	}

	// 跪くまでのアニメーション
	PlayAnimation("KnockDownStart", false, 3, 0, 0, true);
}

void Player::StartCameraOrbit(const CameraFixData& data, const Math::Vector3& startPos)
{
	const Math::Vector3 _rel = startPos - m_pos;   // GetPos() をやめる
	m_orbitStartAngle = atan2f(_rel.x, _rel.z);
	m_orbitStartRadius = sqrtf(_rel.x * _rel.x + _rel.z * _rel.z);
	m_orbitStartHeight = _rel.y;

	m_orbitData = data;
	m_isCameraOrbit = true;
}
