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

	// 敵のデータ(EnemyData.json)から、LODの間引き周期だけを取り出す(敵ごとにJSONを丸ごとコピーしない)
	void SetJsonData(const nlohmann::json& enemyJson)
	{
		m_midProcessFrame = enemyJson["ProcessFrame"]["Mid"].get<int>();
		m_farProcessFrame = enemyJson["ProcessFrame"]["Far"].get<int>();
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

	// 押されて動かされたとき(プレイヤーやボスに押されたとき)に使う。
	// 動かしたあと、壁にめり込んでいたら、その場で全量押し戻す(止まっている敵が壁にめり込まないように)
	void PushTo(const Math::Vector3& newPos);

	// ボス撃破時など、全ての行動より優先してKnockDownにする
	void StartForcedKnockDown();
	bool IsAlive() const { return m_isAlive; }

	// モデルを取得
	const std::shared_ptr<KdModelWork>& GetModelWork() const { return m_spModel; }

	// 描画に使うメッシュのLOD段階を取得(0が最も高精細)
	int GetMeshLod() const { return m_meshLod; }

	// 近いとき(メッシュLODが最も高精細の間)、LODモデルではなく、本来の高精細モデルで描くか
	virtual bool IsUseFullMeshNear() const { return false; }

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

	// ムービー中など、敵に攻撃・移動をさせない間 true にする
	// (true にした瞬間に、出ている攻撃は取り消され、待機に戻る)
	void SetEventHold(bool isHold);

	void SetKnockOutCntFlg(bool isKnockOutCntFlg) { m_isKnockOutCntFlg = isKnockOutCntFlg; }
	bool IsKnockOutCntFlg() const { return m_isKnockOutCntFlg; }

protected:
	void ChangeKnockBack(const std::shared_ptr<KnockBackBase>& _newKnockBack);
	// m_dir の向きへ、体を向ける
	void UpdateRotate();
	// 指定した向き(正規化済み)へ、体を向ける。進む方向と、向く方向を別にしたいときに使う
	void UpdateRotate(const Math::Vector3& faceDir);

	// 指定した向きへ、速度をなめらかに変えながら動く(向きは変えない。向きは UpdateRotate で決める)
	//   moveDir … 動きたい向き(正規化済み。ゼロなら、止まる方向へ減速する)
	//   speed   … 動きたい速さ(1フレームあたり)
	void MoveSmooth(const Math::Vector3& moveDir, float speed, float deltaFrame);

	// 拡縮 → 回転 → 座標 の順で、ワールド行列を作る
	void UpdateWorldMatrix();

	// プレイヤーへ向かう途中で、真正面に味方がいて塞がれているか
	// (m_nearByBumpCache は前フレームのPostUpdateで、グリッドから集めた近くのオブジェクト)
	bool IsBlockedByAlly(const Math::Vector3& toTargetDir, float checkRadius) const;

	// 止まる距離に近づくほど小さくなる速度の倍率(0〜1)。止まる距離と減速を始める距離が同じなら、その内側は0
	static float CalcApproachScale(float dist, float stopDist, float slowDist);

	// 移動を始めてからの加速(m_moveStartSpeed を 0 → 1 に近づける)
	void AccelerateMoveStart(float deltaFrame);

	// 更新頻度の間引き段階
	enum class LodTier { Near, Mid, Far };
	LodTier m_lodTier = LodTier::Near;

	// このフレームで「重い処理」(アニメーション計算)を行うかどうか
	bool m_isDoFullUpdateThisFrame = true;

	// ----- アニメーション名 -----
	static constexpr const char* kAnimIdle = "Idle";
	static constexpr const char* kAnimRun = "Run";
	static constexpr const char* kAnimAttack = "Attack";
	static constexpr const char* kAnimHitSmall = "HitSmall";
	static constexpr const char* kAnimHitBig = "HitBig";
	static constexpr const char* kAnimStandUp = "StandUp";
	static constexpr const char* kAnimKnockDown = "KnockDown";

	// ----- アニメーションのブレンドフレーム(60FPS換算) -----
	static constexpr float kIdleBlend = 5.0f;
	static constexpr float kRunBlend = 3.0f;

	// アニメーション速度の標準値
	static constexpr float kDefaultAnimSpeed = 1.0f;

	// 攻撃のコンボ数を使わない敵(コンボ数・最大数に渡す値)
	static constexpr int kNoCombo = 0;

	// 敵の当たり判定用の半径
	static constexpr float kBumpRadius = 0.7f;

	// これより小さいめり込みは、押し返さない
	static constexpr float kMinOverlap = 0.01f;

	// 1フレームあたりの移動速度
	static constexpr float kMoveSpeed = 0.15f;

	// 「前方に味方がいて塞がれている」と判定する距離
	static constexpr float kBlockCheckRadius = 1.2f;

	// 真正面(内積が高い)にいる味方だけを「道を塞いでいる」とみなす
	static constexpr float kForwardThreshold = 0.8f;

	// MoveSmooth で、速度を変えられる量(1フレームあたり)
	static constexpr float kMoveAccel = 0.012f;

	// 移動開始時の加速(1フレームあたり。足す量と掛ける倍率、上限)
	static constexpr float kMoveStartAccelAdd = 0.01f;
	static constexpr float kMoveStartAccelMul = 1.05f;
	static constexpr float kMoveStartSpeedMax = 1.0f;

	// 壁へのめり込みを、1フレームで押し返す割合(通常 / 体の大きい敵)
	static constexpr float kWallResolveRatio = 0.5f;
	static constexpr float kLargeWallResolveRatio = 1.0f;
	// 押されて動かされた直後の、壁への押し戻しの割合(めり込ませないので、全量)
	static constexpr float kPushWallResolveRatio = 1.0f;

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

	// 座標
	Math::Vector3 m_pos = {};

	// 方向ベクトル
	Math::Vector3 m_dir = {};

	// MoveSmooth の今の速度(1フレームあたりの移動量)
	Math::Vector3 m_velocity = {};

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

	float m_deadFrame = 0.0f;

	// ヒットカウント
	int m_hp = 0;
	// ヒットカウント設定
	int m_hpMax = 0;
	// 生存フラグ
	bool m_isAlive = false;

	// 移動開始時の速度
	float m_moveStartSpeed = 0.0f;

	// 敵管理のポインタ変数
	EnemyManager* m_pEnemyManager = nullptr;

	// ※ ここから下も、派生クラス(Shogun / Ashigaru)が状態の旗を使うので protected のまま

	static constexpr float kMaxDeadFrame = 150.0f;

	// 生成時の高さ(SetPosで上書きされるまでの仮の値)
	static constexpr float kInitHeight = 1.0f;

	// 重力の加速(1フレームあたり)
	static constexpr float kGravityAccel = 0.02f;

	// ノックバック中に「これ以上埋まったら押し返す」しきい値(通常時より緩くする)
	static constexpr float kKnockBackOverlapThreshold = 0.3f;

	// 敵どうしの押し返しを、1フレームで解決する割合
	static constexpr float kBumpResolveRatio = 0.2f;

	// 体がこれより大きい敵は、壁へのめり込みが目立つので、毎フレーム・全量で押し返す
	static constexpr float kLargeBodyScale = 1.0f;

	// LOD切り替えのしきい値(距離の2乗、㎡。sqrtを避けるため2乗のまま比較する)
	static constexpr float kMidDistSq = 35.0f * 35.0f;	// Mid
	static constexpr float kFarDistSq = 50.0f * 50.0f;	// Far、それ以遠も同じFar扱い

	// Mid / Far のとき、何フレームに1回、重い処理を行うか(EnemyData.json)
	int m_midProcessFrame = 1;
	int m_farProcessFrame = 1;

	// 背骨の名前
	// エフェクトの生成位置を決めるために使用する
	static inline const std::string kSpineName = "spine_05";

	// 浮遊(空中コンボ)
	bool  m_isFloating = false;
	float m_floatTimer = 0.0f;       // 残り浮遊フレーム(乱撃を受けるたびに延長される)
	float m_floatBaseY = 0.0f;       // 浮かされた時点の高さ
	static constexpr float kFloatHoldFrame = 50.0f;   // 最後のヒットから浮遊を保つフレーム数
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

	// 乱撃を受けたときのアニメーション
	static constexpr float kFlurryAnimSpeedMin = 4.0f;
	static constexpr float kFlurryAnimSpeedMax = 6.0f;
	static constexpr float kFlurryBlend = 1.0f;
	// 乱撃を受けたとき、位置をずらす最大の幅
	static constexpr float kFlurryShake = 0.1f;

	// 被弾・ノックダウンのアニメーション
	static constexpr float kHitSmallBlend = 0.5f;
	static constexpr float kHitBigBlend = 3.0f;
	static constexpr float kEndFloatStartTime = 4.0f;	// 浮遊が終わるとき、HitBigをこの時間から再生する
	static constexpr float kStandUpBlend = 3.0f;
	static constexpr float kKnockDownBlend = 20.0f;

	// 吹き飛びの初速(上向きなので、重力にマイナスで足す)
	static constexpr float kHeavyLaunchSpeed = 0.3f;	// 重い攻撃(heavy・finish)
	static constexpr float kNormalLaunchSpeed = 0.15f;	// それ以外

	// 倒れたときの砂煙(胸の高さより少し上へ、少し上向きに出す)
	static constexpr const char* kDustEffectName = "DustPuff";
	static constexpr float kDustOffsetY = 0.1f;
	static constexpr float kDustDirY = 0.1f;

	// 死亡時の爆散
	static constexpr const char* kDeathEffectName = "DeathBurst";
	static constexpr float kDeathEffectOffsetY = 0.1f;
	static constexpr float kDeathEffectDirY = 0.2f;

	// 向きを変える速さ
	static constexpr float kTurnMinAngle = 0.1f;	// これ未満の差は回さない(度)
	static constexpr float kTurnMaxAngle = 8.0f;	// 1フレームに回す上限(度)
	static constexpr float kFullCircle = 360.0f;

	bool m_isDustEffect = false;	// ダストエフェクトを出すかどうか

	int m_frameCount = 0;
	int m_mapBumpSlot = 0;
	static constexpr int kMapBumpInterval = 3;

	// プレイヤーとの距離から、描画に使うメッシュのLODを決める
	void UpdateMeshLod(float distSqFromPlayer);

	// メッシュLODの最大段階(0,1,2,3の4段階。3 = LOD4 は板ポリ)
	static constexpr int kMeshLodMax = 3;
	// 段階を上げる(より低ポリにする)距離(m)  [0]=0→1、[1]=1→2、[2]=2→3
	static constexpr float kMeshLodDist[kMeshLodMax] = { 6.0f, 18.0f, 34.0f };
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

	// ムービー中の待機中か(攻撃・移動をしない)
	bool m_isEventHold = false;

	// 待機のまま、アニメーションと落下だけ進める
	void HoldForEvent();

	// 死亡演出が終わったら、リストから消すか(消したくない敵はfalseを返す)
	virtual bool IsRemoveOnDead() const { return true; }

	float m_ditherRate = 0.0f;
	float m_cameraFadeRate = 0.0f;
	// 倒れてから、消え始めるフレーム
	static constexpr float kDitherStartFrame = 90.0f;
};
