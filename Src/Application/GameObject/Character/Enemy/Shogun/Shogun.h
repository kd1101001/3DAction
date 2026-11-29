#pragma once

#include "../EnemyBase.h"

class KnockBackBase;
class Sword;
class Attack;

class Shogun : public EnemyBase
{
public:
	Shogun() {}
	~Shogun() {}

	void Init()			override;
	void Update()		override;
	void PostUpdate()	override;
	void Clear()		override;

	void ChaseTarget();
	void PushOther(const std::shared_ptr<KdGameObject>& _target, KdCollider::CollisionResult& _ret);
	void CheckEnemyAhead();

	void ClearColorShape();

	void SetSword(const std::shared_ptr<Sword>& sword)
	{
		m_wpSword = sword;
	}

	bool IsFindPlayer()const { return m_isFindPlayer; }

	int GetHP()const { return m_hp; }

	float GetDegAngY() const;

	// 攻撃中(予告表示の間を含む)は、プレイヤーに押されない
	bool IsPush() const override { return !m_isAttack; }

private:

	// 攻撃の種類
	enum class AttackKind
	{
		None,
		Normal,		// 通常攻撃(前方のボックス)
		Forward,	// 突進攻撃
		Rotation	// 回転攻撃
	};

	void CancelAttack() override;
	bool IsFloatable() const override { return false; }
	void AttackAction();
	void ForwardAttack();
	void RotationAttack();
	// 回転攻撃の火花のグループを、出す予定として作る
	void ReserveRotationSparks();

	// 待ち時間が終わったグループから、順に火花を出す
	void UpdateRotationSparks();

	void AttackManager();
	// 攻撃のSEを鳴らす
	void PlayAttackSE(const char* sePath, float vol);

	// 通常攻撃の判定・エフェクト・デカールを出す
	void CreateNormalAttackHit(const Math::Vector3& efkPos);

	// 攻撃を始める。のけぞり・転倒より攻撃を優先し、それらを打ち切ってから始める
	void BeginAttack(AttackKind attackKind);

	// 突進の距離を、壁の手前までに制限する
	float LimitDashDistance(float distance) const;

	// 黒い靄を出し続ける(生きている間)
	void UpdateMist();
	float m_mistTimer = 0.0f;
	static constexpr float kMistInterval = 6.0f;	// 靄を出す間隔(フレーム)
	static constexpr const char* kMistEffectName = "BossMist";
	static constexpr const char* kMistGroundEffectName = "BossMistGround";

	void UpdateAttackHit();                 // 攻撃判定を更新し、期限切れなら破棄する
	bool m_isAttackHitCreated = false;      // 現在の攻撃で、判定(m_spAttack)を生成済みか

	// ----- 共通 -----
	static constexpr const char* kAnimForwardAttack = "ForwardAttack";
	static constexpr const char* kAnimRotationAttack = "RotationAttack";
	static constexpr float kAttackBlend = 30.0f;			// 攻撃のアニメーションのブレンドフレーム
	static constexpr float kEfkYawFlip = 180.0f;			// エフェクトの向きを、ボスの正面に合わせる回転(度)
	static constexpr float kWarnBoxWidth = 5.0f;			// 攻撃の予告ボックスの幅
	static constexpr int   kEnableMarginFrame = 10;			// 判定が出続けるフレームに足す、攻撃の有効時間の余裕
	static constexpr const char* kGroundFissureTexKey = "GroundFissureTex";

	// ----- 通常攻撃 -----
	static constexpr float kNormalWarnDepth = 4.0f;			// 予告ボックスの奥行き(最大)
	static constexpr float kNormalWarnGrowPerFrame = 0.05f;	// 予告ボックスが伸びる速さ(1フレームあたり)
	static constexpr float kNormalHitStartTime = 10.0f;		// アニメーションが、この時間を過ぎたら判定を出す
	static constexpr float kNormalHitHalfWidth = 2.5f;		// 判定ボックスの半分の大きさ
	static constexpr float kNormalHitHalfHeight = 1.0f;
	static constexpr float kNormalHitHalfDepth = 2.0f;
	static constexpr float kNormalHitForward = 0.5f;		// 判定ボックスを前へずらす距離
	static constexpr float kNormalHitStartFrame = 12.0f;
	static constexpr float kNormalHitFrame = 3.0f;			// ※フレーム落ちで取りこぼさないよう、dtの上限(3フレーム)以上にする
	static constexpr int   kNormalDamage = 4;
	static constexpr int   kNormalEnableFrame = 40;
	static constexpr float kNormalEfkHeight = 1.0f;
	static constexpr float kNormalEfkForward = 2.0f;
	static constexpr float kNormalDecalForward = 1.5f;
	static constexpr float kNormalDecalSize = 5.0f;
	static constexpr float kNormalBlurEndTime = 20.0f;		// この時間まで、画面を揺らす
	static constexpr float kNormalBlurFrame = 20.0f;
	static constexpr float kNormalChromaFrame = 25.0f;
	static constexpr const char* kNormalEfkPath = "Attack/BossAttack/Attack/BossAttack.efkefc";

