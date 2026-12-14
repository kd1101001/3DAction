#include "Player.h"

#include "AssetManager.h"

#include "../../Camera/TPSCamera/TPSCamera.h"

#include "../../../Action/Attack/Attack.h"

#include "../Enemy/EnemyBase.h"

#include "../../../Scene/SceneManager.h"

#include "../../Weapon/Sword/Sword.h"

#include "../../../Editor/MapEditor/MapEditor.h"

#include "../../../GameSystem/SpriteEffect/SpriteEffectManager.h"

#include "../../../main.h"

namespace
{
	ComboInput ToComboInput(PlayerInput::Action action)
	{
		switch (action)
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

// ===========================================================================
// 初期化
// ===========================================================================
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

// ===========================================================================
// 更新
// ===========================================================================
void Player::Update()
{
	m_playerInput.Update();

	// マップエディターを開いている間は動かさない
	if (!MapEditor::Instance().IsExpired()) return;

	if (!m_spModel) return;

	if (m_isTitle)
	{
		if (m_isScriptedWalk)
		{
			UpdateScriptedWalk(Application::Instance().GetDeltaFrame());
		}
		else
		{
			UpdateTitle();
		}
		return;
	}

	const float _dt = Application::Instance().GetDeltaTime() * 60;

	// アニメーション更新・ノードの行列処理
	m_upAnimator->AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
	m_spModel->CalcNodeMatrices();

	UpdateHitEffectAlpha(_dt);

	// 攻撃処理
	UpdateAttack(_dt);

	UpdateHitCount(_dt);
	UpdateSpecialCool(_dt);
	UpdateCombo(_dt);
	UpdateHitSmall();
	UpdateDefeat(_dt);

	// カメラ固定(技の間だけ)
	m_attackCamera.Update(m_pos, m_combo.GetElapsedFrame());

	// 操作
	Control();

	// 攻撃による移動(JSONで設定した移動量・イージング)
	UpdateAttackMove();

	UpdateDust(_dt);

	// 座標・重力・回転・行列
	UpdateTransform(_dt);

	// カメラの追従イージングは、技のデータで指定された技(FollowEase)の間だけ使う。
	// 通常の移動・待機・指定のない技では、カメラは遅れずに追従する
	if (auto _spCamera = m_wpCamera.lock())
	{
		const AttackData* _pAttack = m_combo.GetCurrentAttack();
		const bool _isAttackEase = m_isAttack && _pAttack && _pAttack->isFollowEase;

		_spCamera->SetFollowEase(_isAttackEase, _isAttackEase ? _pAttack->followMaxGap : 0.0f);
	}
}

void Player::UpdateTitle()
{
	// アニメーション速度をデフォルト値へ
	m_animSpeed = kDefaultAnimSpeed;

	// 走るSEを消す
	StopRunSE();

	// ノックダウン以外はアイドル状態へ
	if (!m_isDefeated)
	{
		PlayAnimation(kIdleAnimInfo);
	}

	m_upAnimator->AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
	m_spModel->CalcNodeMatrices();

	// ゲーム中と同じ向きになるよう、同じ式でワールド行列を作る
	m_mWorld = CalcWorldMatrix();
}

void Player::UpdateScriptedWalk(float deltaFrame)
{
	Math::Vector3 _toGoal = m_scriptedWalkGoal - m_pos;
	_toGoal.y = 0.0f;
	const float _dist = _toGoal.Length();

	// 着いたら、待機に戻す
	if (_dist <= kScriptedWalkArriveDist)
	{
		m_isScriptedWalk = false;
		m_moveStartSpeed = 0.0f;
		UpdateTitle();
		return;
	}

	// 目的地のほうを向いて、1フレームぶん進む(行き過ぎない)
	_toGoal /= _dist;
	m_angle = DirectX::XMConvertToDegrees(atan2f(_toGoal.x, _toGoal.z));
	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));

	m_pos += _toGoal * std::min(kScriptedWalkSpeed * deltaFrame, _dist);

