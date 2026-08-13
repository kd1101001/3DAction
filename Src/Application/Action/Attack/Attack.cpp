#include "Attack.h"

#include "../../Scene/SceneManager.h"

#include "../../GameObject/Weapon/Sword/Sword.h"

#include "../../GameSystem/Particle/GpuParticleManager.h"


#include "../../main.h"

void Attack::Init()
{
	m_pCollider = std::make_unique<KdCollider>();

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_isExpired = false;
}

void Attack::Update()
{
	if (!m_wpSword.expired())
	{
		m_pos = m_wpSword.lock()->GetTipPos();
		m_wpSword.lock()->AddTrailPoint();
	}

	// 最後の攻撃の場合
	if (m_attackCnt >= m_attackCntMax)
	{
		m_radius = 1.5f;
	}
	else
	{
		m_radius = 1.0f;
	}

	if (m_enableCnt > 0)
	{
		m_enableCnt--;
	}
	else
	{
		// 期限切れ
		m_isExpired = true;
	}
}

void Attack::PostUpdate()
{
	if (m_enableCnt > m_attackEnableTime) return;

	// ====================================================
	// 攻撃判定が有効な区間だけ、刃の軌跡パーティクルを発生させる
	// ====================================================
	if (!m_wpSword.expired())
	{
		//auto sword = m_wpSword.lock();

		//Math::Vector3 tipPos = sword->GetTipPos();
		//Math::Vector3 rootPos = sword->GetRootPos();

		//// 根元～切っ先の間を等間隔にサンプリングして、線状に発生させる
		//// (1点だけだと点にしか見えないため、刃の長さ分を数点に分けて撒く)
		//const int kSampleCount = 6;
		//for (int i = 0; i < kSampleCount; ++i)
		//{
		//	float t = (float)i / (float)(kSampleCount - 1);
		//	Math::Vector3 samplePos = Math::Vector3::Lerp(rootPos, tipPos, t);

		//	GpuParticleManager::Instance().SpawnParticles(
		//		samplePos,
		//		2,									// 1点あたり2粒ずつ
		//		Math::Vector3(0, 0, 0),			// ゆるく上に漂う程度の初速
		//		Math::Vector3(0.6f, 0.85f, 1.0f),	// 刀の軌跡らしい青白い光
		//		0.05f,								// 発生半径(ほぼ刃の位置ピンポイント)
		//		0.5f,								// 寿命は短め(尾を引く程度)
		//		0.25f);								// 粒のサイズ
		//}
	}

	// ====================================================
	// スフィアの設定
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Radius = m_radius;
	sphere.m_type = KdCollider::TypeDamage;

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	//m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	for (auto& obj : SceneManager::Instance().GetDamageObjList())
	{
		// 当たり判定
		if (obj->Intersects(sphere, nullptr))
		{
			// 当たった！！
			obj->OnHit();

			Math::Vector3 knockBackDir = {};
			knockBackDir = obj->GetPos() - m_playerPos;
			knockBackDir.Normalize();

			// 敵を吹き飛ばす方向をセット
			obj->SetDir(knockBackDir);
		}
	}
}

void Attack::DrawDebug()
{
	// 早期リターン
	if (!m_pDebugWire)return;

	m_pDebugWire->Draw();
}
