#pragma once

#include "../EnemyBase.h"

class KnockBackBase;
class Attack;

class Ashigaru : public EnemyBase
{
public:
	Ashigaru() {}
	~Ashigaru() {}

	void Init()			override;
	void Update()		override;

	void ChaseTarget();
	void CancelAttack() override;

	void SetEnemyJsonData(const nlohmann::json& enemyJson)
	{
		m_param.attackDamage		= enemyJson["Ashigaru"]["AttackDamage"].get<int>();
		m_param.jumpAttackDamage	= enemyJson["Ashigaru"]["JumpAttackDamage"].get<int>();
		m_param.attackIntervalMin	= enemyJson["Ashigaru"]["AttackIntervalMin"].get<float>();
		m_param.attackIntervalMax	= enemyJson["Ashigaru"]["AttackIntervalMax"].get<float>();
		m_param.jumpAttackRate		= enemyJson["Ashigaru"]["JumpAttackRate"].get<float>();
		m_param.engageDistance		= enemyJson["Ashigaru"]["EngageDistance"].get<float>();
		m_param.guardSpeed			= enemyJson["Ashigaru"]["GuardSpeed"].get<float>();
		m_param.retreatSpeed		= enemyJson["Ashigaru"]["RetreatSpeed"].get<float>();
		m_param.dashSpeed			= enemyJson["Ashigaru"]["DashSpeed"].get<float>();
		m_param.recoverFrame		= enemyJson["Ashigaru"]["RecoverFrame"].get<float>();
	}

protected:

	// ジャンプ攻撃をする敵か(しない敵は false を返す)
	virtual bool CanJumpAttack() const { return true; }

private:

	struct AshigaruParam
	{
		int   attackDamage = 0;
		int   jumpAttackDamage = 0;
		float attackIntervalMin = 0.0f;
		float attackIntervalMax = 0.0f;
		float jumpAttackRate = 0.0f;
		float engageDistance = 0.0f;
		float guardSpeed = 0.0f;
		float retreatSpeed = 0.0f;
		float dashSpeed = 0.0f;
		float recoverFrame = 0.0f;
	};
	AshigaruParam m_param = {};

	// 今の行動
	//   Chase   … プレイヤーへ近づく・通常攻撃・待機
	//   Guard   … プレイヤーを向いたまま、ゆっくり動いて、攻撃の順番を待つ
	//   Retreat … ジャンプ攻撃の準備で、プレイヤーを向いたまま、後ろへ引く
	//   Dash    … プレイヤーへ向かって走る
	//   Jump    … 跳んで、プレイヤーへ斬りかかる
	//   Recover … 着地したあとの硬直
	enum class Action { Chase, Guard, Retreat, Dash, Jump, Recover };

	// 守りの間の動き(一定時間ごとに選び直す)
	enum class GuardMove { Stand, Left, Right, Forward, Back, Count };

	// 攻撃権を取りに行く。取れたら true(ジャンプ攻撃になった場合は、行動も Retreat になる)
	bool TryEngage();
	void ReleaseAttackToken();

	// 行動を中断して、通常の状態へ戻す(被弾・ノックダウン・ターゲットを失ったときなど)
	void ResetAction();
	bool IsJumpAction() const { return m_action == Action::Jump || m_action == Action::Recover; }

	void UpdateGuard(const Math::Vector3& toTargetDir, float dist, float deltaFrame);
	void PickGuardMove(float dist);

	void StartRetreat();
	void UpdateRetreat(const Math::Vector3& toTargetDir, float dist, float deltaFrame);
	void StartDash();
	void UpdateDash(const Math::Vector3& toTargetDir, float dist, float deltaFrame);
	void StartJump();
	void UpdateJump(const Math::Vector3& toTargetDir, float dist);
	void Land();
	void UpdateRecover(float deltaFrame);
	void FinishJumpAttack();
	void CreateJumpAttackBox();

	void UpdateAttackHit();
	void CreateAttackBox();

	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float kStopDistance = 1.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float kSlowDownDistance = 1.5f;
	// プレイヤーを追いかける最大の距離
	static constexpr float kSearchMaxDistance = 18.0f;
	// 追いかけ始めてから、プレイヤーの方向へ動き出すまでの時間(60FPS換算のフレーム)
	static constexpr float kSearchStartFrame = 30.0f;
	// 向きと進行方向の差が、これより小さくなったら、加速を始める
	static constexpr float kTurnDirThreshold = 0.8f;
	// 遠くの敵(Mid / Far)が、待機中に攻撃までの時間を戻す速さ
	static constexpr float kIdleAttackDecay = 0.2f;

	// ---- 攻撃の順番待ち(守り) ----
	// 攻撃権を持たない敵が、プレイヤーとの間に保つ距離の範囲(守りの動きは、この間で行う)
	static constexpr float kGuardMinDistance = 2.6f;
	static constexpr float kGuardMidDistance = 3.2f;
	static constexpr float kGuardMaxDistance = 3.8f;
	// 守りをやめる(追いかけ直す)距離の余裕。境目で、守りと追跡が行き来しないようにする
	static constexpr float kGuardExitMargin = 0.6f;
	// 守りの動きのアニメーション速度(動く速さは EnemyData.json の GuardSpeed)
	static constexpr float kGuardAnimSpeed = 1.0f;