	PlayAnimation("Run", true, kRunBlendTime);
	m_animSpeed = kScriptedWalkAnimSpeed;
	if (!m_isRunSE)
	{
		StartRunSE();
	}

	m_upAnimator->AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
	m_spModel->CalcNodeMatrices();

	m_mWorld = CalcWorldMatrix();
}

void Player::UpdateHitEffectAlpha(float dt)
{
	m_hitEffectAlpha = std::max(kHitEffectAlphaMin, m_hitEffectAlpha - dt * kHitEffectFadeSpeed);
}

void Player::UpdateAttack(float dt)
{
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
		m_attackCoolTime.Update(dt);
	}
}

void Player::UpdateHitCount(float dt)
{
	// 連続ヒット数: 最後のヒットから一定時間たったら0に戻す
	if (m_hitTimer <= 0.0f) return;

	m_hitTimer -= dt;
	if (m_hitTimer <= 0.0f)
	{
		m_hitTimer = 0.0f;
		m_hitCount = 0;
	}
}

void Player::UpdateSpecialCool(float dt)
{
	if (m_specialCoolTime <= 0.0f) return;

	m_specialCoolTime = std::max(0.0f, m_specialCoolTime - dt);
}

void Player::UpdateCombo(float dt)
{
	// コンボの進行(次の技へ移るか、終わるか)
	if (!m_combo.IsActive()) return;

	const bool _isHitWindowOver = !m_spAttack || m_spAttack->IsHitWindowOver();

	const ComboController::Result _result =
		m_combo.Update(dt, _isHitWindowOver, m_upAnimator->IsAnimationEnd());

	if (_result.type == ComboController::Result::Type::StartAttack)
	{
		StartAttack(*_result.pAttack);
	}
	else if (_result.type == ComboController::Result::Type::End)
	{
		EndCombo();
	}
}

void Player::UpdateHitSmall()
{
	if (!m_isHitSmall) return;
	if (!m_upAnimator->IsAnimationEnd()) return;

	m_isHitSmall = false;
	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation(kIdleAnimInfo);
}

void Player::UpdateDefeat(float dt)
{
	// 敗北中：ノックダウンのアニメーションをループ
	if (!m_isDefeated) return;

	m_defeatFrame += dt;

	if (m_upAnimator->IsAnimationEnd())
	{
		PlayAnimation("KnockDownLoop", true, kKnockDownLoopBlendTime);
	}
}

void Player::UpdateDust(float dt)
{
	if (m_upAnimator->GetAnimationName() != "Run")
	{
		m_dustTimer = 0.0f;
		return;
	}

	m_dustTimer += dt;
	if (m_dustTimer > kDustInterval)
	{
		m_dustTimer -= kDustInterval;

		const Math::Vector3 _randomDir(KdRandom::GetFloat(-1.0f, 1.0f), KdRandom::GetFloat(-1.0f, 1.0f), KdRandom::GetFloat(-1.0f, 1.0f));
		SpriteEffectManager::Instance().Play("RunDust", m_pos, _randomDir);
	}
}

void Player::UpdateTransform(float dt)
{
	// 座標処理
	const float	_speedScale = m_isEnemyAhead ? kFrontSlowSpeedScale : 1.0f;
	const float _move = kMoveSpeed * m_moveStartSpeed * _speedScale;

	m_pos += m_mWorld.Forward() * _move * dt;

	// 重力処理
	m_pos.y -= m_gravity * dt;

	m_gravity += kGravityAdd * dt;

	// エイムアシストの回転(攻撃中は UpdateRotateDir が回さないので、別に回す)
	UpdateAimTurn(dt);

	// プレイヤーの回転方向を更新
	UpdateRotateDir(dt);

	// 行列処理
	m_mWorld = CalcWorldMatrix();

	if (m_spAttack)
	{
		m_spAttack->SetMatrix(m_mWorld, m_angle);
	}
}