	// 攻撃のSE
	static constexpr const char* kNormalAttackSEPath = "Asset/Sound/SE/Character/Boss/BossNormalAttackSE.wav";
	static constexpr const char* kRotationAttackSEPath = "Asset/Sound/SE/Character/Boss/BossRotationAttackSE.wav";
	static constexpr const char* kDashAttackSEPath = "Asset/Sound/SE/Character/Boss/BossForwardAttackSE.wav";

	// ----- 突進攻撃 -----
	static constexpr float kDashMinDistance = 5.0f;
	static constexpr float kDashMaxDistance = 30.0f;
	static constexpr float kDashLaneMargin = 2.0f;			// 突進する距離に足す、判定の長さの余裕
	static constexpr float kDashWarnGrowFrame = 75.0f;		// 予告ボックスが伸びきるまでのフレーム
	static constexpr float kDashStartTime = 13.0f;			// 突進が始まるアニメーションの時間
	static constexpr float kDashEndTime = 19.0f;			// 突進が終わるアニメーションの時間
	static constexpr float kDashAnimSpeed = 2.0f;			// 突進中のアニメーション速度
	static constexpr float kDashEfkScale = 0.2f;
	static constexpr float kDashEfkHeight = 1.0f;
	static constexpr float kDashBumpEfkHeight = 1.0f;
	static constexpr float kDashBumpEfkForward = 2.0f;
	static constexpr float kDashBlurFrame = 30.0f;
	static constexpr float kDashChromaFrame = 45.0f;
	static constexpr const char* kDashEfkPath = "Attack/BossAttack/ForwardAttack/BossForwardAttack.efkefc";
	static constexpr const char* kDashBumpEfkPath = "Attack/BossAttack/ForwardAttack/BossForwardAttackBump.efkefc";
	// 突進の判定
	static constexpr float kDashHitWidth = 5.0f;			// 予告ボックスと同じ幅
	static constexpr float kDashHitHeight = 1.5f;			// 判定の高さ(半分)
	static constexpr float kDashHitFrame = 8.0f;			// 判定が出続けるフレーム数
	static constexpr int   kDashDamage = 8;

	// ----- 回転攻撃 -----
	static constexpr float kRotationAttackDistance = 9.0f;	// 回転攻撃発生距離(予告の最大半径・判定の半径)
	static constexpr float kRotationStartTime = 5.0f;		// 回転攻撃のアニメーションを、この時間から再生する
	static constexpr float kRotationWarnGrowPerFrame = 0.1f;	// 予告の円が広がる速さ(1フレームあたり)
	static constexpr float kRotationEfkHeight = 0.1f;
	static constexpr float kRotationEfkScale = 0.4f;
	static constexpr float kRotationEfkSpeed = 1.25f;
	static constexpr float kRotationDecalStartTime = 20.0f;	// アニメーションが、この時間を過ぎたらデカールを出す
	static constexpr float kRotationDecalSize = 15.0f;
	static constexpr float kRotationBlurEndTime = 40.0f;	// この時間まで、画面を揺らす
	static constexpr float kRotationBlurFrame = 35.0f;
	static constexpr float kRotationChromaFrame = 45.0f;
	static constexpr const char* kRotationEfkPath = "Attack/BossAttack/RotationAttack/BossRotationAttack.efkefc";
	static constexpr const char* kRotationRainEfkPath = "Attack/BossAttack/RotationAttack/BossRotationAttackRain.efkefc";

