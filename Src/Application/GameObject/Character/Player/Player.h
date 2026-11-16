#pragma once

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
	void OnHit(int dmg)					override;

	void Control();

	void SetSword(const std::shared_ptr<Sword>& sword)
	{
		m_wpSword = sword;
	}

	void SetCamera(const std::shared_ptr<TPSCamera>& spCamera)
	{
		m_wpCamera = spCamera;
		m_attackCamera.SetCamera(spCamera);
	}

	void SetParam(const Math::Vector3& _pos, float angle, bool isTitle);

	void SetIsTitle(bool isTitle) { m_isTitle = isTitle; }

	// ムービーなどで、攻撃・走りを完全に止めて待機に戻す
	void StopForEvent();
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

private:

	void AttackControl();
	void UpdateAttack();

	// 入力(弱・強・必殺)を受けて、コンボを始める/先行入力を覚える
	void HandleAttackInput(ComboInput _input);
	// 技を1つ始める(Attackの生成とアニメーション再生)
	void StartAttack(const AttackData& _data);
	// コンボを終えてIdleへ戻る
	void EndCombo();
	void UpdateRotateDir();
	void PushOther(const std::shared_ptr<KdGameObject>& _target, KdCollider::CollisionResult& _ret);

	// 敵の当たり判定用の半径
	static constexpr float kBumpRadius = 0.7f;

	// 前方に敵がいるときの速度倍率・判定条件
	static constexpr float kFrontCheckDistance = 2.0f;    // この距離以内にいるかを調べる
	static constexpr float kFrontCheckDotThreshold = 0.7f; // 前方判定の内積しきい値(1.0が真正面)
	static constexpr float kFrontSlowSpeedScale = 0.6f;    // 前方に敵がいるときの速度倍率

	// 今フレーム、前方に敵がいるかどうか
	bool m_isEnemyAhead = false;

	// 前方に敵がいるか判定する
	void CheckEnemyAhead();

	std::shared_ptr<Attack> m_spAttack = nullptr;
	std::weak_ptr<KdTexture> m_wpHitEffectTex = {};
	float m_hitEffectAlpha = 1.0f;

	std::weak_ptr<KdSoundInstance> m_wpRunSE = {};

	std::vector<std::weak_ptr<KdGameObject>> m_nearByBumpCache = {};	// 周囲のBumpオブジェクト検索結果の使い回し用バッファ
	std::weak_ptr<Sword> m_wpSword;
	std::weak_ptr<TPSCamera> m_wpCamera;

	// 方向ベクトル
	Math::Vector3 m_moveDir = {};

	// 座標
	Math::Vector3 m_pos = {};

	// 回転(Y)行列
	Math::Matrix m_rotYMat = Math::Matrix::Identity;

	// 移動速度
	static constexpr float kMoveSpeed = 0.2f;

	// クールタイム最大値
	static constexpr int kAttackCoolTimeMax = 40;
	CoolTimer m_attackCoolTime{};

	// 攻撃のタイプ
	int m_attackType = 0;

	struct MoveEase
	{
		float add = 0.0f;
		float mul = 0.0f;
	};
	MoveEase m_moveEase;

	// 移動中かどうか
	bool m_isMove = false;
	// 移動開始時の速度
	float m_moveStartSpeed = 0.0f;

	// 回転角度
	float m_angle = 0.0f;

	// 攻撃しているかどうか
	bool m_isAttack = false;

	nlohmann::json m_json = {};

	// 重力
	float m_gravity = 0.0f;

	bool m_isTitle = false;

	bool m_isRunSE = false;

	int m_hp = 0;

	bool m_isHitSmall = false;

	// コンボのデータ(技とつながり)と、その進行
	nlohmann::json                m_comboJson = {};
	std::shared_ptr<ComboData>    m_spComboData = nullptr;
	ComboController               m_combo;

	// 攻撃による移動を反映する(壁判定込み)
	void UpdateAttackMove();

	// 1フレームの移動量を、壁の手前までに制限する(高速移動で壁を貫通しないように)
	Math::Vector3 LimitAttackMoveByWall(const Math::Vector3& moveVec) const;

	// 壁(マップオブジェクト)へのめり込みを押し出す
	//   resolveRatio : 1回でどれだけ解決するか(1.0で完全に押し出す)
	void ResolveWallCollision(float resolveRatio);

	// アニメーション速度の既定値(JSONに設定が無い場合に使う)
	static constexpr float kDefaultAnimSpeed = 1.0f;

	// JSONに設定が無い場合のノックバック速度
	static constexpr float kDefaultKnockBackSpeed = 0.2f;

	void StartDefeat();

	bool  m_isDefeated = false;   // HPが0になり、敗北の演出中
	bool  m_isDefeatLoop = false;   // 跪きのループ(KnockDownLoop)に入ったか
	float m_defeatFrame = 0.0f;    // 敗北してからの経過フレーム
	static constexpr float kDefeatResultFrame = 150.0f;   // 敗北してからリザルトを出すまでのフレーム数

	// 攻撃の入力を受け付けないか
	bool m_isAttackLock = false;

	// 連続ヒット数
	void AddHitCount();
	int   m_hitCount = 0;
	float m_hitTimer = 0.0f;	// 残りフレーム。0になるとヒット数を0に戻す
	static constexpr float kHitKeepFrame = 150.0f;	// 最後のヒットから、ヒット数を保つフレーム数(60fpsで2.5秒)

	float m_specialCoolTime = 0.0f;	// 必殺技の残りクールタイム(フレーム)
	static constexpr float kSpecialCoolFrame = 600.0f;	// 必殺技のクールタイム(60fpsで10秒)

	static constexpr AnimationInfo kIdleAnimInfo = { "Idle", true, 5.0f, 0.0f, 0.0f };

	PlayerInput m_playerInput;
	AttackCameraController m_attackCamera;
	AttackMoveController m_attackMove;

	// 土埃発生タイマー
	float m_dustTimer = 0.0f;
	static constexpr float kDustInterval = 10.0f;
};