	// 歩きのアニメーション(守り・後退で使う)
	static constexpr const char* kAnimWalkFront = "WalkFront";
	static constexpr const char* kAnimWalkBack = "WalkBack";
	static constexpr const char* kAnimWalkLeft = "WalkLeft";
	static constexpr const char* kAnimWalkRight = "WalkRight";
	static constexpr float kWalkBlend = 5.0f;
	// 横へ動くとき、守りの距離の真ん中へ戻る力の割合
	static constexpr float kGuardRadialWeight = 0.5f;
	static constexpr float kGuardRadialClamp = 1.0f;
	// 守りの動きを選び直す間隔(60FPS換算のフレーム)
	static constexpr float kGuardChangeFrameMin = 40.0f;
	static constexpr float kGuardChangeFrameMax = 110.0f;
	// 守りの動きを選ぶ、やり直しの回数(当てはまらないときは、立ち止まる)
	static constexpr int kGuardPickTryMax = 4;

	// 攻撃権を取ってから、攻撃できずに待ったときに、諦めるフレーム数(味方に塞がれたときなど)
	static constexpr float kEngageTimeoutFrame = 360.0f;
	// 攻撃を始める距離の余裕(止まる距離に足す)
	static constexpr float kAttackStartMargin = 0.4f;

	// ---- ジャンプ攻撃 ----
	// 攻撃権を取れたとき、ジャンプ攻撃になる確率(0〜1)
	static constexpr float kRateMin = 0.0f;
	static constexpr float kRateMax = 1.0f;

	// 後退(プレイヤーの方を向いたまま、ゆっくり下がる)
	static constexpr float kRetreatAnimSpeed = 1.0f;
	static constexpr float kRetreatDistanceMin = 6.5f;	// この距離まで下がったら、走り出す(敵ごとにランダム)
	static constexpr float kRetreatDistanceMax = 8.0f;
	static constexpr float kRetreatTimeoutFrame = 120.0f;	// 壁などで下がれないときの、諦めるフレーム数

	// 助走
	static constexpr float kDashAnimSpeed = 1.6f;
	static constexpr float kJumpTakeoffDistance = 4.5f;	// この距離まで近づいたら、跳ぶ
	static constexpr float kDashTimeoutFrame = 90.0f;

	// ジャンプ(着地まで、プレイヤーの位置を追う)
	static constexpr const char* kAnimJumpAttack = "JumpAttack";
	static constexpr float kJumpLandTime = 40.0f;		// JumpAttackアニメーションが、この時間を過ぎたら着地とする(アニメーションの時間で指定)
	static constexpr float kJumpLandDistance = 1.0f;	// 着地するときの、プレイヤーとの距離(重ならないように)

	// ジャンプ攻撃の判定(着地した瞬間に出す。体の大きさを掛けて使う)
	static constexpr float kJumpAttackHalfWidth = 1.0f;
	static constexpr float kJumpAttackHalfHeight = 1.0f;
	static constexpr float kJumpAttackHalfDepth = 1.0f;
	static constexpr float kJumpAttackForwardOffset = 0.3f;
	static constexpr float kJumpAttackHitFrame = 8.0f;
	static constexpr int   kJumpAttackEnableFrame = 30;

	// 攻撃のアニメーション
	static constexpr float kAttackBlend = 15.0f;
	static constexpr float kAttackBoxStartTime = 10.0f;	// 攻撃のアニメーションが、この時間を過ぎたら判定を出す

	// 攻撃の判定(ボックスの半分の大きさ・前へずらす距離。体の大きさを掛けて使う)
	static constexpr float kAttackHalfWidth = 0.5f;
	static constexpr float kAttackHalfHeight = 1.0f;
	static constexpr float kAttackHalfDepth = 0.6f;
	static constexpr float kAttackForwardOffset = 0.25f;
	static constexpr float kAttackHitStartFrame = 12.0f;
	static constexpr float kAttackHitFrame = 10.0f;
	static constexpr int   kAttackEnableFrame = 45;

	// 攻撃するまでのフレーム
	float m_attackFrame = 0;
	std::shared_ptr<Attack> m_spAttack = nullptr;

	// 今の攻撃で、判定(m_spAttack)を作ったか
	bool m_isAttackBoxCreated = false;

	// プレイヤーを追いかけ始めてからの時間(60FPS換算のフレーム)
	float m_searchRangeFrame = 0.0f;

	// 今の行動と、その行動を始めてからの経過フレーム
	Action m_action = Action::Chase;
	float m_actionFrame = 0.0f;
	float m_jumpPrevTime = 0.0f;		// ジャンプ中、前のフレームのアニメーション時間

	// 守りの動きと、次に選び直すまでの残りフレーム
	GuardMove m_guardMove = GuardMove::Stand;
	float m_guardFrame = 0.0f;

	// 攻撃権を取ってから、攻撃できずにいるフレーム数
	float m_engageFrame = 0.0f;
	// 攻撃権を持っているかもしれない(解放のし忘れを防ぐための印。本当に持っているかは、EnemyManagerが知っている)
	bool m_isEngaged = false;

	// ジャンプ攻撃
	float m_retreatDistance = 0.0f;		// ここまで下がったら、走り出す(体の大きさを掛けた値)

	// 攻撃の間隔(フレーム)。攻撃のたびに、EnemyData.json の範囲からランダムに決め直す
	float m_attackInterval = 0.0f;
	void ResetAttackInterval();

	static constexpr float kRetryMinRate = 0.5f;  // 戻した後の最小(上限に対する割合)
	static constexpr float kRetryMaxRate = 0.9f;  // 戻した後の最大
};
