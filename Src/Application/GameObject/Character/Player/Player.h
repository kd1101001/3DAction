#pragma once

// -----------------------------------------------------------------------------
// ここで include しているのは、「継承元」と「値で持つメンバ」の型だけ
// (値で持つ型は、前方宣言では置けない)。ポインタ・参照で使うだけの型は前方宣言にしている
// -----------------------------------------------------------------------------
#include "../../../../Framework/GameObject/AnimationObject/AnimationObject.h"

#include "../../../GameSystem/CoolTimer/CoolTimer.h"
#include "../../../Action/Combo/ComboController.h"

#include "PlayerInput/PlayerInput.h"
#include "AttackCameraController/AttackCameraController.h"
#include "AttackMoveController/AttackMoveController.h"

class TPSCamera;
class Attack;
class Sword;

class Player : public AnimationObject
{
public:
	Player() {}
	~Player()							override;

	void Init()							override;
	void Update()						override;
	void PostUpdate()					override;
	void DrawLit()						override;
	void DrawSprite()					override;
	void GenerateDepthMapFromLight()	override;
	void DrawDebug()					override;
	void OnHit(const Math::Vector3& /*hitDir*/, bool /*isLastCombo*/, int /*attackType*/, int dmg) override;

	void Control();

	void SetSword(const std::shared_ptr<Sword>& spSword)
	{
		m_wpSword = spSword;
	}

	void SetCamera(const std::shared_ptr<TPSCamera>& spCamera)
	{
		m_wpCamera = spCamera;
		m_attackCamera.SetCamera(spCamera);
	}

	void SetParam(const Math::Vector3& pos, float angle, bool isTitle);

	void SetIsTitle(bool isTitle) { m_isTitle = isTitle; }

	// ムービーなどで、攻撃・走りを完全に止めて待機に戻す
	void StopForEvent();

	// ムービー用: 指定の位置へ移し、lookPos のほうを向かせる(高さは変えない)
	void WarpTo(const Math::Vector3& pos, const Math::Vector3& lookPos);
	// ムービー用: 操作なしで goal まで走らせる(SetIsTitle(true) の間も動く)
	void StartScriptedWalk(const Math::Vector3& goal);
	// 走らせている最中か(着いたら false)
	bool IsScriptedWalking() const { return m_isScriptedWalk; }
	// 攻撃の入力だけを止める(走りなどの移動はできる)。出ている技は最後まで出る
	void SetAttackLock(bool isLock) { m_isAttackLock = isLock; }

	// 前方方向の取得
	Math::Vector3 GetForwardDir()const { return m_mWorld.Forward(); }

	// 攻撃のタイプ
	int GetAttackType()const;

	// 攻撃の回数（コンボ数）
	int GetAttackCnt()const { return std::max(0, m_combo.GetStepCount() - 1); }

	// 最後の攻撃か
	bool GetLastCombo()const;

	// 攻撃が生成されているか
	bool GetAttack()const;

	int GetHP()const { return m_hp; }

	// コンボデータ(技とつながり)のJSON。調整ウィンドウから直接編集する
	nlohmann::json& WorkComboJson() { return m_comboJson; }

	// m_comboJson の「技のパラメータ」だけをコンボデータへ反映する(コンボ中でも安全)
	void ReloadComboAttacks();

	// m_comboJson 全体(技とつながり)を読み直す。失敗したら今のデータを使い続ける
	bool ReloadComboData();

	// 現在の攻撃(段)のノックバック速度(敵がノックバックを始めるときに参照する)
	float GetKnockBackSpeed() const;

	// HPが0になり、敗北の状態か
	bool IsDefeated() const { return m_isDefeated; }
	// 敗北の演出が進み、リザルトを出してよいか
	bool IsDefeatFinished() const { return m_isDefeated && m_defeatFrame >= kDefeatResultFrame; }

	// 連続ヒット数(一定時間当てないと0に戻る)
	int GetHitCount() const { return m_hitCount; }

	// 攻撃ボタンの案内用
	//   今そのボタンを押すと、次の技へつながるか(コンボ中は今のノード、それ以外はStartノードから)
	bool CanAttackInput(ComboInput input) const;
	//   今そのボタンを押しているか
	bool IsAttackKeyDown(ComboInput input) const;

	// 必殺技のクールタイムの残りの割合(1=使った直後 0=使える)
	float GetSpecialCoolRate() const { return m_specialCoolTime / kSpecialCoolFrame; }