void Player::UpdateRotateDir(float dt)
{
	if (!m_isMove) return;

	if (m_isAttack) return;

	// 今の前方向と、向きたい方向のなす角(度)を、内積から求める
	const Math::Vector3 _forward = m_mWorld.Forward();
	const float _dot = std::clamp(_forward.Dot(m_moveDir), -1.0f, 1.0f);
	float _angle = DirectX::XMConvertToDegrees(std::acos(_dot));

	// 求めた角度が少しでもあるなら
	if (_angle >= kMinTurnAngle)
	{
		// 回転角度の上限を設定
		_angle = std::min(_angle, kMaxTurnStep);

		// 外積：２つのベクトルに対し垂直なベクトルを算出
		const Math::Vector3 _cross = _forward.Cross(m_moveDir);

		if (_cross.y >= 0)
		{
			// 外積が上を向いている
			m_angle += _angle * dt;
			if (m_angle > kFullCircleDeg)
			{
				m_angle -= kFullCircleDeg;
			}
		}
		else
		{
			// 外積が下を向いている
			m_angle -= _angle * dt;
			if (m_angle < -kFullCircleDeg)
			{
				m_angle += kFullCircleDeg;
			}
		}
	}

	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}

Math::Matrix Player::CalcWorldMatrix() const
{
	// 回転 → 座標の順に合成する
	return Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(kModelYawDeg)) *
		m_rotYMat *
		Math::Matrix::CreateTranslation(m_pos);
}

void Player::PostUpdate()
{
	if (m_isTitle)return;
	if (m_spAttack)
	{
		// 攻撃の後更新処理
		m_spAttack->PostUpdate();
	}

	// 地面との当たり判定
	ClampToGround();

	// ====================================================
	// 当たり判定：衝突
	// -----
	// 敵の押しのけ
	// 壁の当たり判定
	// ====================================================
	// 壁は、敵を押しのける前の位置で判定する
	const Math::Vector3 _probePos = m_pos;

	const KdCollider::SphereInfo _sphere = MakeBumpSphere(KdCollider::TypeBump);
	ResolveBumpObjects(_sphere);

	ResolveWallCollision(_probePos, kWallResolveRatio);

	// 前方に敵がいるかどうかを判定する
	CheckEnemyAhead();
}

// ===========================================================================
// 描画
// ===========================================================================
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
		const Math::Color _col = { 1,1,1,m_hitEffectAlpha };
		KdShaderManager::Instance().m_spriteShader.DrawTex(_spTex, 0, 0, nullptr, &_col);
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
	//if (!m_spAttack) return;

	//m_spAttack->DrawDebug();
}

// ===========================================================================
// 被ダメージ
// ===========================================================================
void Player::OnHit(const Math::Vector3& /*hitDir*/, bool /*isLastCombo*/, int /*attackType*/, int dmg)
{
	if (m_hp <= 0) return;

	// 必殺技の間は、ダメージも被弾の演出も受けない
	if (m_isInvincible) return;

	m_hp -= dmg;

	if (auto _spCamera = m_wpCamera.lock())
	{
		_spCamera->TriggerShake();
	}

	// 体力が少ないほど、強い被ダメージ画像を出す
	m_hitEffectAlpha = 1.0f;
	const char* _texName = (m_hp > kLowHpThreshold) ? "DamageEffectTex1" : "DamageEffectTex2";
	m_wpHitEffectTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(_texName));

	if (m_hp <= 0)
	{
		m_hp = 0;
		StartDefeat();
		return;
	}

	if (!m_isAttack && !m_isHitSmall)
	{
		PlayAnimation("Hit", false, kHitBlendTime);
		m_isHitSmall = true;
		m_isMove = false;
	}
}

// ===========================================================================
// 操作
// ===========================================================================
void Player::Control()
{
	if (!m_isAttack && !m_isHitSmall && !m_isDefeated)
	{
		UpdateMoveInput();
	}

	// 被弾硬直・敗北中は、今のアニメーションを維持する(下のelseでIdleに上書きしない)
	if (m_isHitSmall || m_isDefeated)
	{
		m_moveDir = Math::Vector3::Zero;
		m_moveStartSpeed = 0.0f;

		StopRunSE();
	}
	else if (m_isAttack)
	{
		StopRunSE();
	}
	else if (m_isMove)
	{
		UpdateRun();
	}
	else
	{
		UpdateIdle();
	}
}

