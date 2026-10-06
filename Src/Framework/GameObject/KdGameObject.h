#pragma once

#include "Component/Component.h"

// ゲーム上に存在するすべてのオブジェクトの基底となるクラス
class KdGameObject : public std::enable_shared_from_this<KdGameObject>
{
public:

	// どのような描画を行うのかを設定するTypeID：Bitフラグで複数指定可能
	enum
	{
		eDrawTypeLit = 1 << 0,
		eDrawTypeUnLit = 1 << 1,
		eDrawTypeBright = 1 << 2,
		eDrawTypeUI = 1 << 3,
		eDrawTypeDepthOfShadow = 1 << 4,
	};

	KdGameObject() {}
	virtual ~KdGameObject() { Release(); }

	// 生成される全てに共通するパラメータに対する初期化のみ
	virtual void Init() {}

	virtual void PreUpdate() {}
	virtual void Update() {}
	virtual void PostUpdate() {}

	// それぞれの状況で描画する関数
	virtual void GenerateDepthMapFromLight() {}
	virtual void PreDraw() {}
	virtual void DrawLit() {}
	virtual void DrawUnLit() {}
	virtual void DrawEffect() {}
	virtual void DrawBright() {}
	virtual void DrawLitInstanced() {}
	virtual void GenerateDepthMapFromLightInstanced() {}
	virtual void DrawLitMDInstanced() {}
	virtual void GenerateDepthMapFromLightMDInstanced() {}
	virtual void DrawSprite() {}
	virtual void DrawDebug();

	// ヒット関数
	virtual void OnHit(){}
	virtual void OnHit(const Math::Vector3& _hitDir) {}
	virtual void OnHit(const Math::Vector3& _hitDir, bool _isLastCombo, int _attackType, int dmg) {}

	virtual void SetAsset(const std::string&) {}

	virtual void SetPos(const Math::Vector3& pos) { m_mWorld.Translation(pos); }
	virtual Math::Vector3 GetPos() const { return m_mWorld.Translation(); }

	// 拡大率を変更する関数
	void SetScale(float scalar);
	virtual void SetScale(const Math::Vector3& scale);
	virtual Math::Vector3 GetScale() const;

	const Math::Matrix& GetMatrix() const { return m_mWorld; }

	virtual void SetExpired(bool isExpired) { m_isExpired = isExpired; }
	virtual bool IsExpired() const { return m_isExpired; }

	virtual bool IsVisible()	const { return false; }
	virtual bool IsRideable()	const { return false; }

	// 押しのけられるか(falseの間は、プレイヤーなどに押されない)
	virtual bool IsPush() const { return true; }

	// 視錐台範囲内に入っているかどうか
	virtual bool CheckInScreen(const DirectX::BoundingFrustum&) const { return false; }

	// カメラからの距離を計算
	virtual void CalcDistSqrFromCamera(const Math::Vector3& camPos);

	float GetDistSqrFromCamera() const { return m_distSqrFromCamera; }

	UINT GetDrawType() const { return m_drawType; }

	// 方向をセット
	virtual void SetDir(const Math::Vector3& _dir) {}

	// 当たり判定の種類
	void SetHitType(const UINT _hitType);

	// 特定の当たり判定タイプを有効/無効にする(m_hitTypeとm_pColliderの両方に反映)
	void SetHitTypeEnable(UINT type, bool enable = true)
	{
		if (enable) { m_hitType |= type; }
		else { m_hitType &= ~type; }

		if (m_pCollider) { m_pCollider->SetEnable(static_cast<int>(type), enable); }
	}
	UINT GetHitType()const { return m_hitType; }

	bool Intersects(const KdCollider::SphereInfo& targetShape, std::list<KdCollider::CollisionResult>* pResults);
	bool Intersects(const KdCollider::BoxInfo& targetBox, std::list<KdCollider::CollisionResult>* pResults);
	bool Intersects(const KdCollider::RayInfo& targetShape, std::list<KdCollider::CollisionResult>* pResults);

protected:

	void Release() {}

	// 描画タイプ・何の描画を行うのかを決める / 最適な描画リスト作成用
	UINT m_drawType = 0;

	// 当たり判定の種類
	UINT m_hitType = KdCollider::Type::TypeNone;

	// カメラからの距離
	float m_distSqrFromCamera = 0;

	// 存在消滅フラグ
	bool m_isExpired = false;

	// 3D空間に存在する機能
	Math::Matrix	m_mWorld;

	// 当たり判定クラス
	std::unique_ptr<KdCollider> m_pCollider = nullptr;

	// デバッグ情報クラス
	std::unique_ptr<KdDebugWireFrame> m_pDebugWire = nullptr;
};
