#include "EnemyBase.h"

#include "../../Scene/SceneManager.h"

#include "../Player/Player.h"
#include "../../../Action/Attack/Attack.h"

#include "../../../Action/Hit/KnockBack/UpwardKnockBack/UpwardKnockBack.h"
#include "../../../Action/Hit/KnockBack/HeavyKnockBack/HeavyKnockBack.h"
#include "../../../Action/Hit/KnockBack/KnockBackManager.h"

void EnemyBase::Init()
{
	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_pos.y = 1.0f;
}

void EnemyBase::Update()
{
	// ====================================================
	// 攻撃を一度だけするフラグ
	// ====================================================
	if (!m_wpTarget.expired())
	{
		if (!m_wpTarget.lock()->GetAttack())
		{
			m_isAttackOnce = false;
		}
	}

	// ====================================================
	// ノックバックが期限切れなら nullptr
	// ====================================================
	if (m_spKnockBack)
	{
		if (m_spKnockBack->IsExpired())
		{
			m_spKnockBack = nullptr;
		}
	}

	// ====================================================
	// アニメーション更新処理：ノードの行列処理
	// ====================================================
	m_animator.AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
	m_spModel->CalcNodeMatrices();

	// 座標処理
	m_pos.y -= m_gravity;

	m_gravity += 0.02f;

	// ====================================================
	// 行列
	// ====================================================

	// 座標行列
	Math::Matrix mTrans = Math::Matrix::CreateTranslation(m_pos);

	// 行列合成
	m_mWorld = m_rotYMat * mTrans;
}

void EnemyBase::PostUpdate()
{
	// ====================================================
	// 当たり判定：レイ
	// ====================================================
	// レイ判定用の変数を作成
	KdCollider::RayInfo ray;
	// レイの発射位置を設定
	ray.m_pos = m_pos;
	//// 足元からの位置にする
	//ray.m_pos.y += 0.5f;
	// 段差の許容範囲
	float enableStepHigh = 0.2f;
	ray.m_pos.y += enableStepHigh;
	// レイの発射方向を設置
	ray.m_dir = { 0,-1,0 };
	// レイの長さを設定
	ray.m_range = m_gravity + enableStepHigh;
	// 当たり判定をしたいタイプを設定
	ray.m_type = KdCollider::TypeGround;

	// ====================================================
	// デバッグワイヤー：レイ
	// ====================================================
	//m_pDebugWire->AddDebugLine(ray.m_pos, ray.m_dir, ray.m_range);

	// レイに当たったオブジェクト情報を格納するリスト
	std::list<KdCollider::CollisionResult>retRayList;

	// 全オブジェクトと当たり判定を行う
	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		// レイと当たり判定！！
		obj->Intersects(ray, &retRayList);
	}

	// レイに当たったリストから一番近いオブジェクトを探す
	float maxOverLap = 0;
	Math::Vector3 hitPos;
	bool isHit = false;

	for (auto& ret : retRayList)
	{
		// レイを遮断しオーバーした長さが一番長いものを探す
		if (maxOverLap < ret.m_overlapDistance)
		{
			// 更新
			maxOverLap = ret.m_overlapDistance;
			hitPos = ret.m_hitPos;
			isHit = true;
		}
	}

	if (isHit)
	{
		// 当たっていたら当たった座標をプレイヤー座標にセット
		m_pos = hitPos + Math::Vector3(0, 0.0f, 0);
		m_gravity = 0.0f;

		if (m_spKnockBack)
		{
			if (m_spKnockBack->isAction())
			{
				m_spKnockBack->SetExpired(true);
			}
		}
	}

	// ====================================================
	// 当たり判定：衝突
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Radius = 1.2f;
	sphere.m_type = KdCollider::TypeBump;

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	//m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	// スフィアに当たったオブジェクト情報を格納するリスト
	retRayList = {};
	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		// 自分自身は除外する
		if (obj.get() == this) continue;

		// ノックバック中は当たり判定をしない
		// 挙動がおかしくなるため
		if (m_spKnockBack) continue;

		// 当たり判定
		obj->Intersects(sphere, &retRayList);
	}

	for (auto& ret : retRayList)
	{
		// めり込んでいない場合、敵同士の当たり判定をしない
		// 多少のめり込みは許容
		if (ret.m_overlapDistance < 0.01f)
		{
			// 以下の処理をスキップ
			continue;
		}

		ret.m_hitDir.y = 0;
		ret.m_hitDir.Normalize();

		// 補正係数をかけて一気に解決しない
		const float resolveRaito = 0.2f;

		// めり込んだ分だけ、押し返す
		// 座標 += 当たった方向 * ( めり込み距離 * 補正係数 )
		m_pos += ret.m_hitDir * (ret.m_overlapDistance * resolveRaito);
	}
}

void EnemyBase::DrawLit()
{
	if (!m_spModel) return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

void EnemyBase::OnHit()
{
	if (m_isAttackOnce) return;

	if (m_wpTarget.lock()->GetAttackType() == Attack::light)
	{
		ChangeKnockBack(std::make_shared<UpwardKnockBack>());
	}
	else
	{
		Math::Vector3 pos = {};
		if (!m_wpTarget.expired())
		{
			pos = m_wpTarget.lock()->GetPos();
		}

		auto spHeavy = std::make_shared<HeavyKnockBack>();
		spHeavy->SetAttackPos(pos);
		ChangeKnockBack(spHeavy);
	}

	m_isAttackOnce = true;
}

void EnemyBase::ChangeKnockBack(const std::shared_ptr<KnockBackBase>& _newKnockBack)
{
	if (m_spKnockBack)
	{
		m_spKnockBack->SetExpired(true);
	}
	m_spKnockBack = _newKnockBack;
	m_spKnockBack->SetPos(m_pos);
	KnockBackManager::Instance().AddKnockBack(m_spKnockBack);

	m_gravity = 0.0f;
}