	// 技でカメラが固定されている間(必殺技の演出中。戻っている間も含む)
	bool IsCameraFixed() const { return m_attackCamera.IsCameraFixed(); }

	bool IsEnemyFade() const { return m_attackCamera.IsEnemyFade(); }

	// 必殺技(Fキー)の間は、敵の攻撃を受けない
	bool IsInvincible() const { return m_isInvincible; }

private:

	// ===========================================================================
	// 定数
	// ===========================================================================

	// --- 当たり判定 ---
	static constexpr float kBumpRadius = 0.7f;				// 敵・壁との当たり判定の半径
	static constexpr float kMinOverlap = 0.01f;				// これより浅いめり込みは処理しない
	static constexpr float kSolidPushRatio = 0.5f;			// 押しのけられない相手から、1フレームで離れる割合
	static constexpr float kEnemyPushRatio = 0.8f;			// 敵を、1フレームで押しのける割合
	static constexpr float kWallResolveRatio = 0.5f;		// 壁から、1フレームで押し返される割合(PostUpdate)
	static constexpr float kAttackMoveWallRatio = 1.0f;		// 攻撃移動のあと、壁から完全に押し出す割合
	static constexpr float kMinAttackMoveSq = 0.000001f;	// これより小さい攻撃移動は、動かさない(2乗の長さ)
	static constexpr float kMinWallRayLength = 0.0001f;		// これより短い移動は、壁の判定をしない

	// --- 前方に敵がいるときの速度倍率・判定条件 ---
	static constexpr float kFrontCheckDistance = 2.0f;		// この距離以内にいるかを調べる
	static constexpr float kFrontCheckDotThreshold = 0.7f;	// 前方判定の内積しきい値(1.0が真正面)
	static constexpr float kFrontSlowSpeedScale = 0.6f;		// 前方に敵がいるときの速度倍率

	// --- 移動・回転 ---
	static constexpr float kMoveSpeed = 0.2f;				// 移動速度
	static constexpr float kMoveAccelAdd = 0.02f;			// 走り始めの加速(足す量/フレーム)
	static constexpr float kMoveAccelMul = 1.05f;			// 走り始めの加速(掛ける倍率/フレーム)
	static constexpr float kMoveSpeedMax = 1.0f;			// 走り始めの速度の上限
	static constexpr float kGravityAdd = 0.02f;				// 重力の加速(フレーム)
	static constexpr float kModelYawDeg = 180.0f;			// モデルの向きの補正(度)
	static constexpr float kMinTurnAngle = 0.1f;			// これ以上ずれているときだけ回す(度)
	static constexpr float kMaxTurnStep = 8.0f;				// 1フレームで回る角度の上限(度)
	static constexpr float kFullCircleDeg = 360.0f;			// 角度を巻き戻す境目(度)

	// --- アニメーション ---
	static constexpr float kDefaultAnimSpeed = 1.0f;		// アニメーション速度の既定値(JSONに設定が無い場合に使う)
	static constexpr float kRunAnimSpeed = 1.4f;			// 走るアニメーションの速度
	static constexpr float kRunBlendTime = 3.0f;
	static constexpr float kHitBlendTime = 1.0f;
	static constexpr float kKnockDownStartBlendTime = 3.0f;
	static constexpr float kKnockDownLoopBlendTime = 1.0f;
	AnimationInfo kIdleAnimInfo = { "Idle", true, 5.0f, 0.0f, 0.0f };

	// --- 走るSE・土埃 ---
	static constexpr const char* kRunSEPath = "Asset/Sound/SE/Character/RunSE.wav";
	static constexpr float kRunSEVolume = 0.08f;
	static constexpr float kRunSEStartSpeed = 0.3f;			// 走り始めの速度がこれを超えたらSEを鳴らす
	static constexpr float kDustInterval = 10.0f;			// 土埃を出す間隔(フレーム)
	static constexpr float kScriptedWalkArriveDist = 0.1f;	// ムービーの走りで、着いたとみなす距離
	static constexpr float kScriptedWalkSpeed = 0.1f;		// ムービーの走りの移動速度(通常は kMoveSpeed)
	static constexpr float kScriptedWalkAnimSpeed = 0.8f;	// ムービーの走りのアニメーション速度(通常は kRunAnimSpeed)