void Player::UpdateMoveInput()
{
	m_moveDir = CalcInputDir();
	m_isMove = m_moveDir.LengthSquared() > 0.0f;
}

void Player::UpdateRun()
{
	PlayAnimation("Run", true, kRunBlendTime);

	m_animSpeed = kRunAnimSpeed;

	// 走り始めは、だんだん速くなる
	const float _dt = Application::Instance().GetDeltaTime() * 60;
	m_moveStartSpeed += kMoveAccelAdd * _dt;
	m_moveStartSpeed *= std::pow(kMoveAccelMul, _dt);
	m_moveStartSpeed = std::min(m_moveStartSpeed, kMoveSpeedMax);

	if (m_moveStartSpeed > kRunSEStartSpeed && !m_isRunSE)
	{
		StartRunSE();
	}
}

void Player::UpdateIdle()
{
	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation(kIdleAnimInfo);

	m_moveStartSpeed = 0.0f;

	StopRunSE();
}

void Player::StartRunSE()
{
	m_wpRunSE = KdAudioManager::Instance().Play(kRunSEPath, true);
	if (auto _spSE = m_wpRunSE.lock())
	{
		_spSE->SetVolume(kRunSEVolume);
	}
	m_isRunSE = true;
}

void Player::StopRunSE()
{
	if (auto _spSE = m_wpRunSE.lock())
	{
		_spSE->Stop();
		m_isRunSE = false;
	}
}

void Player::ResetMove()
{
	m_moveDir = Math::Vector3::Zero;
	m_moveStartSpeed = 0.0f;
	m_isMove = false;
}

void Player::SetParam(const Math::Vector3& pos, float angle, bool isTitle)
{
	m_pos = pos;
	m_angle = angle;
	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(angle));
	m_mWorld = m_rotYMat * Math::Matrix::CreateTranslation(m_pos);
	m_isTitle = isTitle;
}

void Player::WarpTo(const Math::Vector3& pos, const Math::Vector3& lookPos)
{
	m_pos.x = pos.x;
	m_pos.z = pos.z;
	m_gravity = 0.0f;

	Math::Vector3 _toLook = lookPos - m_pos;
	_toLook.y = 0.0f;
	if (_toLook.LengthSquared() > 0.0f)
	{
		m_angle = DirectX::XMConvertToDegrees(atan2f(_toLook.x, _toLook.z));
	}
	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
	m_mWorld = CalcWorldMatrix();
}

void Player::StartScriptedWalk(const Math::Vector3& goal)
{
	m_isScriptedWalk = true;
	m_scriptedWalkGoal = goal;
}

void Player::StopForEvent()
{
	if (m_isDefeated) return;

	m_isScriptedWalk = false;

	// コンボ・攻撃判定・攻撃移動を打ち切る
	m_combo.Reset();
	m_spAttack = nullptr;
	m_attackMove.Clear();
	m_isAttack = false;
	m_isHitSmall = false;
	m_isAimTurn = false;
	m_isInvincible = false;

	// 技のカメラ固定は戻さずに手放す(この後ムービーがカメラを引き継ぐ)
	m_attackCamera.Detach();

	// 移動を止める
	ResetMove();

	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation(kIdleAnimInfo);

	m_playerInput.IgnoreUntilRelease();

	StopRunSE();
}

// ===========================================================================
// 取得
// ===========================================================================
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
	return m_spAttack != nullptr;
}

float Player::GetKnockBackSpeed() const
{
	const AttackData* _pAttack = m_combo.GetCurrentAttack();

	return _pAttack ? _pAttack->knockBackSpeed : kDefaultKnockBackSpeed;
}

bool Player::CanAttackInput(ComboInput input) const
{
	if (m_isAttackLock || m_isDefeated || m_isTitle || !m_spComboData) return false;

	if (input == ComboInput::Special && m_specialCoolTime > 0.0f) return false;

	// コンボ中は今のノード、そうでなければ最初のノードから、次につながるか
	const ComboNode* _pNode = m_combo.IsActive()
		? m_combo.GetCurrentNode()
		: m_spComboData->GetNode(ComboData::kStartNode);

	return _pNode && _pNode->next[static_cast<int>(input)] >= 0;
}

