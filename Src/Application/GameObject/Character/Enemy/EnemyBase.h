#pragma once

#include "../../../../Framework/GameObject/AnimationObject/AnimationObject.h"

class KnockBackBase;
class Player;

class EnemyBase : public AnimationObject
{
public:
	EnemyBase(){}
	~EnemyBase(){}

	virtual void Init()			override;
	virtual void PreUpdate()	override;
	virtual void Update()		override;
	virtual void PostUpdate()	override;
	virtual void OnHit(const Math::Vector3& _hitDir, bool _isLastCombo, int _attackType) override;
	virtual void SetPos(const Math::Vector3& _pos)override
	{
		m_pos = _pos;
	}

	void SetJsonData(const nlohmann::json& attackJson, const nlohmann::json& enemyJson)
	{
		m_attackJson = attackJson;
		m_json = enemyJson;
	}

	void SetHitCnt(const int _hitCnt) { m_hitCntMax = _hitCnt; }

	// プレイヤーとの距離からLOD(更新頻度)を決定する
	void UpdateLod(const float _distSqFromPlayer, const int _frameCount);

	void SetTarget(const std::shared_ptr<Player>& _target)
	{
		m_wpTarget = _target;
	}

	// ボーン計算だけを行う
	void UpdateSkeleton();

	void HitBump(KdCollider::CollisionResult& _ret);

	// モデルを取得
	const std::shared_ptr<KdModelWork>& GetModelWork() const { return m_spModel; }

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
	static constexpr float m_MidDistSq = 20.0f * 20.0f;	// 15m以内：Mid
	static constexpr float m_FarDistSq = 35.0f * 35.0f;	// 30m以内：Far、それ以遠も同じFar扱い

	// 敵の当たり判定用の半径
	static constexpr float m_BumpRadius = 0.7f;
	
	// ノックバック
	std::shared_ptr<KnockBackBase> m_spKnockBack = nullptr;

	// ターゲット情報
	std::weak_ptr<Player> m_wpTarget;
	std::weak_ptr<KdEffekseerObject> m_wpHitEffect;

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

	// 攻撃の Json ファイル変数
	nlohmann::json m_attackJson = {};

	// 重力
	float m_gravity = 0.0f;

	// 回転角度Y
	float m_angle = 0.0f;

	// 攻撃に当たっているか
	bool m_isHitAttack = false;

	// 動いているか
	bool m_isMove = false;
	
	// 地面に触れているか
	bool m_isHitGround = false;
	
	// 倒れているか
	bool m_isKnockDown = false;

	// ヒットカウント
	int m_hitCnt = 0;
	// ヒットカウント設定
	int m_hitCntMax = 0;
	// 生存フラグ
	bool m_isAlive = false;

	// 背骨の名前
	// エフェクトの生成位置を決めるために使用する
	const std::string m_spineName = "spine_05";

	// プレイヤーから止まる距離(この距離まで来たら追跡をやめる)
	static constexpr float m_StopDistance = 1.5f;
	// 減速を開始する距離(この距離を切ったら徐々に速度を落とす)
	static constexpr float m_SlowDownDistance = 1.5f;
	// 「前方に味方がいて塞がれている」と判定する距離
	static constexpr float m_BlockCheckRadius = 1.2f;
	// 真正面(内積が高い)にいる味方だけを「道を塞いでいる」とみなす
	static constexpr float m_ForwardThreshold = 0.8f;

	// 探索範囲カウント
	int m_searchRangeCnt = 0;

	const float m_MoveSpeed = 0.1f;

	// 移動開始時の速度
	float m_moveStartSpeed = 0.0f;
};