	// --- 攻撃・ダメージ ---
	static constexpr int   kAttackCoolTimeMax = 80;			// クールタイム最大値
	static constexpr float kDefaultKnockBackSpeed = 0.2f;	// JSONに設定が無い場合のノックバック速度
	static constexpr float kSpecialCoolFrame = 600.0f;		// 必殺技のクールタイム(60fpsで10秒)
	static constexpr float kHitKeepFrame = 150.0f;			// 最後のヒットから、ヒット数を保つフレーム数(60fpsで2.5秒)
	static constexpr float kDefeatResultFrame = 150.0f;		// 敗北してからリザルトを出すまでのフレーム数
	static constexpr float kHitEffectAlphaMin = 0.0f;		// 被ダメージ画像の、最小の透明度
	static constexpr float kHitEffectFadeSpeed = 0.01f;		// 被ダメージ画像が消える速さ(フレーム)
	static constexpr int   kLowHpThreshold = 30;			// これ以下のHPでは、強い被ダメージ画像を出す

	// --- エイムアシスト(攻撃の開始時に、近くの敵のほうへ向きを直す) ---
	static constexpr float kAimAssistRange = 7.0f;			// この距離以内の敵を対象にする
	static constexpr float kAimAssistHalfAngleDeg = 60.0f;	// 向きたい方向から、左右にこの角度までの敵を対象にする(度)
	static constexpr float kAimAssistMinDist = 0.01f;		// これより近い敵は、向きが決まらないので対象外
	static constexpr float kAimAngleWeight = 2.0f;			// 選ぶときの重み: 向きたい方向とのずれ
	static constexpr float kAimDistWeight = 1.0f;			// 選ぶときの重み: 距離
	static constexpr float kAimTurnSpeed = 20.0f;			// エイムアシストで、1フレームに回る角度の上限(度)
	static constexpr float kHalfCircleDeg = 180.0f;			// 半周(度)。最短の回り方を決めるときに使う

	// ===========================================================================
	// 更新(Updateの各段階)
	// ===========================================================================
	void UpdateTitle();						// タイトル画面での更新
	void UpdateScriptedWalk(float deltaFrame);	// ムービー用の走りの更新
	void UpdateHitEffectAlpha(float dt);	// 被ダメージ画像を薄くする
	void UpdateAttack(float dt);
	void UpdateHitCount(float dt);			// 連続ヒット数の時間切れ
	void UpdateSpecialCool(float dt);		// 必殺技のクールタイム
	void UpdateCombo(float dt);				// コンボの進行(次の技へ移るか、終わるか)
	void UpdateHitSmall();					// 被弾硬直の終了
	void UpdateDefeat(float dt);			// 敗北中の更新
	void UpdateDust(float dt);				// 走っている間の土埃
	void UpdateTransform(float dt);			// 座標・重力・回転・行列
	void UpdateRotateDir(float dt);

	// モデルの向き・座標から、ワールド行列を作る
	Math::Matrix CalcWorldMatrix() const;

	// ===========================================================================
	// 操作(Control)
	// ===========================================================================
	void UpdateMoveInput();					// 入力から、移動方向を決める
	void UpdateRun();						// 走っている間
	void UpdateIdle();						// 止まっている間
	void StartRunSE();
	void StopRunSE();
	void ResetMove();						// 移動を止める

	// ===========================================================================
	// 攻撃
	// ===========================================================================
	void AttackControl();

	// 入力(弱・強・必殺)を受けて、コンボを始める/先行入力を覚える
	void HandleAttackInput(ComboInput input);
	// 技を1つ始める(Attackの生成とアニメーション再生)
	void StartAttack(const AttackData& data);
	// 生成したAttackへ、技のデータを設定する
	void ConfigureAttack(Attack& attack, const AttackData& data);
	// 技のカメラ固定を始める(指定が無い技なら、戻し始める)
	void StartAttackCamera(const AttackData& data);
	// コンボを終えてIdleへ戻る
	void EndCombo();
	// 連続ヒット数
	void AddHitCount();
	// 攻撃による移動を反映する(壁判定込み)
	void UpdateAttackMove();

	void StartDefeat();

	// スティック入力を、カメラ基準の移動方向(長さ1)にして返す。倒していなければゼロ
	Math::Vector3 CalcInputDir();
	// 攻撃の開始時に、向きたい方向に近い敵を選ぶ。踏み込みに使う方向を返す(敵がいなければ今の前方)
	Math::Vector3 ApplyAimAssist();
	// 選んだ敵のほうへ、少しずつ向きを回す
	void UpdateAimTurn(float dt);

