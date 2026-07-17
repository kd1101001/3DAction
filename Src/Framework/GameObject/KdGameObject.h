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
	virtual void DrawSprite() {}
	virtual void DrawDebug();

	// ヒット関数
	virtual void OnHit(){}

	virtual void SetAsset(const std::string&) {}

	virtual void SetPos(const Math::Vector3& pos) { m_mWorld.Translation(pos); }
	virtual Math::Vector3 GetPos() const { return m_mWorld.Translation(); }

	// 拡大率を変更する関数
	void SetScale(float scalar);
	virtual void SetScale(const Math::Vector3& scale);
	virtual Math::Vector3 GetScale() const;

	const Math::Matrix& GetMatrix() const { return m_mWorld; }

	virtual bool IsExpired() const { return m_isExpired; }

	virtual bool IsVisible()	const { return false; }
	virtual bool IsRideable()	const { return false; }

	// 視錐台範囲内に入っているかどうか
	virtual bool CheckInScreen(const DirectX::BoundingFrustum&) const { return false; }

	// カメラからの距離を計算
	virtual void CalcDistSqrFromCamera(const Math::Vector3& camPos);

	float GetDistSqrFromCamera() const { return m_distSqrFromCamera; }

	UINT GetDrawType() const { return m_drawType; }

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

	//====================================================
	// コンポーネント関連
	//====================================================

	// コンポーネントを追加する(TはComponentを継承している必要がある)
	template<typename T, typename... Args>
	std::shared_ptr<T> AddComponent(Args&&... _args)
	{
		static_assert(std::is_base_of<Component, T>::value, "T must inherit Component");

		auto spComponent = std::make_shared<T>(std::forward<Args>(_args)...);
		spComponent->SetOwner(this);
		spComponent->Init();

		m_spComponents.push_back(spComponent);

		return spComponent;
	}

	// 指定した型のコンポーネントを取得する(無ければnullptr)
	template<typename T>
	std::shared_ptr<T> GetComponent() const
	{
		for (auto&& spComponent : m_spComponents)
		{
			auto spCasted = std::dynamic_pointer_cast<T>(spComponent);
			if (spCasted) { return spCasted; }
		}
		return nullptr;
	}

	// 指定した型のコンポーネントを全て取得する
	template<typename T>
	std::vector<std::shared_ptr<T>> GetComponents() const
	{
		std::vector<std::shared_ptr<T>> result;

		for (auto&& spComponent : m_spComponents)
		{
			auto spCasted = std::dynamic_pointer_cast<T>(spComponent);
			if (spCasted) { result.push_back(spCasted); }
		}
		return result;
	}

	// 指定した型のコンポーネントを削除する(最初に見つかった1つだけ)
	template<typename T>
	void RemoveComponent()
	{
		for (auto it = m_spComponents.begin(); it != m_spComponents.end(); ++it)
		{
			if (std::dynamic_pointer_cast<T>(*it))
			{
				m_spComponents.erase(it);
				return;
			}
		}
	}

private:
	// 保有しているコンポーネントのリスト
	std::vector<std::shared_ptr<Component>> m_spComponents;

protected:

	//==========================================================================
	// 保持している全コンポーネントの対応関数を、継承先から必要な時だけ呼び出す
	// (使いたいタイミングで、継承先のUpdate()やDrawLit()などから呼ぶ)
	//==========================================================================
	void PreUpdateComponents()	{ for (auto&& c : m_spComponents) { if (!c->IsExpired()) c->PreUpdate(); } }
	void UpdateComponents()		{ for (auto&& c : m_spComponents) { if (!c->IsExpired()) c->Update(); } }
	void PostUpdateComponents() { for (auto&& c : m_spComponents) { if (!c->IsExpired()) c->PostUpdate(); } }

	void PreDrawComponents()	{ for (auto&& c : m_spComponents) { if (!c->IsExpired()) c->PreDraw(); } }
	void DrawLitComponents()	{ for (auto&& c : m_spComponents) { if (!c->IsExpired()) c->DrawLit(); } }
	void DrawUnLitComponents()	{ for (auto&& c : m_spComponents) { if (!c->IsExpired()) c->DrawUnLit(); } }
	void DrawEffectComponents() { for (auto&& c : m_spComponents) { if (!c->IsExpired()) c->DrawBright(); } }
	void DrawSpriteComponents() { for (auto&& c : m_spComponents) { if (!c->IsExpired()) c->DrawSprite(); } }
	void DrawDebugComponents()	{ for (auto&& c : m_spComponents) { if (!c->IsExpired()) c->DrawDebug(); } }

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
