#include "EnemyBase.h"

#include "../../Scene/SceneManager.h"

#include "../Player/Player.h"
#include "../../../Action/Attack/Attack.h"

#include "../../../Action/Hit/KnockBack/HeavyKnockBack/HeavyKnockBack.h"
#include "../../../Action/Hit/KnockBack/LightKnockBack/LightKnockBack.h"
#include "../../../Action/Hit/KnockBack/KnockBackManager.h"

#include "AssetManager.h"

void EnemyBase::Init()
{
	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_pos.y = 1.0f;

	ASSET_MGR.LoadJson("AttackAnimation", m_attackJson);
	ASSET_MGR.LoadJson("EnemyData", m_json);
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
	// アニメーション更新(このプロジェクトで最も重い処理の一つ)は
	// LODによって間引かれたフレームだけスキップする。
	// スキップしたフレームは、直前のポーズがそのまま維持される
	// (遠くの敵なので見た目上ほぼ気にならない)
	// ====================================================
	if (m_isDoFullUpdateThisFrame)
	{
		m_animator.AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
		m_spModel->CalcNodeMatrices();
	}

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
	for (auto& obj : SceneManager::Instance().GetGroundObjList())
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
	sphere.m_type = KdCollider::TypeBump;

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	//m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);

	// ====================================================
	// 全オブジェクトではなく、周囲のグリッドから絞り込んだ相手とだけ判定
	// ====================================================
	SceneManager::Instance().GetNearbyBumpObjList(m_pos, m_nearByBumpCache);

	// スフィアに当たったオブジェクト情報を格納するリスト
	retRayList = {};
	for (auto& wpObj : m_nearByBumpCache)
	{
		// 相手が既に消滅していればlock()はnullptrを返す)
		std::shared_ptr<KdGameObject> obj = wpObj.lock();
		if (!obj) { continue; }

		// 自分自身は除外する
		if (obj.get() == this) continue;

		// ノックバック中は当たり判定をしない
		// 挙動がおかしくなるため
		if (m_spKnockBack) continue;

		// 当たり判定
		obj->Intersects(sphere, &retRayList);
	}

	// 無駄なメモリを保持しないため
	//m_nearByBumpCache.clear();

	for (auto& ret : retRayList)
	{
		// めり込んでいない場合、敵同士の当たり判定をしない
		// 多少のめり込みは許容
		if (ret.m_overlapDistance < 0.01f)
		{
			// 以下の処理をスキップ
			continue;
		}

		// 静止中の敵は押し返しをしない
		if (!m_isMove) continue;

		ret.m_hitDir.y = 0;
		ret.m_hitDir.Normalize();

		// 補正係数をかけて一気に解決しない
		const float resolveRaito = 0.2f;

		// めり込んだ分だけ、押し返す
		// 座標 += 当たった方向 * ( めり込み距離 * 補正係数 )
		m_pos += ret.m_hitDir * (ret.m_overlapDistance * resolveRaito);
	}
}

void EnemyBase::OnHit()
{
	// プレイヤーが期限切れは早期リターン
	if (m_wpTarget.expired()) return;

	m_dir = m_wpTarget.lock()->GetForWardDir();
	m_dir.Normalize();
	m_dir *= -1;
	UpdateRotate();

	if (!m_wpTarget.lock()->GetLastCombo())
	{
		ChangeKnockBack(std::make_shared<LightKnockBack>());
		PlayAnimation("HitSmall", false, 3);
	}
	else
	{
		ChangeKnockBack(std::make_shared<HeavyKnockBack>());
		PlayAnimation("HitSmall", false, 3);
	}

	m_isHitAttack = true;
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

	if (!_isLastCombo)
	{
		// ====================================================
		// 通常ヒットは「怯み」のみ。吹き飛ばさない
		// ====================================================
		ChangeKnockBack(std::make_shared<LightKnockBack>());
		PlayAnimation("HitSmall", false, 3);
	}
	else
	{
		// ====================================================
		// 最終段だけ、攻撃タイプに応じて吹き飛ばし方を変える
		// ====================================================
		if (isHeavyAttack)
		{
			// 重い攻撃の最終段: 少し上方向を混ぜて吹き飛ばす
			auto spKnockBack = std::make_shared<HeavyKnockBack>();
			ChangeKnockBack(spKnockBack);

			m_gravity = 0.0f;
			m_gravity -= 0.3f;

			if (_hitDir != Math::Vector3::Zero)
			{
				Math::Vector3 upwardDir = _hitDir;
				upwardDir.y = 0.0f;   // 上方向成分を加えて「少し浮かせる」
				upwardDir.Normalize();
				spKnockBack->SetKnockBackDir(upwardDir);
			}

			PlayAnimation("HitSmall", false, 3);
		}
		else
		{
			// 軽い攻撃の最終段: 水平にまっすぐ吹き飛ばす
			auto spKnockBack = std::make_shared<LightKnockBack>();
			ChangeKnockBack(spKnockBack);

			m_gravity = 0.0f;
			m_gravity -= 0.15f;

			if (_hitDir != Math::Vector3::Zero)
			{
				Math::Vector3 flatDir = _hitDir;
				flatDir.y = 0.0f;
				flatDir.Normalize();
				spKnockBack->SetKnockBackDir(flatDir);
			}

			PlayAnimation("HitSmall", false, 3);
		}
	}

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

		// 数値設定用変数
		float speed = 0.0f, add = 0.0f, max = 0.0f;
		// 攻撃の回数（コンボ数）
		int _cnt = m_wpTarget.lock()->GetAttackCnt();
		// 攻撃データ変数
		nlohmann::json _json = m_attackJson["Light"]["KnockBack"];

		if (m_wpTarget.lock()->GetAttackType() == Attack::AttackType::light)
		{
			nlohmann::json _json = m_attackJson["Light"]["KnockBack"];
		}
		else
		{
			nlohmann::json _json = m_attackJson["Heavy"]["KnockBack"];
		}
		speed = _json["Init"][_cnt];
		add = _json["Add"][_cnt];
		max = _json["Max"][_cnt];

		m_spKnockBack->SetSpeed(speed, add, max);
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
			m_angle += angle;
			if (m_angle > 360)
			{
				m_angle -= 360;
			}
		}
		else
		{
			// 外積が下を向いている
			m_angle -= angle;
			if (m_angle < -360)
			{
				m_angle += 360;
			}
		}
	}

	m_rotYMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(m_angle));
}