bool Player::IsAttackKeyDown(ComboInput input) const
{
	return m_playerInput.IsHeld(ToAction(input));
}

// ===========================================================================
// コンボデータ
// ===========================================================================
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

// ===========================================================================
// 攻撃
// ===========================================================================
void Player::AttackControl()
{
	if (m_isAttackLock) return;
	if (m_isDefeated) return;

	for (int n = 0; n < static_cast<int>(PlayerInput::Action::Count); ++n)
	{
		const PlayerInput::Action _action = static_cast<PlayerInput::Action>(n);

		if (m_playerInput.IsPressed(_action))
		{
			HandleAttackInput(ToComboInput(_action));
			return;
		}
	}
}

void Player::HandleAttackInput(ComboInput input)
{
	// 必殺技はクールタイム中は出せない
	if (input == ComboInput::Special && m_specialCoolTime > 0.0f) return;

	// ---- コンボ中：先行入力として覚える ----
	if (m_combo.IsActive())
	{
		m_combo.PushInput(input);
		return;
	}

	// ---- 新規にコンボを始める ----
	if (m_isAttack || m_isHitSmall) return;
	if (!m_attackCoolTime.IsReady()) return;

	const AttackData* _pAttack = m_combo.Start(input);
	if (!_pAttack) return;

	// 必殺技を始めたら、クールタイムを始める。コンボが終わるまで、攻撃を受けない
	if (input == ComboInput::Special)
	{
		m_specialCoolTime = kSpecialCoolFrame;
		m_isInvincible = true;
	}

	// 新しいコンボの始まり:ヒット数は0から数え直す
	m_hitCount = 0;
	m_hitTimer = 0.0f;

	StartAttack(*_pAttack);
}

void Player::StartAttack(const AttackData& data)
{
	// 前の技の回転が残っていても、いったんやめる
	m_isAimTurn = false;

	// アシストする技だけ、敵のほうへ向きを回し始める。しない技は、今の前方へ
	const Math::Vector3 _attackDir = data.isAimAssist ? ApplyAimAssist() : m_mWorld.Forward();

	m_attackMove.Start(data.moves, _attackDir);

	m_attackType = static_cast<int>(data.type);

	m_spAttack = std::make_shared<Attack>();
	ConfigureAttack(*m_spAttack, data);

	StartAttackCamera(data);

	// クールタイムをセットする
	m_attackCoolTime.Init(kAttackCoolTimeMax);

	// 攻撃の設定
	m_isAttack = true;
	m_moveStartSpeed = 0.0f;

	m_animSpeed = data.animSpeed;

	// 攻撃アニメーションの再生(同じ技が続いても、毎回最初から)
	PlayAnimation(data.anim, false, data.blendTime, data.startFrame, 0, true);
}

void Player::ConfigureAttack(Attack& attack, const AttackData& data)
{
	attack.Init();
	attack.SetType(data.type);
	attack.SetPlayerPos(m_pos);
	attack.SetMatrix(m_mWorld, m_angle);
	attack.SetAttackCnt(0, 0, data.damage);
	attack.SetKnockdown(data.isKnockdown);
	attack.SetEnableCnt(std::lround(data.enableCnt));
	attack.SetHitStartFrame(data.hitStartFrame);
	attack.SetHitFrame(data.hitFrame);

	// 複数回ヒットする技は、ヒット区間を設定する
	if (!data.hitWindows.empty())
	{
		attack.SetHitWindows(data.hitWindows);
	}

	attack.SetSEStartFrame(data.seName, data.seStartFrame, data.seNum);
	attack.SetAttackPath(data.anim);
	attack.SetBoxSize(data.boxSize);
	if (data.isEarlyBox) attack.SetEarlyBoxSize(data.earlyBoxSize);

	if (data.isSlashEffect)
	{
		attack.SetSlashEffect(data.slash);
	}

	// 技ごとのエフェクト(フレーム指定・ヒット時)。ヒット時の指定が無い技には、既定のヒットエフェクトが出る
	attack.SetFx(data.fx);

	// 敵に当たるたびにヒット数を増やす
	attack.SetOnHit([this]() { AddHitCount(); });

	// ヒット演出(ヒットストップ・ブラー・色収差・揺れ)
	if (data.isHitEffect)
	{
		attack.SetHitEffect(data.hit);
	}

	if (auto _spSword = m_wpSword.lock())
	{
		attack.SetSword(_spSword);
		attack.SetSwordPos(_spSword->GetTipPos());

		// 剣の軌跡の色(技ごと)
		_spSword->SetTrailColor(data.trailTip, data.trailBase);
	}

	if (auto _spCamera = m_wpCamera.lock())
	{
		attack.SetCamera(_spCamera);
	}
}

