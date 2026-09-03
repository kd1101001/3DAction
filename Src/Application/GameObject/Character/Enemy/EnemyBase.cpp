#include "EnemyBase.h"

#include "../../Scene/SceneManager.h"

#include "../Player/Player.h"
#include "../../../Action/Attack/Attack.h"

#include "../../../Action/Hit/KnockBack/HeavyKnockBack/HeavyKnockBack.h"
#include "../../../Action/Hit/KnockBack/LightKnockBack/LightKnockBack.h"
#include "../../../Action/Hit/KnockBack/KnockBackManager.h"

#include "../../../GameSystem/Particle/GpuParticleManager.h"

#include "../../../Editor/MapEditor/MapEditor.h"

#include "AssetManager.h"

#include "../../../main.h"

void EnemyBase::Init()
{
	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_pos.y = 1.0f;

	ASSET_MGR.LoadJson("AttackAnimation", m_attackJson);
	ASSET_MGR.LoadJson("EnemyData", m_json);

	m_isAlive = true;
	m_hitCnt = 0;
}

void EnemyBase::PreUpdate()
{
	if (!m_isAlive)
	{
		//GpuParticleManager::Instance().SpawnParticles(
		//	m_pos, 20, Math::Vector3(0.0, 2.5f, 0.0), Math::Vector3(1.0f, 0.0f, 1.0f),
		//	0.5f, 0.3f, 0.5f, GpuParticleShape::Square
		//);

		if (m_isHitGround)
		{
			m_isExpired = true;
		}
	}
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
			//m_isAttackOnce = false;
		}
	}
	if (m_isHitAttack)
	{
		if (m_animator.IsAnimationEnd())
		{
			m_isHitAttack = false;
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
	// ボーン計算処理
	// ====================================================
	UpdateSkeleton();

	// ====================================================
	// 
	// ====================================================
	if (m_isKnockDown && m_isHitGround)
	{
		PlayAnimation("StandUp", false, 3);

		if (m_animator.IsAnimationEnd())
		{
			m_isKnockDown = false;
		}
	}

	// 座標処理
	m_pos.y -= m_gravity * (Application::Instance().GetDeltaTime() * 60);

	m_gravity += 0.02f * (Application::Instance().GetDeltaTime() * 60);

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
	for (auto& obj : SceneManager::Instance().GetGroundObjList())
	{
		// レイと当たり判定！！
		obj->Intersects(ray, &retRayList);
	}

	// レイに当たったリストから一番近いオブジェクトを探す
	float maxOverLap = 0;
	Math::Vector3 hitPos;
	m_isHitGround = false;

	for (auto& ret : retRayList)
	{
		// レイを遮断しオーバーした長さが一番長いものを探す
		if (maxOverLap < ret.m_overlapDistance)
		{
			// 更新
			maxOverLap = ret.m_overlapDistance;
			hitPos = ret.m_hitPos;
			m_isHitGround = true;
		}
	}

	if (m_isHitGround)
	{
		// 当たっていたら当たった座標をプレイヤー座標にセット
		m_pos = hitPos + Math::Vector3(0, 0.0f, 0);
		m_gravity = 0.0f;

		if (m_spKnockBack)
		{
			if (m_spKnockBack->IsAction())
			{
				m_spKnockBack->SetExpired(true);
			}
		}
	}

	// ====================================================
	// 
	// Farランクかつ間引き対象フレームなら、押し返し判定自体を省略する
	// 
	// ====================================================
	if (m_lodTier == LodTier::Far && !m_isDoFullUpdateThisFrame)
	{
		return;
	}

	// ====================================================
	// 当たり判定：衝突
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Radius = m_BumpRadius;
	sphere.m_sphere.Center.y += m_BumpRadius;
	sphere.m_type = KdCollider::TypeBump;
	std::list<KdCollider::CollisionResult>retBumpList;

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	//m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);

	// ====================================================
	// 全オブジェクトではなく、周囲のグリッドから絞り込んだ相手とだけ判定
	// ====================================================
	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	// スフィアに当たったオブジェクト情報を格納するリスト
	retBumpList = {};
	for (auto& wpObj : m_nearByBumpCache)
	{
		// 相手が既に消滅していればlock()はnullptrを返す)
		std::shared_ptr<KdGameObject> obj = wpObj.lock();
		if (!obj) continue;

		// 自分自身は除外する
		if (obj.get() == this) continue;

		// 当たり判定
		obj->Intersects(sphere, &retBumpList);
	}

	// 無駄なメモリを保持しないため
	//m_nearByBumpCache.clear();

	for (auto& ret : retBumpList)
	{
		// ノックバック中は緩いしきい値、通常時は今まで通りのしきい値を使う
		bool isKnockingBack = (m_spKnockBack && m_gravity < 0.0f);
		float overlapThreshold = isKnockingBack ? m_KnockBackOverlapThreshold : 0.01f;

		// めり込んでいない場合、敵同士の当たり判定をしない
		// 多少のめり込みは許容
		if (ret.m_overlapDistance < overlapThreshold) continue;

		// 静止中の敵は押し返しをしない
		if (!m_isMove && !isKnockingBack) continue;

		HitBump(ret);
	}

	sphere.m_type = KdCollider::TypeBumpObject;
	std::list<KdCollider::CollisionResult>retBumpObjList;
	for (auto& mapObj : MapEditor::Instance().GetMapObject())
	{
		mapObj->Intersects(sphere, &retBumpObjList);
	}

	for (auto&& ret : retBumpObjList)
	{
		if (ret.m_overlapDistance < 0.01f) continue;

		float resolveRaito = 0.5f;

		m_pos += ret.m_hitNDir * ret.m_overlapDistance * resolveRaito;
	}
}

void EnemyBase::OnHit(const Math::Vector3& _hitDir, bool _isLastCombo, int _attackType)
{
	if (m_wpTarget.expired()) return;

	m_dir = m_wpTarget.lock()->GetForWardDir();
	m_dir.Normalize();
	m_dir *= -1;
	UpdateRotate();

	// player->GetLastCombo() / player->GetAttackType() を見に行かず、
	// 引数でそのまま受け取った確定値を使う
	bool isHeavyAttack = (_attackType == Attack::AttackType::heavy);

	std::shared_ptr<KnockBackBase> spKnockBack = nullptr;

	// カウントを増やす
	++m_hitCnt;
	// 
	if (m_hitCnt >= m_hitCntMax)
	{
		m_isAlive = false;
	}

	// ====================================================
	// 
	// 吹き飛ばす方向
	// 
	// ====================================================
	Math::Vector3 hitDir = _hitDir;
	hitDir.y = 0.0f;

	if (!_isLastCombo && m_isAlive)
	{
		spKnockBack = std::make_shared<LightKnockBack>();

		if (_hitDir != Math::Vector3::Zero)
		{
			spKnockBack->SetKnockBackDir(hitDir);
		}

		// ====================================================
		// 
		// 通常ヒットは「怯み」のみ。吹き飛ばさない
		// 
		// ====================================================
		ChangeKnockBack(spKnockBack);
		PlayAnimation("HitSmall", false, 0.5f);
	}
	else
	{
		// 重い攻撃の最終段: 少し上方向を混ぜて吹き飛ばす
		spKnockBack = std::make_shared<HeavyKnockBack>();

		m_gravity = 0.0f;

		// ノックダウンした
		m_isKnockDown = true;

		// ====================================================
		// 
		// 最終段だけ、攻撃タイプに応じて吹き飛ばし方を変える
		// 
		// ====================================================
		if (isHeavyAttack)
		{
			m_gravity -= 0.3f;
		}
		else
		{
			m_gravity -= 0.15f;
		}

		if (_hitDir != Math::Vector3::Zero)
		{
			spKnockBack->SetKnockBackDir(hitDir);
		}

		ChangeKnockBack(spKnockBack);
		PlayAnimation("HitBig", false, 3);
	}

	// ====================================================
	// 
	// パーティクルの生成
	// 
	// ====================================================
	//Math::Vector3 pos = m_pos;
	//pos.y += 1.0f;
	//GpuParticleManager::Instance().SpawnParticles(
	//	pos, 1, Math::Vector3(0.0, 2.5f, 0.0), Math::Vector3(1.0f, 0.0f, 0.0f),
	//	0.1f, 0.3f, 0.5f, GpuParticleShape::Square
	//);

	if (!m_spModel) return;

	// 背骨のノードを取得する
	const KdModelWork::Node* pSpine = m_spModel->FindWorkNode(m_spineName);

	if (!pSpine) return;

	// 背骨のワールド座標を計算する
	Math::Matrix mSpineWorld = pSpine->m_worldTransform * m_mWorld;

	// エフェクトの生成
	m_wpHitEffect = KdEffekseerManager::GetInstance().Play
	(
		"Hit/Enemy/HitEffect.efkefc",
		mSpineWorld.Translation(),
		0.1f
	);

	m_isHitAttack = true;
}

void EnemyBase::UpdateLod(const float _distSqFromPlayer, const int _frameCount)
{
	nlohmann::json frame = m_json["ProcessFrame"];

	if (_distSqFromPlayer < m_MidDistSq)
	{
		m_lodTier = LodTier::Near;
		m_isDoFullUpdateThisFrame = true;
	}
	else if (_distSqFromPlayer < m_FarDistSq)
	{
		m_lodTier = LodTier::Mid;
		m_isDoFullUpdateThisFrame = (_frameCount % frame["Mid"]) == 0;
	}
	else
	{
		m_lodTier = LodTier::Far;
		m_isDoFullUpdateThisFrame = (_frameCount % frame["Far"]) == 0;
	}
}

void EnemyBase::UpdateSkeleton()
{
	// ========================================================
	// 
	// LODによって間引かれたフレームだけスキップする
	// スキップしたフレームは、直前のポーズがそのまま維持される
	// 
	// ========================================================
	if (!m_isDoFullUpdateThisFrame) return;


	// ========================================================
	// 
	// アニメーション更新
	// 
	// ========================================================
	m_animator.AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
	m_spModel->CalcNodeMatrices();
}

void EnemyBase::HitBump(KdCollider::CollisionResult& _ret)
{
	_ret.m_hitDir.y = 0;
	_ret.m_hitDir.Normalize();

	// 補正係数をかけて一気に解決しない
	const float resolveRaito = 0.2f;

	// めり込んだ分だけ、押し返す
	// 座標 += 当たった方向 * ( めり込み距離 * 補正係数 )
	m_pos += _ret.m_hitDir * (_ret.m_overlapDistance * resolveRaito);
}

void EnemyBase::ChangeKnockBack(const std::shared_ptr<KnockBackBase>& _newKnockBack)
{
	if (m_spKnockBack)
	{
		m_spKnockBack->SetExpired(true);
	}
	m_spKnockBack = _newKnockBack;
	m_spKnockBack->SetPos(m_pos);

	if (!m_wpTarget.expired())
	{
		m_spKnockBack->SetPlayerPos(m_wpTarget.lock()->GetPos());
		m_spKnockBack->SetPlayerForWardDir(m_wpTarget.lock()->GetForWardDir());

		// 攻撃の回数（コンボ数）
		int _cnt = m_wpTarget.lock()->GetAttackCnt();

		nlohmann::json _json = m_attackJson["Light"]["KnockBackSpeed"][_cnt];

		if (m_wpTarget.lock()->GetAttackType() == Attack::AttackType::heavy)
		{
			_json = m_attackJson["Heavy"]["KnockBackSpeed"][_cnt];
		}

		m_spKnockBack->SetSpeed(_json);
	}

	KnockBackManager::Instance().AddKnockBack(m_spKnockBack);
}

void EnemyBase::UpdateRotate()
{
	// 向きたい方向
	Math::Vector3 toDir = m_dir;

	// 方向ベクトルがゼロベクトルの場合は回転処理を行わない
	if (m_dir == Math::Vector3::Zero)
	{
		return;
	}

	// 内積を求める（ここから！）
	float dot = m_mWorld.Forward().Dot(toDir);
	//	  ↑cos（なす角）

	// 角度を出す（ラジアン角）
	float angle = acos(dot);

	angle = DirectX::XMConvertToDegrees(angle);

	// 求めた角度が少しでもあるなら
	if (angle >= 0.1)
	{
		if (angle > 8)
		{
			// 回転角度の上限を設定
			angle = 8;
		}

		// 外積：２つのベクトルに対し垂直なベクトルを算出
		Math::Vector3 cross = m_mWorld.Forward().Cross(toDir);

		if (cross.y >= 0)
		{
			// 外積が上を向いている
			m_angle += angle * (Application::Instance().GetDeltaTime() * 60);
			if (m_angle > 360)
			{
				m_angle -= 360;
			}
		}
		else
		{
			// 外積が下を向いている
			m_angle -= angle * (Application::Instance().GetDeltaTime() * 60);
			if (m_angle < -360)
			{
				m_angle += 360;
			}
		}
	}

	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}