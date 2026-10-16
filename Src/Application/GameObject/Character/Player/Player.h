#pragma once

#include "../../../../Framework/GameObject/AnimationObject/AnimationObject.h"

#include "../../../GameSystem/CoolTimer/CoolTimer.h"

class TPSCamera;
class Attack;
class Sword;

class Player : public AnimationObject
{
public:
	Player(){}
	~Player()							override{}

	void Init()							override;
	void Update()						override;
	void PostUpdate()					override;
	void DrawLit()						override;
	void GenerateDepthMapFromLight()	override;
	void DrawDebug()					override;
	void OnHit(const Math::Vector3& _hitDir, bool _isLastCombo, int _attackType, int dmg) override;

	void Control();

	void SetCamera(const std::shared_ptr<TPSCamera>& _camera)
	{
		m_wpCamera = _camera;
	}

	void SetSword(const std::shared_ptr<Sword>& _sword)
	{
		m_wpSword = _sword;
	}

	void SetParam(const Math::Vector3& _pos, float angle, bool isTitle);

	void SetIsTitle(bool isTitle) { m_isTitle = isTitle; }

	void PlayIdle();

	inline std::shared_ptr<KdModelWork> GetModel()const { return m_spModel; }

	// 前方方向の取得
	inline const Math::Vector3& GetForWardDir()const { return m_mWorld.Forward(); }

	// 攻撃のタイプ
	int GetAttackType()const;

	// 攻撃の回数（コンボ数）
	int GetAttackCnt()const { return m_attackCnt; }

	// 最後の攻撃か
	bool GetLastCombo()const;

	// 攻撃が生成されているか
	bool GetAttack()const;

	bool IsSpecialAttack()const { return m_isSpecialAttack; }

	int GetHP()const { return m_hp; }

	bool IsHitFlg() { return m_isHitSmall; }

	// デバッグウィンドウから直接編集できるよう、参照を返す
	nlohmann::json& WorkAttackJson() { return m_atkJson; }

	// 現在の攻撃(段)のノックバック速度(敵がノックバックを始めるときに参照する)
	float GetKnockBackSpeed() const;

	// HPが0になり、敗北の状態か
	bool IsDefeated() const { return m_isDefeated; }
	// 敗北の演出が進み、リザルトを出してよいか
	bool IsDefeatFinished() const { return m_isDefeated && m_defeatFrame >= kDefeatResultFrame; }

	// クールタイム取得
	float GetSkillCoolRatio()const { return m_skillCool.GetRatio(); }
	float GetFlurryCoolRatio()const { return m_flurryCool.GetRatio(); }

	// コンボガイドUI用の情報
	struct ComboGuideInfo
	{
		bool isActive = false;     // ガイドを出すか
		int  maxCnt = 0;         // コンボの段数(Pipの数)
		int  doneCnt = 0;         // 入力済みの段数(Done にするPipの数)
		int  nextKey[2] = { -1, -1 };  // 次に押せるキー。-1=なし 0=左クリック 1=右クリック 2=E
	};

	ComboGuideInfo GetComboGuideInfo() const;

private:

	void AttackControl();
	void UpdateAttack();
	void UpdateAttackAnimation(const nlohmann::json _attackJson);
	void UpdateRotateDir();
	void PushOther(const std::shared_ptr<KdGameObject>& _target, KdCollider::CollisionResult& _ret);

	// 敵の当たり判定用の半径
	static constexpr float m_BumpRadius = 0.7f;
	
	// 敵を押しているかどうか
	bool m_isPushingEnemy = false;

	// 敵を押している間の速度倍率(1.0で通常、0.5なら半分)
	static constexpr float m_pushingSpeedScale = 0.5f;

	// 前方に敵がいるときの速度倍率・判定条件
	static constexpr float m_frontCheckDistance = 2.0f;    // この距離以内にいるかを調べる
	static constexpr float m_frontCheckDotThreshold = 0.7f; // 前方判定の内積しきい値(1.0が真正面)
	static constexpr float m_frontSlowSpeedScale = 0.6f;    // 前方に敵がいるときの速度倍率

	// 今フレーム、前方に敵がいるかどうか
	bool m_isEnemyAhead = false;

	// 前方に敵がいるか判定する
	void CheckEnemyAhead();

	std::shared_ptr<Attack> m_spAttack = nullptr;

	std::weak_ptr<KdSoundInstance> m_wpRunSE = {};

	std::vector<std::weak_ptr<KdGameObject>> m_nearByBumpCache = {};	// 周囲のBumpオブジェクト検索結果の使い回し用バッファ
	std::weak_ptr<TPSCamera> m_wpCamera;
	std::weak_ptr<Sword> m_wpSword;

	// 方向ベクトル
	Math::Vector3 m_moveDir = {};

	// 座標
	Math::Vector3 m_pos = {};

	// 剣の座標
	Math::Vector3 m_swordPos = {};

	// 回転(Y)行列
	Math::Matrix m_rotYMat = Math::Matrix::Identity;