	// ===========================================================================
	// 当たり判定
	// ===========================================================================
	void ClampToGround();

	// 今の座標から、壁・敵との当たり判定用の球を作る
	KdCollider::SphereInfo MakeBumpSphere(UINT type) const;

	// 周囲の敵・衝突対象との重なりを解決する
	void ResolveBumpObjects(const KdCollider::SphereInfo& sphere);
	// 押しのけられない相手から、プレイヤーが離れる
	void PushBySolid(KdCollider::CollisionResult& ret);
	// 相手(敵)を押しのける
	void PushOther(const std::shared_ptr<KdGameObject>& spTarget, KdCollider::CollisionResult& ret);

	// 壁(マップオブジェクト)へのめり込みを押し出す
	//   probePos     : 壁を判定する足元の座標(PostUpdateでは、敵を押しのける前の位置を使う)
	//   resolveRatio : 1回でどれだけ解決するか(1.0で完全に押し出す)
	void ResolveWallCollision(const Math::Vector3& probePos, float resolveRatio);
	// 今の座標で、壁へのめり込みを押し出す
	void ResolveWallCollision(float resolveRatio);

	// 1フレームの移動量を、壁の手前までに制限する(高速移動で壁を貫通しないように)
	Math::Vector3 LimitAttackMoveByWall(const Math::Vector3& moveVec) const;

	// 前方に敵がいるか判定する
	void CheckEnemyAhead();

	// ===========================================================================
	// メンバ変数
	// ===========================================================================

	// --- 攻撃 ---
	std::shared_ptr<Attack> m_spAttack = nullptr;
	std::weak_ptr<Sword> m_wpSword;
	int m_attackType = 0;
	bool m_isAttack = false;				// 攻撃しているかどうか
	bool m_isAttackLock = false;			// 攻撃の入力を受け付けないか
	CoolTimer m_attackCoolTime{};

	// コンボのデータ(技とつながり)と、その進行
	nlohmann::json                m_comboJson = {};
	std::shared_ptr<ComboData>    m_spComboData = nullptr;
	ComboController               m_combo;

	int   m_hitCount = 0;					// 連続ヒット数
	float m_hitTimer = 0.0f;				// 残りフレーム。0になるとヒット数を0に戻す
	float m_specialCoolTime = 0.0f;			// 必殺技の残りクールタイム(フレーム)

	// --- 移動 ---
	Math::Vector3 m_moveDir = {};			// 方向ベクトル
	Math::Vector3 m_pos = {};				// 座標
	Math::Matrix m_rotYMat = Math::Matrix::Identity;	// 回転(Y)行列
	float m_angle = 0.0f;					// 回転角度
	float m_gravity = 0.0f;
	bool m_isMove = false;					// 移動中かどうか
	float m_moveStartSpeed = 0.0f;			// 移動開始時の速度
	bool m_isEnemyAhead = false;			// 今フレーム、前方に敵がいるかどうか
	float m_dustTimer = 0.0f;				// 土埃発生タイマー
	bool  m_isAimTurn = false;				// エイムアシストで、向きを回している最中か
	float m_aimTargetAngle = 0.0f;			// 回す先の角度(度)

	// --- 状態 ---
	nlohmann::json m_json = {};
	bool m_isTitle = false;
	bool m_isScriptedWalk = false;			// ムービーで、目的地へ走っている最中か
	Math::Vector3 m_scriptedWalkGoal = {};	// その目的地
	int  m_hp = 0;
	bool m_isHitSmall = false;
	bool m_isInvincible = false;			// 必殺技(Fキーで始めたコンボ)の間、攻撃を受けないか
	bool  m_isDefeated = false;				// HPが0になり、敗北の演出中
	float m_defeatFrame = 0.0f;				// 敗北してからの経過フレーム

	// --- 表示・音 ---
	std::weak_ptr<KdTexture> m_wpHitEffectTex = {};
	float m_hitEffectAlpha = 1.0f;
	std::weak_ptr<KdSoundInstance> m_wpRunSE = {};
	bool m_isRunSE = false;

	// --- その他 ---
	std::vector<std::weak_ptr<KdGameObject>> m_nearByBumpCache = {};	// 周囲のBumpオブジェクト検索結果の使い回し用バッファ
	std::weak_ptr<TPSCamera> m_wpCamera;

	PlayerInput m_playerInput;
	AttackCameraController m_attackCamera;
	AttackMoveController m_attackMove;
};
