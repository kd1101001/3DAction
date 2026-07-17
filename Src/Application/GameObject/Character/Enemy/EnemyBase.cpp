#include "EnemyBase.h"

#include "../../Scene/SceneManager.h"

void EnemyBase::Init()
{
	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_pos.y = 1.0f;
}

void EnemyBase::Update()
{
	// 座標処理
	m_pos.y -= m_gravity;

	m_gravity += 0.02f;

	// ====================================================
	// 行列
	// ====================================================

	// 座標行列
	Math::Matrix mTrans = Math::Matrix::CreateTranslation(m_pos);

	// 行列合成
	m_mWorld = mTrans;
}

void EnemyBase::PostUpdate()
{
	// =========
	// レイ判定
	// =========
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

	// デバッグ
	m_pDebugWire->AddDebugLine(ray.m_pos, ray.m_dir, ray.m_range);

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
	}
}

void EnemyBase::DrawLit()
{
	if (!m_spModel)return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}