void Player::StartAttackCamera(const AttackData& data)
{
	// カメラ固定(その技の間だけ)。カメラ指定が無い技へ移ったら、戻し始める
	if (!data.isCamera)
	{
		m_attackCamera.Release(m_mWorld.Forward());
		return;
	}

	AttackCameraController::PlayerPose _pose;
	_pose.pos = m_pos;
	_pose.forwardDir = m_mWorld.Forward();
	_pose.rightDir = m_mWorld.Right();

	m_attackCamera.Start(data.camera, _pose);
}

void Player::EndCombo()
{
	m_combo.Reset();
	m_attackCamera.Release(m_mWorld.Forward());

	m_isInvincible = false;
	m_isAttack = false;
	m_isAimTurn = false;
	m_attackMove.Clear();
	m_animSpeed = kDefaultAnimSpeed;
	PlayAnimation(kIdleAnimInfo);
}

void Player::AddHitCount()
{
	++m_hitCount;
	m_hitTimer = kHitKeepFrame;
}

void Player::UpdateAttackMove()
{
	if (!m_isAttack) return;

	// 攻撃移動処理内で移動量を計算
	const Math::Vector3 _moveVec = m_attackMove.Update(m_combo.GetElapsedFrame());

	// 動かない(または移動量がほぼ0)なら、何もしない
	if (_moveVec.LengthSquared() < kMinAttackMoveSq) return;

	// 壁の手前までに制限してから動かす(高速移動で壁を貫通しないように)
	m_pos += LimitAttackMoveByWall(_moveVec);

	// 斜めに当たったときなど、壁に残ったわずかなめり込みを完全に押し出す
	ResolveWallCollision(kAttackMoveWallRatio);
}

void Player::StartDefeat()
{
	m_isDefeated = true;
	m_defeatFrame = 0.0f;

	// 進行中の攻撃・被弾硬直・乱撃を打ち切る
	m_isInvincible = false;
	m_isAttack = false;
	m_isHitSmall = false;
	m_isAimTurn = false;
	m_combo.Reset();
	m_attackCamera.Release(m_mWorld.Forward());
	m_spAttack = nullptr;
	m_attackMove.Clear();   // 攻撃による移動も止める

	// 移動も止める
	ResetMove();
	m_animSpeed = kDefaultAnimSpeed;

	if (m_pCollider)
	{
		m_pCollider->SetEnableAll(false);   // 倒れた後は、敵の攻撃を受けない
	}

	StopRunSE();

	// 跪くまでのアニメーション
	PlayAnimation("KnockDownStart", false, kKnockDownStartBlendTime, 0, 0, true);
}

Math::Vector3 Player::CalcInputDir()
{
	const Math::Vector3 _moveInput = m_playerInput.GetMoveDir();
	if (_moveInput.LengthSquared() <= 0.0f) return Math::Vector3::Zero;

	Math::Matrix _camRotYMat = Math::Matrix::Identity;
	if (auto _spCamera = m_wpCamera.lock())
	{
		_camRotYMat = _spCamera->GetRotationYMatrix();
	}

	Math::Vector3 _dir = Math::Vector3::TransformNormal(_moveInput, _camRotYMat);
	_dir.y = 0.0f;
	_dir.Normalize();
	return _dir;
}

