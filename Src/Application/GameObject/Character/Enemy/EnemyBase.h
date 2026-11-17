#pragma once

#include "../../../../Framework/GameObject/AnimationObject/AnimationObject.h"

class KnockBackBase;
class Player;
class Sword;
class EnemyManager;

class EnemyBase : public AnimationObject
{
public:
	EnemyBase() {}
	~EnemyBase() {}

	virtual void Init()			override;
	virtual void PreUpdate()	override;
	virtual void Update()		override;
	virtual void PostUpdate()	override;
	virtual void OnHit(const Math::Vector3& _hitDir, bool _isLastCombo, int _attackType, int dmg) override;
	virtual void SetPos(const Math::Vector3& _pos)override { m_pos = _pos; }
	virtual void Clear() {}

	void SetJsonData(const nlohmann::json& enemyJson)
	{
		m_json = enemyJson;
	}

	void SetModel(const std::shared_ptr<KdModelWork>& _spModel)
	{
		m_spModel = _spModel;
	}

	void SetHitPoint(int hitPoint) { m_hp = hitPoint; }

	// プレイヤーとの距離からLOD(更新頻度)を決定する
	void UpdateLod(const float _distSqFromPlayer, const int _frameCount);

	void SetTarget(const std::shared_ptr<Player>& _target)
	{
		m_wpTarget = _target;
	}

	void SetRotY(float rotY)
	{
		m_angle = rotY;
		m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
	}

	void SetWeapon(const std::shared_ptr<Sword>& spWeapon) { m_wpWeapon = spWeapon; }
	std::shared_ptr<Sword> GetWeapon() const { return m_wpWeapon.lock(); }

	// ボーン計算だけを行う
	void UpdateSkeleton();

	void HitBump(KdCollider::CollisionResult& _ret);

	// ボス撃破時など、全ての行動より優先してKnockDownにする
	void StartForcedKnockDown();
	bool IsAlive() const { return m_isAlive; }

	// モデルを取得
	const std::shared_ptr<KdModelWork>& GetModelWork() const { return m_spModel; }

	// 描画に使うメッシュのLOD段階を取得(0が最も高精細)
	int GetMeshLod() const { return m_meshLod; }

	// 論理座標(m_mWorld はUpdateで更新されるため、生成直後でも使える)
	const Math::Vector3& GetLogicPos() const { return m_pos; }

	// 死亡演出が終わったか(消さない敵でも、クリア判定に使える)
	bool IsDeadFinished() const { return m_deadFrame >= kMaxDeadFrame; }

	// 描画に使うアルファディザ割合(0〜1)。倒れて消えていく割合と、カメラの前で透ける割合の大きい方
	float GetDitherRate() const { return std::max(m_ditherRate, m_cameraFadeRate); }

	// カメラとプレイヤーの間にいるときに透けさせる割合(EnemyManagerが毎フレーム設定する)
	float GetCameraFadeRate() const { return m_cameraFadeRate; }
	void SetCameraFadeRate(float rate) { m_cameraFadeRate = rate; }

	void SetEnemyManager(EnemyManager* pEnemyManager);

	void SetKnockOutCntFlg(bool isKnockOutCntFlg) { m_isKnockOutCntFlg = isKnockOutCntFlg; }
	bool IsKnockOutCntFlg() const { return m_isKnockOutCntFlg; }

private:

	// ノックバック中に「これ以上埋まったら押し返す」しきい値(通常時より緩くする)
	static constexpr float m_KnockBackOverlapThreshold = 0.3f;

protected:
	void ChangeKnockBack(const std::shared_ptr<KnockBackBase>& _newKnockBack);
	void UpdateRotate();

	// 更新頻度の間引き段階
	enum class LodTier { Near, Mid, Far };
	LodTier m_lodTier = LodTier::Near;

	// このフレームで「重い処理」(アニメーション計算)を行うかどうか
	bool m_isDoFullUpdateThisFrame = true;

	// LOD切り替えのしきい値(距離の2乗、㎡。sqrtを避けるため2乗のまま比較する)
	static constexpr float m_MidDistSq = 35.0f * 35.0f;	// Mid
	static constexpr float m_FarDistSq = 50.0f * 50.0f;	// Far、それ以遠も同じFar扱い

	// 敵の当たり判定用の半径
	static constexpr float m_BumpRadius = 0.7f;

	// ノックバック
	std::shared_ptr<KnockBackBase> m_spKnockBack = nullptr;

	// ターゲット情報
	std::weak_ptr<Player> m_wpTarget;
	std::weak_ptr<KdEffekseerObject> m_wpHitEffect;
	std::weak_ptr<Sword> m_wpWeapon;

	// 一時的に近くの敵を覗き見るだけなので所有しない
	std::vector<std::weak_ptr<KdGameObject>> m_nearByBumpCache = {};