	// 移動量
	const float m_MoveSpeed = 0.2f;
	float m_move = 0.0f;

	// クールタイム最大値
	const int m_AttackCoolTimeMax = 40;
	// クールタイム
	int m_attackCoolTime = 0;


	// 攻撃のタイプ
	int m_attackType = 0;

	struct moveEase
	{
		float add;
		float mul;
	};
	moveEase m_moveEase;

	// 移動中かどうか
	bool m_isMove = false;
	// 移動中のキー入力かどうか
	bool m_isMoveKey = false;
	// 移動開始時の速度
	float m_moveStartSpeed = 0.0f;

	// 回転角度
	float m_angle = 0.0f;

	// 攻撃しているかどうか
	bool m_isAttack = false;
	// 次の攻撃をするかどうか
	bool m_isAttackNext = false;

	bool m_isSpecialAttack = false;

	// 必殺技の演出後にカメラの座標、回転を戻すフラグ
	bool m_isChangeCam = false;
	float m_changeCamCnt = 0;

	// 攻撃パスのjson
	nlohmann::json m_atkJson = {};
	nlohmann::json m_json = {};

	// キーフラグ
	bool m_isKey = false;

	// 重力
	float m_gravity = 0.0f;

	bool m_isTitle = false;

	bool m_isRunSE = false;

	int m_hp = 0;

	bool m_isHitSmall = false;

	// コンボの分岐(Branch1=左左左/右左左 側、Branch2=左右右/右右右 側)
	enum class ComboBranch { None, Branch1, Branch2 };
	ComboBranch m_comboBranch = ComboBranch::None;

	// 攻撃の回数
	int m_attackCnt = 0;
	// 攻撃回数の最大値
	int m_attackCntMax = 0;

	// 乱撃関連
	bool m_isFlurry = false;              // 浮かせ後、乱撃シーケンス中かどうか
	int  m_flurryCnt = 0;                 // Qキーで乱撃アニメを再生した回数
	static constexpr int m_FlurryCntMax = 3;   // 乱撃アニメの最大再生回数(浮かせ除く)

	float m_cancelableFrame = -1.0f;   // 現在再生中の攻撃で、次へ切り替え可能になるフレーム

	// 現在の攻撃タイプ・分岐に応じたJSONノードを取得する
	const nlohmann::json& GetComboJson() const;

	// 入力処理の分割(通常コンボ/乱撃)
	void HandleComboInput(int type, bool pressedLeft);
	void HandleFlurryInput();

	// 乱撃(FlurryAttack)の再生
	void UpdateFlurryAnimation();

	// 攻撃ごとの移動(JSONで設定)
	enum class AttackMoveEase { Linear, InSine, OutSine, InOutSine, OutBounce };

	float          m_attackElapsedFrame = 0.0f;   // 現在の攻撃(段)が始まってからの経過フレーム
	float          m_attackMoveDistance = 0.0f;   // 総移動量(0なら移動しない)
	AttackMoveEase m_attackMoveEase = AttackMoveEase::Linear;
	float          m_attackMoveStartFrame = 0.0f;
	float          m_attackMoveEndFrame = 0.0f;
	float          m_attackMovePrevEased = 0.0f;   // 前フレームまでのイージング値(差分移動用)
	Math::Vector3  m_attackMoveDir = {};     // 移動方向(段の開始時に固定)

	void LoadAttackMove(const nlohmann::json& _attackJson);   // 段の開始時に呼ぶ
	void UpdateAttackMove();

	// ブレンドタイムの既定値(JSONに設定が無い場合に使う)
	static constexpr float kDefaultBlendTime = 5.0f;
	// アニメーション速度の既定値(JSONに設定が無い場合に使う)
	static constexpr float kDefaultAnimSpeed = 1.0f;

	// JSONに設定が無い場合のノックバック速度
	static constexpr float kDefaultKnockBackSpeed = 0.2f;

	bool m_isFinisher = false;     // 〆の攻撃を再生中か
	void StartFinisher();

	void StartDefeat();

	bool  m_isDefeated = false;   // HPが0になり、敗北の演出中
	bool  m_isDefeatLoop = false;   // 跪きのループ(KnockDownLoop)に入ったか
	float m_defeatFrame = 0.0f;    // 敗北してからの経過フレーム
	static constexpr float kDefeatResultFrame = 150.0f;   // 敗北してからリザルトを出すまでのフレーム数

	// スキル(E)・乱撃(Q)のクールタイム(秒)
	CoolTimer m_skillCool;
	CoolTimer m_flurryCool;
	static constexpr float kSkillCoolTime = 8.0f;
	static constexpr float kFlurryCoolTime = 15.0f;
	// スキル・乱撃を使ったあと、攻撃が終わるのを待っているか
	bool m_isSkillWaitEnd = false;
	bool m_isFlurryWaitEnd = false;

	bool CanAcceptNextInput() const;   // 次の攻撃入力を受け付けてよいか

	static constexpr float kNextInputRatio = 0.4f;   // EnableCntのこの割合を過ぎたら受け付ける
};