	// 回転攻撃の火花(SpriteEffectData.json)。グループごとに、この中からランダムに選ぶ(大きさ違い)
	static constexpr const char* kRotationSparkNames[] = { "SpinSparkBurstSmall", "SpinSparkBurstMid", "SpinSparkBurstLarge" };
	static constexpr int   kRotationSparkCenterGroupMin = 2;		// ボスの中心から出すグループ数の範囲
	static constexpr int   kRotationSparkCenterGroupMax = 4;
	static constexpr int   kRotationSparkRingGroupMin = 8;			// ボスの周りに出すグループ数の範囲
	static constexpr int   kRotationSparkRingGroupMax = 12;
	static constexpr float kRotationSparkCenterRadius = 0.5f;		// 中心から出すときの、位置のばらつき
	static constexpr float kRotationSparkRingRadiusMin = 2.0f;		// 周りに出すときの、ボスからの距離の範囲
	static constexpr float kRotationSparkRingRadiusMax = 7.0f;
	static constexpr float kRotationSparkHeight = 0.3f;				// 火花を出す高さ
	static constexpr float kRotationSparkDelayMax = 30.0f;

	// 回転攻撃の判定
	static constexpr float kRotationHitStartTime = 20.0f;	// 判定を出すアニメーション時間
	static constexpr float kRotationHitFrame = 20.0f;		// 判定が出続けるフレーム数
	static constexpr int   kRotationDamage = 5;

	// ----- 攻撃の選び方 -----
	static constexpr float kAttackFrame = 180.0f;			// 攻撃を発生させる最大フレーム
	static constexpr float kForwardAttackDistance = 30.0f;	// 前方攻撃発生距離
	static constexpr int   kRotationAttackCount = 2;		// 連続で通常攻撃した回数がこれを超えたら、回転攻撃
	static constexpr int   kForwardAttackCount = 3;			// これを超えたら、突進攻撃

	float					m_attackFrame = 0.0f;		// 攻撃を発生させるためのフレーム
	float					m_targetDistance = 0.0f;// ターゲットまでの距離
	int						m_attackCnt = 0;		// 攻撃のカウント
	AttackKind				m_attackKind = AttackKind::None;

	// 突進距離用の変数
	Math::Vector3			m_dashStartPos = {};
	float					m_dashDistance = 0.0f;
	float					m_baseDepth = 0.0f;
	float					m_forwardAttackElapsed = 0.0f;
	bool					m_isDashDone = false;	// 突進の最終位置まで動いたか

	// 予告表示の大きさ(通常攻撃は奥行き、回転攻撃は半径)
	float					m_warnDepth = 0.0f;
	float					m_warnRadius = 0.0f;

	// ----- 移動 -----
	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float kStopDistance = 2.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float kSlowDownDistance = 2.5f;
	// 向きと進行方向の差が、これより小さくなったら、加速を始める
	static constexpr float kTurnDirThreshold = 3.0f;

	static constexpr float kFrontCheckDistance = 3.0f;
	static constexpr float kFrontCheckDotThreshold = 0.7f;

	// ----- 地面・壁・敵との当たり判定 -----
	static constexpr float kStepHeight = 0.2f;			// 段差の許容範囲
	static constexpr float kPushResolveRatio = 0.95f;	// 敵を押しのけるとき、めり込みを1フレームで解決する割合

	bool m_isPushingEnemy = false;
	bool m_isPlayerAhead = false;

	std::shared_ptr<Attack>			 m_spAttack = nullptr;

	std::weak_ptr<Sword>			 m_wpSword = {};

	// SE
	static constexpr float kSEVolume = 0.14f;

	std::weak_ptr<KdSoundInstance>	 m_wpAttackSE = {};
	std::weak_ptr<KdEffekseerObject> m_wpAttackEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpForwardAttackEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpForwardAttackBumpEfk = {};
	std::weak_ptr<KdEffekseerObject> m_wpRotationAttackEfk = {};
	bool							 m_isAtkBumpEfk = false;
	bool							 m_isRotationSparkDone = false;
	bool							 m_isAttackSEDone = false;	// 今の攻撃で、SEを鳴らしたか
	bool							 m_isRotationDecalDone = false;

	// 回転攻撃の火花のグループ1つぶん(待ち時間が終わったら出す)
	struct SparkGroup
	{
		Math::Vector3	offset = Math::Vector3::Zero;	// ボスからの相対位置
		float			delay = 0.0f;					// 出すまでの残りフレーム
		int				nameIndex = 0;					// kRotationSparkNames の番号(大きさ違い)
	};
	std::vector<SparkGroup> m_sparkGroups = {};

	// カラースフィアのID
	int m_colorShapeID = -1;

	// プレイヤーを見つけたか
	bool m_isFindPlayer = false;

	bool IsRemoveOnDead() const override { return false; }	// ボスは倒れたまま残す
};