	// Y軸回転行列
	Math::Matrix m_rotYMat = Math::Matrix::Identity;

	// 敵の情報
	nlohmann::json m_json = {};

	// 座標
	Math::Vector3 m_pos = {};

	// 方向ベクトル
	Math::Vector3 m_dir = {};

	// 重力
	float m_gravity = 0.0f;

	// 回転角度Y
	float m_angle = 0.0f;

	// 体の大きさの倍率(足軽=1.0)
	float m_bodyScale = 1.0f;

	// 攻撃をしているか
	bool m_isAttack = false;

	// 攻撃に当たっているか
	bool m_isHitAttack = false;

	// 動いているか
	bool m_isMove = false;

	// 地面に触れているか
	bool m_isHitGround = false;

	// 倒れているか
	bool m_isKnockDown = false;

	// ノックダウンカウントをカウントするか？
	bool m_isKnockOutCntFlg = false;

	static constexpr float kMaxDeadFrame = 150.0f;
	float m_deadFrame = 0.0f;

	// ヒットカウント
	int m_hp = 0;
	// ヒットカウント設定
	int m_hpMax = 0;
	// 生存フラグ
	bool m_isAlive = false;

	// 背骨の名前
	// エフェクトの生成位置を決めるために使用する
	static inline const std::string kSpineName = "spine_05";

	// 「前方に味方がいて塞がれている」と判定する距離
	static constexpr float m_BlockCheckRadius = 1.2f;
	// 真正面(内積が高い)にいる味方だけを「道を塞いでいる」とみなす
	static constexpr float m_ForwardThreshold = 0.8f;

	// 探索範囲カウント
	int m_searchRangeCnt = 0;

	const float m_MoveSpeed = 0.15f;

	// 移動開始時の速度
	float m_moveStartSpeed = 0.0f;

	// 浮遊(空中コンボ)
	bool  m_isFloating = false;
	float m_floatTimer = 0.0f;       // 残り浮遊フレーム(乱撃を受けるたびに延長される)
	float m_floatBaseY = 0.0f;       // 浮かされた時点の高さ
	static constexpr float kFloatRiseSpeed = 0.35f;   // 上昇速度(1フレームあたり)
	static constexpr float kFloatHoldFrame = 40.0f;   // 最後のヒットから浮遊を保つフレーム数
	static constexpr float kFloatRiseFrame = 8.0f;   // 目標の高さに着くまでのフレーム数
	static constexpr float kFloatHeightMin = 1.2f;   // 浮かせる高さの下限
	static constexpr float kFloatHeightMax = 2.2f;   // 浮かせる高さの上限

	float m_floatHeight = 0.0f;                      // この敵が浮かされる高さ(浮かされるたびに決め直す)

	void StartFloat();
	void EndFloat();

	// ボスなど、浮かせたくない敵はfalseを返す
	virtual bool IsFloatable() const { return true; }

	bool m_isDeathPending = false;   // 浮遊中にHPが0になり、死亡を保留している状態

	void Die();   // 死亡を確定する
	void FlurryHitPos();	// 乱撃のヒット位置を決定する

	bool m_isDustEffect = false;	// ダストエフェクトを出すかどうか

	int m_frameCount = 0;
	int m_mapBumpSlot = 0;
	static constexpr int kMapBumpInterval = 3;

	// プレイヤーとの距離から、描画に使うメッシュのLODを決める
	void UpdateMeshLod(float distSqFromPlayer);

	// メッシュLODの最大段階(0,1,2の3段階)
	static constexpr int kMeshLodMax = 2;
	// 段階を上げる(より低ポリにする)距離(m)  [0]=0→1、[1]=1→2  ※仮の値
	static constexpr float kMeshLodDist[kMeshLodMax] = { 5.0f, 20.0f };
	// 戻る時は、この距離だけ手前で戻す(切り替わりの行き来を防ぐ)
	static constexpr float kMeshLodHysteresis = 3.0f;

	// 描画に使うメッシュのLOD段階
	int m_meshLod = 0;

	// 攻撃中の状態を破棄する(攻撃を持つ派生クラスで上書きする)
	virtual void CancelAttack() {}

	// 強制ノックダウン中の更新(アニメーションと落下だけ)
	void UpdateForcedKnockDown();

	// trueの間は、追跡・攻撃・被弾をすべて行わない
	bool m_isForcedKnockDown = false;

	// 死亡演出が終わったら、リストから消すか(消したくない敵はfalseを返す)
	virtual bool IsRemoveOnDead() const { return true; }

	float m_ditherRate = 0.0f;
	float m_cameraFadeRate = 0.0f;
	// 倒れてから、消え始めるフレーム
	static constexpr float kDitherStartFrame = 90.0f;

	// 敵管理のポインタ変数
	EnemyManager* m_pEnemyManager = nullptr;
};