Math::Vector3 Player::ApplyAimAssist()
{
	// 前の技の回転が残っていても、いったんやめる
	m_isAimTurn = false;

	// 向きたい方向: スティックを倒していればその方向、倒していなければ今の前方
	Math::Vector3 _wishDir = CalcInputDir();
	if (_wishDir.LengthSquared() <= 0.0f)
	{
		_wishDir = m_mWorld.Forward();
		_wishDir.y = 0.0f;
		_wishDir.Normalize();
	}

	// 角度の範囲を、内積のしきい値に直しておく
	const float _minDot = std::cos(DirectX::XMConvertToRadians(kAimAssistHalfAngleDeg));

	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	bool _isFound = false;
	float _bestScore = FLT_MAX;
	Math::Vector3 _bestDir = Math::Vector3::Zero;

	for (auto& wpObj : m_nearByBumpCache)
	{
		const std::shared_ptr<KdGameObject> _spObj = wpObj.lock();
		if (!_spObj) continue;
		if (!dynamic_cast<EnemyBase*>(_spObj.get())) continue;

		Math::Vector3 _toEnemy = _spObj->GetPos() - m_pos;
		_toEnemy.y = 0.0f;

		const float _dist = _toEnemy.Length();
		if (_dist < kAimAssistMinDist || _dist > kAimAssistRange) continue;

		const Math::Vector3 _dir = _toEnemy / _dist;

		// 向きたい方向から離れすぎた敵は対象にしない(操作を奪わないため)
		const float _dot = _wishDir.Dot(_dir);
		if (_dot < _minDot) continue;

		// 小さいほど良い: 向きたい方向とのずれ + 距離
		const float _score = (1.0f - _dot) * kAimAngleWeight
			+ (_dist / kAimAssistRange) * kAimDistWeight;

		if (_score < _bestScore)
		{
			_bestScore = _score;
			_bestDir = _dir;
			_isFound = true;
		}
	}

	// 対象がいなければ、向きは変えず、今の前方へ踏み込む
	if (!_isFound) return m_mWorld.Forward();

	// その敵のほうへ、少しずつ向く
	m_aimTargetAngle = DirectX::XMConvertToDegrees(atan2f(_bestDir.x, _bestDir.z));
	m_isAimTurn = true;

	return _bestDir;
}

void Player::UpdateAimTurn(float dt)
{
	if (!m_isAimTurn) return;

	// 目標との角度の差を、-180〜180度の最短の差にそろえる
	float _diff = std::fmod(m_aimTargetAngle - m_angle, kFullCircleDeg);
	if (_diff > kHalfCircleDeg)
	{
		_diff -= kFullCircleDeg;
	}
	else if (_diff < -kHalfCircleDeg)
	{
		_diff += kFullCircleDeg;
	}

	const float _step = kAimTurnSpeed * dt;

	if (std::abs(_diff) <= _step)
	{
		// 届いたので、ぴったり合わせて終わる
		m_angle = m_aimTargetAngle;
		m_isAimTurn = false;
	}
	else
	{
		m_angle += (_diff > 0.0f) ? _step : -_step;
	}

	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}

// ===========================================================================
// 当たり判定
// ===========================================================================
void Player::ClampToGround()
{
	if (m_pos.y > 0.0f) return;

	m_pos.y = 0.0f;
	m_gravity = 0.0f;
}

KdCollider::SphereInfo Player::MakeBumpSphere(UINT type) const
{
	// 球の中心は、足元から半径ぶん上
	return KdCollider::SphereInfo(type, m_pos + Math::Vector3(0.0f, kBumpRadius, 0.0f), kBumpRadius);
}

