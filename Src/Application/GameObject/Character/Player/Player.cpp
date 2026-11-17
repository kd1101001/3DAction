#include "Player.h"

#include "AssetManager.h"

#include "../../Camera/TPSCamera/TPSCamera.h"

#include "../../../Action/Attack/Attack.h"

#include "../../../Scene/SceneManager.h"

#include "../../Weapon/Sword/Sword.h"

#include "../../../Editor/MapEditor/MapEditor.h"

#include "../../../GameSystem/SpriteEffect/SpriteEffectManager.h"

#include "../../../main.h"

namespace
{
	ComboInput ToComboInput(PlayerInput::Action act)
	{
		switch (act)
		{
		case PlayerInput::Action::Weak:
			return ComboInput::Weak;

		case PlayerInput::Action::Strong:
			return ComboInput::Strong;

		case PlayerInput::Action::Special:
			return ComboInput::Special;

		default:
			assert(false && "攻撃の種類ではありません");
			return ComboInput::Weak;
		}
	}

	PlayerInput::Action ToAction(ComboInput input)
	{
		switch (input)
		{
		case ComboInput::Weak:
			return PlayerInput::Action::Weak;

		case ComboInput::Strong:
			return PlayerInput::Action::Strong;

		case ComboInput::Special:
			return PlayerInput::Action::Special;

		default:
			assert(false && "コンボの種類ではありません");
			return PlayerInput::Action::Weak;
		}
	}
}

Player::~Player() = default;

void Player::Init()
{
	m_spModel = std::make_shared<KdModelWork>();
	m_spModel->SetModelData(ASSET_MGR.GetFilePath("Player"));

	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation(kIdleAnimInfo);

	ASSET_MGR.LoadJson("PlayerData", m_json);
	// コンボ(技とつながり)
	ASSET_MGR.LoadJson("ComboData", m_comboJson);
	ReloadComboData();

	if (m_json.contains("HP"))
	{
		m_hp = m_json["HP"];
	}

	// 敵から「衝突対象」として検出されるようにする
	m_hitType = KdCollider::Type::TypeBump | KdCollider::Type::TypePlayer | KdCollider::Type::TypePlayerDamage;
	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Player", Math::Vector3::Zero, kBumpRadius, m_hitType);
}

