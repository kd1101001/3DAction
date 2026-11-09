#pragma once

#include "SlashTrail.h"

class AnimationObject;

class Sword : public KdGameObject
{
public:

	Sword() {}
	~Sword()							override {}
	void Init()							override;
	void Update()						override;
	void DrawLit()						override;
	void GenerateDepthMapFromLight()	override;
	void DrawEffect()					override;

	void SetOwner(const std::shared_ptr<AnimationObject>& owner);
	void SetParam(const std::string& modelName, const std::string& handBonName, const Math::Matrix& mOffsetWorld);
	// 雑魚用: 軌跡を使わない場合はInitより前にfalseにする
	void SetTrailEnable(bool isEnable) { m_isTrailEnable = isEnable; }
	// 軌跡の色(先端 / 根元。a は不透明度)。技が始まるたびに設定する
	void SetTrailColor(const Math::Color& tip, const Math::Color& base) { m_trail.SetColor(tip, base); }

	void SetTipPos(const Math::Vector3& tipPos)
	{
		m_tipPos = tipPos;
	}

	// インスタンシング描画に任せる場合は true(自分ではDrawしない)
	void SetInstancedDraw(bool isInstanced) { m_isInstancedDraw = isInstanced; }
	// ボーンが見つかり、行列が使える状態か
	bool IsReady() const { return m_pHandNode != nullptr; }

	Math::Vector3 GetTipPos() const
	{
		// 柄頭(原点)から剣先方向にオフセットした位置をワールド座標へ変換
		// ※どのローカル軸が刃の伸びる方向かはモデル依存のため要確認（下記は仮）
		return Math::Vector3::Transform(m_tipPos, m_mWorld);
	}
	Math::Vector3 GetRootPos()const;

	// 攻撃中だけ呼ぶ(Attack::PostUpdate()から)
	void AddTrailPoint();

private:
	std::shared_ptr<KdModelData> m_spModel = nullptr;

	std::weak_ptr<AnimationObject> m_wpOwner;

	// プレイヤーの右腕のボーン名
	std::string		m_handBoneName = "";

	Math::Vector3 m_tipPos = { 0.0f, 0.0f, 1.1f };

	// 
	Math::Matrix	m_mOffsetWorld = Math::Matrix::Identity;

	const KdModelWork::Node* m_pHandNode = nullptr;	// 毎フレーム文字列検索しないよう、見つけたノードを覚える
	bool m_isTrailEnable = true;

	// SwordTrailEmitter → SlashTrail(以前の実装をそのまま使用)
	SlashTrail m_trail;

	// 刀先の移動を見て、光点ときらめきを出す(AddTrailPointから呼ばれる)
	void PlayTipEffects();

	Math::Vector3 m_prevTipPos = Math::Vector3::Zero;   // 前フレームの刀先
	bool  m_isPrevTipValid = false;     // m_prevTipPos が使えるか
	bool  m_isTrailAdded = false;       // 直近のフレームでトレイル点を追加したか
	float m_tipDistAccum = 0.0f;        // きらめきを出すための移動距離の貯金

	static constexpr float kGlintInterval = 0.05f;   // きらめきを出す刀先の移動距離(m)
	static constexpr float kMinTipSpeed = 3.0f;    // これ未満の速さでは出さない(m/秒)

	bool m_isInstancedDraw = false;
};