void Player::ResolveBumpObjects(const KdCollider::SphereInfo& sphere)
{
	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	for (auto& wpObj : m_nearByBumpCache)
	{
		const std::shared_ptr<KdGameObject> _spObj = wpObj.lock();
		if (!_spObj) continue;
		if (_spObj.get() == this) continue;

		std::list<KdCollider::CollisionResult> _retList;
		if (!_spObj->Intersects(sphere, &_retList)) continue;

		const bool _isPush = _spObj->IsPush();

		for (auto& ret : _retList)
		{
			if (ret.m_overlapDistance < kMinOverlap) continue;

			if (_isPush)
			{
				// 自分(プレイヤー)ではなく、相手(敵)を押しのける
				PushOther(_spObj, ret);
			}
			else
			{
				// 押しのけられない相手は、逆にプレイヤーが押し出される
				PushBySolid(ret);
			}
		}
	}
}

void Player::PushBySolid(KdCollider::CollisionResult& ret)
{
	ret.m_hitDir.y = 0;
	ret.m_hitDir.Normalize();

	// m_hitDirは「相手から見て、プレイヤーがいる方向」なので、+方向へ動けば離れる
	m_pos += ret.m_hitDir * (ret.m_overlapDistance * kSolidPushRatio);
}

void Player::PushOther(const std::shared_ptr<KdGameObject>& spTarget, KdCollider::CollisionResult& ret)
{
	ret.m_hitDir.y = 0;
	ret.m_hitDir.Normalize();

	// m_hitDirは「相手(敵)から見て、判定を呼んだ側(プレイヤー)がいる方向」のはずなので、
	// 敵を押しのけるには"逆方向"(-m_hitDir)へ敵を動かす
	const Math::Vector3 _pushDir = -ret.m_hitDir;

	const Math::Vector3 _newPos = spTarget->GetPos() + _pushDir * (ret.m_overlapDistance * kEnemyPushRatio);

	// 敵は、動かしたあとに壁へ押し戻す(止まっている敵が壁にめり込まないように)
	if (const auto _spEnemy = std::dynamic_pointer_cast<EnemyBase>(spTarget))
	{
		_spEnemy->PushTo(_newPos);
		return;
	}

	spTarget->SetPos(_newPos);
}

// ===========================================================================
// 壁(マップオブジェクト)へのめり込みを押し出す
// 押し出す割合は引数で決める
// ===========================================================================
void Player::ResolveWallCollision(const Math::Vector3& probePos, float resolveRatio)
{
	// probePos(足元の座標)で壁を判定し、押し出された分だけ、今の座標を動かす
	Math::Vector3 _resolvedPos = probePos;
	MapEditor::Instance().ResolveWall(_resolvedPos, kBumpRadius, resolveRatio);

	m_pos += _resolvedPos - probePos;
}

void Player::ResolveWallCollision(float resolveRatio)
{
	ResolveWallCollision(m_pos, resolveRatio);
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
	if (_length < kMinWallRayLength) return moveVec;

	const Math::Vector3 _dir = _horizontal / _length;

	// 壁の判定に使っている球の中心の高さから、移動する方向へレイを飛ばす
	const Math::Vector3 _rayStart = m_pos + Math::Vector3(0.0f, kBumpRadius, 0.0f);

	// 球の半径ぶん手前で止めたいので、レイは「移動量 + 半径」まで伸ばす
	const float _range = _length + kBumpRadius;

	// レイの情報を作る(タイプ・レイの始点・方向・長さ)
	const KdCollider::RayInfo _ray(KdCollider::TypeBumpObject, _rayStart, _dir, _range);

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

void Player::CheckEnemyAhead()
{
	m_isEnemyAhead = false;

	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	Math::Vector3 _forwardDir = m_mWorld.Forward();
	_forwardDir.Normalize();

	for (auto& wpObj : m_nearByBumpCache)
	{
		const std::shared_ptr<KdGameObject> _spObj = wpObj.lock();
		if (!_spObj) continue;
		if (_spObj.get() == this) continue;

		Math::Vector3 _toObj = _spObj->GetPos() - m_pos;

		if (_toObj.Length() > kFrontCheckDistance) continue;

		_toObj.Normalize();

		// 自分の前方方向と、相手への方向がどれだけ近いか(内積)
		if (_forwardDir.Dot(_toObj) > kFrontCheckDotThreshold)
		{
			m_isEnemyAhead = true;
			break;
		}
	}
}