void Player::Update()
{
	m_playerInput.Update();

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
			PlayAnimation(kIdleAnimInfo);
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

	constexpr float kHitEffectAlphaMin = 0.0f;

	if (m_hitEffectAlpha > kHitEffectAlphaMin)
	{
		m_hitEffectAlpha -= _dt * 0.01f;
	}

	if (m_hitEffectAlpha <= kHitEffectAlphaMin)
	{
		m_hitEffectAlpha = kHitEffectAlphaMin;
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
			PlayAnimation(kIdleAnimInfo);
		}
	}

	// 敗北中：ノックダウンのアニメーションをループ
	if (m_isDefeated)
	{
		m_defeatFrame += _dt;

		if (m_upAnimator->IsAnimationEnd())
		{
			PlayAnimation("KnockDownLoop", true, 1);
		}
	}

	// カメラ固定(技の間だけ)
	m_attackCamera.Update(m_pos, m_combo.GetElapsedFrame());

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
		m_dustTimer += _dt;
		if (m_dustTimer > kDustInterval)
		{
			m_dustTimer -= kDustInterval;
			auto GetFloat = []() { return KdRandom::GetFloat(-1, 1); };
			SpriteEffectManager::Instance().Play("RunDust", m_pos, Math::Vector3(GetFloat(), GetFloat(), GetFloat()));
		}
	}
	else
	{
		m_dustTimer = 0.0f;
	}

	// ====================================================
	// 
	// 座標処理
	// 
	// ====================================================
	const float	_speedScale	= m_isEnemyAhead ? kFrontSlowSpeedScale : 1.0f;
	const float _move		= kMoveSpeed * m_moveStartSpeed * _speedScale;

	m_pos += m_mWorld.Forward() * _move * _dt;

	// 重力処理
	m_pos.y -= m_gravity * _dt;

	m_gravity += 0.02f * _dt;

	// プレイヤーの回転方向を更新
	UpdateRotateDir();

	// ===========================================
	// 行列処理
	// ===========================================

	// 回転
	Math::Matrix mRote =
		Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(180.0f)) *
		m_rotYMat;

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
	// 地面との当たり判定
	// ====================================================
	if (m_pos.y <= 0.0f)
	{
		m_pos.y = 0.0f;
		m_gravity = 0.0f;
	}

	// ====================================================
	// 当たり判定：衝突
	// -----
	// 敵の押しのけ
	// 壁の当たり判定
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Radius = kBumpRadius;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Center.y += kBumpRadius;
	sphere.m_type = KdCollider::TypeBump;

	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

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

	// １フレームにどれだけ解決するか
	constexpr float kResolveRatio = 0.5f;

	for (auto&& ret : retBumpObjList)
	{
		// 少しのめり込みは処理しない
		if (ret.m_overlapDistance < 0.01f) continue;

		// 当たった面から押し返す
		m_pos += ret.m_hitNDir * (ret.m_overlapDistance * kResolveRatio);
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
	if (!m_isAttack && !m_isHitSmall && !m_isDefeated)
	{
		// 回転行列（Y軸）
		Math::Matrix camRotYMat;

		if (auto spCamera = m_wpCamera.lock())
		{
			// カメラの回転座標（Y軸）を取得
			camRotYMat = spCamera->GetRotationYMatrix();
		}

		Math::Vector3 _moveInput = m_playerInput.GetMoveDir();

		// 移動中フラグの設定
		m_isMove = _moveInput.LengthSquared() > 0.0f;

		m_moveDir = Math::Vector3::TransformNormal(_moveInput, camRotYMat);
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
	else if (m_isAttack)
	{
		if (auto runSE = m_wpRunSE.lock())
		{
			runSE->Stop();
			m_isRunSE = false;
		}
	}
	else if (m_isMove)
	{
		PlayAnimation("Run", true, 3);

		m_animSpeed = 1.3f;
		m_moveEase.add = 0.02f;
		m_moveEase.mul = 1.05f;

		const float _dt = Application::Instance().GetDeltaTime() * 60;
		m_moveStartSpeed += m_moveEase.add * _dt;
		m_moveStartSpeed *= std::pow(m_moveEase.mul, _dt);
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
	else
	{
		m_animSpeed = kDefaultAnimSpeed;
		PlayAnimation(kIdleAnimInfo);

		m_moveStartSpeed = 0.0f;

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
	if (m_isDefeated) return;

	// コンボ・攻撃判定・攻撃移動を打ち切る
	m_combo.Reset();
	m_spAttack = nullptr;
	m_attackMove.Clear();
	m_isAttack = false;
	m_isHitSmall = false;

	// 技のカメラ固定は戻さずに手放す(この後ムービーがカメラを引き継ぐ)
	m_attackCamera.Detach();

	// 移動を止める
	m_moveDir = Math::Vector3::Zero;
	m_moveStartSpeed = 0.0f;
	m_isMove = false;

	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation(kIdleAnimInfo);

	m_playerInput.IgnoreUntilRelease();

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

	for (int i = 0; i < static_cast<int>(PlayerInput::Action::Count); ++i)
	{
		const PlayerInput::Action _action = static_cast<PlayerInput::Action>(i);

		if (m_playerInput.IsPressed(_action))
		{
			HandleAttackInput(ToComboInput(_action));
			return;
		}
	}
}

void Player::UpdateAttack()
{
	const float _dt = Application::Instance().GetDeltaTime() * 60;

	AttackControl();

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
		m_attackCoolTime.Update(_dt);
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
	if (m_isAttack || m_isHitSmall) return;
	if (!m_attackCoolTime.IsReady()) return;

	const AttackData* _pAttack = m_combo.Start(_input);
	if (!_pAttack) return;

	// 必殺技を始めたら、クールタイムを始める
	if (_input == ComboInput::Special) { m_specialCoolTime = kSpecialCoolFrame; }

	// 新しいコンボの始まり:ヒット数は0から数え直す
	m_hitCount = 0;
	m_hitTimer = 0.0f;

	StartAttack(*_pAttack);
}

void Player::StartAttack(const AttackData& _data)
{
	m_attackMove.Start(_data.moves, m_mWorld.Forward());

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
		AttackCameraController::PlayerPose _pose;
		_pose.pos		 = m_pos;
		_pose.forwardDir = m_mWorld.Forward();
		_pose.rightDir	 = m_mWorld.Right();

		m_attackCamera.Start(_data.camera, _pose);
	}
	else
	{
		m_attackCamera.Release(m_mWorld.Forward());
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
	m_attackCoolTime.Init(kAttackCoolTimeMax);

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
	m_attackCamera.Release(m_mWorld.Forward());

	m_isAttack = false;
	m_attackMove.Clear();
	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation(kIdleAnimInfo);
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

bool Player::IsAttackKeyDown(ComboInput input) const
{
	auto _action = ToAction(input);
	return m_playerInput.IsHeld(_action);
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

	dot = std::clamp(dot, -1.0f, 1.0f);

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

		const float		_dt			= Application::Instance().GetDeltaTime() * 60;
		constexpr float kMaxAngle	= 360.0f;

		if (cross.y >= 0)
		{
			// 外積が上を向いている
			m_angle += angle * _dt;
			if (m_angle > kMaxAngle)
			{
				m_angle -= kMaxAngle;
			}
		}
		else
		{
			// 外積が下を向いている
			m_angle -= angle * _dt;
			if (m_angle < -kMaxAngle)
			{
				m_angle += kMaxAngle;
			}
		}
	}

	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}

void Player::PushOther(const std::shared_ptr<KdGameObject>& _target, KdCollider::CollisionResult& _ret)
{
	_ret.m_hitDir.y = 0;
	_ret.m_hitDir.Normalize();

	constexpr float kResolveRatio = 0.8f;

	// m_hitDirは「相手(敵)から見て、判定を呼んだ側(プレイヤー)がいる方向」のはずなので、
	// 敵を押しのけるには"逆方向"(-m_hitDir)へ敵を動かす
	Math::Vector3 pushDir = -_ret.m_hitDir;

	Math::Vector3 newPos = _target->GetPos() + pushDir * (_ret.m_overlapDistance * kResolveRatio);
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

		if (dist > kFrontCheckDistance) continue;

		toObj.Normalize();

		// 自分の前方方向と、相手への方向がどれだけ近いか(内積)
		float dot = forwardDir.Dot(toObj);

		if (dot > kFrontCheckDotThreshold)
		{
			m_isEnemyAhead = true;
			break;
		}
	}
}

void Player::UpdateAttackMove()
{
	if (!m_isAttack) return;

	// 攻撃移動処理内で移動量を計算
	const Math::Vector3 _moveVec = m_attackMove.Update(m_combo.GetElapsedFrame());

	// 動かない(または移動量がほぼ0)なら、何もしない
	if (_moveVec.LengthSquared() < 0.000001f) return;

	// 壁の手前までに制限してから動かす(高速移動で壁を貫通しないように)
	m_pos += LimitAttackMoveByWall(_moveVec);

	// 斜めに当たったときなど、壁に残ったわずかなめり込みを完全に押し出す
	ResolveWallCollision(1.0f);
}

// ===========================================================================
// 移動する方向へレイを1本飛ばし、壁に当たったら移動量を制限する
// PostUpdateの壁判定は「動いた後の位置」だけを調べるため、1フレームの移動量が大きいと
// 壁を飛び越えたり、壁の向こう側へ押し出されたりする。
// ===========================================================================
Math::Vector3 Player::LimitAttackMoveByWall(const Math::Vector3& moveVec) const
{
	// 水平方向の移動だけを調べる(高さは、重力と地面判定に任せる)
	Math::Vector3 _horizontal = moveVec;
	_horizontal.y = 0.0f;

	const float _length = _horizontal.Length();
	if (_length < 0.0001f) return moveVec;

	const Math::Vector3 _dir = _horizontal / _length;

	// 壁の判定に使っている球の中心の高さから、移動する方向へレイを飛ばす
	const Math::Vector3 _rayStart = m_pos + Math::Vector3(0.0f, kBumpRadius, 0.0f);

	// 球の半径ぶん手前で止めたいので、レイは「移動量 + 半径」まで伸ばす
	const float _range = _length + kBumpRadius;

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
	const float _allowed = std::max(0.0f, _nearest - kBumpRadius);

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
	_sphere.m_sphere.Radius = kBumpRadius;
	_sphere.m_sphere.Center = m_pos;
	_sphere.m_sphere.Center.y += kBumpRadius;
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

void Player::StartDefeat()
{
	m_isDefeated = true;
	m_defeatFrame = 0.0f;

	// 進行中の攻撃・被弾硬直・乱撃を打ち切る
	m_isAttack = false;
	m_isHitSmall = false;
	m_combo.Reset();
	m_attackCamera.Release(m_mWorld.Forward());
	m_spAttack = nullptr;
	m_attackMove.Clear();   // 攻撃による移動も止める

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