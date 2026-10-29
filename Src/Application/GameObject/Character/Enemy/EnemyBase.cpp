#include "EnemyBase.h"

#include "../../Scene/SceneManager.h"

#include "../Player/Player.h"
#include "../../../Action/Attack/Attack.h"

#include "../../../Action/Hit/KnockBack/HeavyKnockBack/HeavyKnockBack.h"
#include "../../../Action/Hit/KnockBack/LightKnockBack/LightKnockBack.h"
#include "../../../Action/Hit/KnockBack/KnockBackManager.h"

#include "../../../Editor/MapEditor/MapEditor.h"

#include "../../../GameSystem/SpriteEffect/SpriteEffectManager.h"

#include "EnemyManager/EnemyManager.h"

#include "AssetManager.h"

#include "../../../main.h"

void EnemyBase::Init()
{
	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_pos.y = 1.0f;

	m_isAlive = true;

	static int s_nextSlot = 0;
	m_mapBumpSlot = s_nextSlot++;

	m_isKnockOutCntFlg = true;
}

void EnemyBase::PreUpdate()
{
	if (!m_isAlive)
	{
		if (m_isHitGround)
		{
			if (m_spKnockBack)
			{
				m_spKnockBack->SetExpired(true);
				m_spKnockBack = nullptr;
			}
			m_deadFrame += Application::Instance().GetDeltaTime() * 60;
		}
	}

	if (!m_isAlive && IsFloatable())
	{
		m_ditherRate = std::clamp((m_deadFrame - kDitherStartFrame) / (kMaxDeadFrame - kDitherStartFrame), 0.0f, 1.0f);
	}

	if (m_deadFrame >= kMaxDeadFrame && IsRemoveOnDead())
	{
		m_isExpired = true;
	}
}

void EnemyBase::Update()
{
	// 強制ノックダウンは全ての行動より優先する
	if (m_isForcedKnockDown)
	{
		UpdateForcedKnockDown();
		return;
	}

	// ====================================================
	// 攻撃を一度だけするフラグ
	// ====================================================
	if (m_isHitAttack)
	{
		if (m_upAnimator->IsAnimationEnd())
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

	if (m_isKnockDown && m_isHitGround)
	{
		if (!m_isDustEffect)
		{
			// 煙のエフェクトを出す(アニメーションの切り替え時に一度だけ)
			if (m_upAnimator->GetAnimationName() != "StandUp")
			{
				// 胸の高さで、体の表面より少し手前に出す
				Math::Vector3 sparkPos = m_pos + Math::Vector3(0.0f, 0.1f, 0.0f);

				// 向き＝プレイヤー側へ、少し上向き
				SpriteEffectManager::Instance().Play("DustPuff", sparkPos, Math::Vector3(0.0f, 0.1f, 0.0f));
			}
			m_isDustEffect = true;
		}
	}

	if (!m_isAlive)
	{
		// 死亡アニメーションがまだ終わっていなければ再生を続ける
		if (!m_upAnimator->IsAnimationEnd())
		{
			UpdateSkeleton();
		}

		m_pos.y -= m_gravity * (Application::Instance().GetDeltaTime() * 60);

		m_gravity += 0.02f * (Application::Instance().GetDeltaTime() * 60);

		return;   // 重力・移動・スタンアップ判定などは行わない
	}

	// ====================================================
	// ボーン計算処理
	// ===================================================
	UpdateSkeleton();

	// ====================================================
	// 
	// ====================================================
	if (m_isKnockDown && m_isHitGround)
	{
		PlayAnimation("StandUp", false, 3);

		if (m_upAnimator->IsAnimationEnd())
		{
			m_isKnockDown = false;
			m_isDustEffect = false;
		}
	}

	// 座標処理
	const float dt = Application::Instance().GetDeltaTime() * 60;

	if (m_isFloating)
	{
		// 浮いている間は重力を掛けない(目標の高さまで上昇し、そこで静止する)
		const float targetY = m_floatBaseY + m_floatHeight;
		if (m_pos.y < targetY)
		{
			const float riseSpeed = m_floatHeight / kFloatRiseFrame;
			m_pos.y = std::min(m_pos.y + riseSpeed * dt, targetY);
		}
		m_gravity = 0.0f;   // 落下速度を溜めない

		m_floatTimer -= dt;
		if (m_floatTimer <= 0.0f)
		{
			EndFloat();

			if (m_isDeathPending)
			{
				Die();   // 保留していた死亡を、浮遊が終わった時点で確定する
			}
		}
	}
	else
	{
		m_pos.y -= m_gravity * dt;
		m_gravity += 0.02f * dt;
	}
}

void EnemyBase::PostUpdate()
{	
	if (m_pos.y <= 0)
	{
		m_pos.y = 0;
		m_isHitGround = (m_gravity >= 0.0f);
	}
	else
	{
		m_isHitGround = false;
	}

	// 浮遊中は地面に接していない扱いにし、地面への吸着もしない
	if (m_isFloating)
	{
		m_isHitGround = false;
	}

	if (m_isHitGround)
	{
		m_gravity = 0.0f;

		if (m_spKnockBack)
		{
			if (m_spKnockBack->IsAction())
			{
				m_spKnockBack->SetExpired(true);
			}
		}
	}

	if (!m_isAlive) return;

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

	if ((m_frameCount + m_mapBumpSlot) % kMapBumpInterval == 0)
	{
		for (auto& mapObj : MapEditor::Instance().GetBumpMapObject())
		{
			mapObj->Intersects(sphere, &retBumpObjList);
		}
	}

	for (auto&& ret : retBumpObjList)
	{
		if (ret.m_overlapDistance < 0.01f) continue;

		float resolveRaito = 0.5f;

		m_pos += ret.m_hitNDir * ret.m_overlapDistance * resolveRaito;
	}
}

void EnemyBase::OnHit(const Math::Vector3& _hitDir, bool _isLastCombo, int _attackType, int dmg)
{
	if (m_isForcedKnockDown) return;
	if (m_wpTarget.expired()) return;
	if (!m_isAlive) return;

	m_dir = m_wpTarget.lock()->GetForWardDir();
	m_dir.Normalize();
	m_dir *= -1;
	UpdateRotate();

	// player->GetLastCombo() / player->GetAttackType() を見に行かず、
	// 引数でそのまま受け取った確定値を使う
	bool isHeavyAttack = (_attackType == Attack::AttackType::heavy || _attackType == Attack::AttackType::finish);

	std::shared_ptr<KnockBackBase> spKnockBack = nullptr;

	m_hp -= dmg;

	// 浮かせ・乱撃(空中コンボ)の判定は、死亡判定より先に行う
	// HPが0でも、空中コンボを続ける
	bool isFloatHit = false;
	if (_attackType == Attack::AttackType::launch && IsFloatable())
	{
		StartFloat();
		isFloatHit = true;
	}
	else if (_attackType == Attack::AttackType::finish && m_isFloating)
	{
		EndFloat();   // 浮遊を終わらせて、以降は通常のノックバック処理へ
	}
	else if (m_isFloating)
	{
		// 浮遊中に受けた攻撃は、ノックバックさせず空中に留める
		// 乱撃なら、浮遊時間も延長する
		if (_attackType == Attack::AttackType::flurry)
		{
			m_floatTimer = kFloatHoldFrame;

			PlayAnimation("HitBig", false, 1, KdRandom::GetFloat(4.0f, 6.0f), 0, true);

			FlurryHitPos();
		}
		isFloatHit = true;
	}

	// 死亡判定
	if (m_hp <= 0)
	{
		if (m_isFloating)
		{
			// 浮遊中は死亡を保留する(攻撃を受け続けられるようにする)
			m_hp = 0;
			m_isDeathPending = true;
		}
		else
		{
			Die();
		}
	}

	// ====================================================
	// 
	// 吹き飛ばす方向
	// 
	// ====================================================
	Math::Vector3 hitDir = _hitDir;
	hitDir.y = 0.0f;

	if (!m_isAttack && !isFloatHit)
	{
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
			PlayAnimation("HitSmall", false, 0.5f, 0, 0, true);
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
			// 最終段だけ、攻撃タイプに応じて吹き飛ばし方を変える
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
	}

	// ====================================================
	// ヒットエフェクト
	// ====================================================

	// 火花はスケルトンの有無に関係なく出す(returnより前に置く)
	{
		// 胸の高さで、体の表面より少し手前に出す
		Math::Vector3 sparkPos = m_pos + Math::Vector3(0.0f, 0.1f, 0.0f);

		// 向き＝プレイヤー側へ、少し上向き
		SpriteEffectManager::Instance().Play("Spark", sparkPos, _hitDir);
	}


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
	UpdateMeshLod(_distSqFromPlayer);

	static const nlohmann::json frame = m_json["ProcessFrame"];
	m_frameCount = _frameCount;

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
	if (!m_spModel) return;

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
	m_upAnimator->AdvanceTime(m_spModel->WorkNodes(), m_animSpeed);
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

void EnemyBase::StartForcedKnockDown()
{
	if (m_isForcedKnockDown) return;

	// 浮遊中に死亡が保留されていた敵は、通常の死亡処理に任せる
	if (m_isDeathPending)
	{
		EndFloat();	// 中でDie()が呼ばれる
		return;
	}

	m_isForcedKnockDown = true;

	if (m_pEnemyManager)
	{
		m_pEnemyManager->AttackTokenRelease(this);
	}

	// ノックバック・浮遊・被弾状態を破棄
	if (m_spKnockBack)
	{
		m_spKnockBack->SetExpired(true);
		m_spKnockBack = nullptr;
	}
	m_isFloating = false;
	m_isHitAttack = false;
	m_isMove = false;
	m_moveStartSpeed = 0.0f;
	m_dir = {};
	m_gravity = 0.0f;

	// 攻撃中なら中断
	CancelAttack();
	m_isAttack = false;

	// 以降は攻撃を受けない(Die()と同じ)
	SetHitType(KdCollider::Type::TypeNone);

	m_animSpeed = 1.0f;
	PlayAnimation("KnockDown", true, 20);
}

void EnemyBase::SetEnemyManager(EnemyManager* pEnemyManager)
{
	if (!pEnemyManager) return;

	m_pEnemyManager = pEnemyManager;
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
		std::shared_ptr<Player> spPlayer = m_wpTarget.lock();

		m_spKnockBack->SetPlayerPos(spPlayer->GetPos());
		m_spKnockBack->SetPlayerForWardDir(spPlayer->GetForWardDir());

		// ノックバック速度は、プレイヤーの現在の攻撃(段)から取得する
		m_spKnockBack->SetSpeed(spPlayer->GetKnockBackSpeed());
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
	Math::Vector3 forward = m_mWorld.Forward();
	forward.Normalize();
	float dot = forward.Dot(toDir);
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

void EnemyBase::StartFloat()
{
	// 進行中のノックバック(水平移動)は打ち切る
	if (m_spKnockBack)
	{
		m_spKnockBack->SetExpired(true);
		m_spKnockBack = nullptr;
	}

	if (m_pEnemyManager)
	{
		m_pEnemyManager->AttackTokenRelease(this);
	}

	if (m_isAttack)
	{
		CancelAttack();
		m_isAttack = false;
	}

	if (!m_isFloating)
	{
		m_floatBaseY = m_pos.y;   // 浮かされる前の高さを覚える
		m_floatHeight = KdRandom::GetFloat(kFloatHeightMin, kFloatHeightMax);
	}

	m_isFloating = true;
	m_floatTimer = kFloatHoldFrame;
	m_isKnockDown = true;         // AIを止め、着地後はStandUpで復帰させる(既存の仕組み)
	m_gravity = 0.0f;

	PlayAnimation("HitBig", false, 3, 0, 0, true);
}

void EnemyBase::EndFloat()
{
	m_isFloating = false;
	m_gravity = 0.0f;
	PlayAnimation("HitBig", false, 3, 4, 0, true);

	if (m_isDeathPending)
	{
		Die();   // 保留していた死亡を確定する
	}
}

void EnemyBase::Die()
{
	m_isAlive = false;
	m_isFloating = false;
	m_isDeathPending = false;
	Clear();
	SetHitType(KdCollider::Type::TypeNone);

	if (m_pEnemyManager)
	{
		m_pEnemyManager->AttackTokenRelease(this);
	}

	Math::Vector3 pos = m_pos;
	pos.y += 0.1f;
	SpriteEffectManager::Instance().Play("DeathBurst", pos, Math::Vector3(0.0f, 0.2f, 0.0f));
}

void EnemyBase::FlurryHitPos()
{
	m_pos +=
	{
		KdRandom::GetFloat(-0.1f, 0.1f),
		KdRandom::GetFloat(-0.1f, 0.1f),
		KdRandom::GetFloat(-0.1f, 0.1f),
	};
}

void EnemyBase::UpdateMeshLod(float distSqFromPlayer)
{
	// 遠くなったら、段階を上げる(より低ポリにする)
	while (m_meshLod < kMeshLodMax)
	{
		const float _dist = kMeshLodDist[m_meshLod];
		if (distSqFromPlayer <= _dist * _dist) { break; }
		++m_meshLod;
	}

	// 近づいたら、段階を下げる(ヒステリシス分だけ手前で戻す)
	while (m_meshLod > 0)
	{
		const float _dist = kMeshLodDist[m_meshLod - 1] - kMeshLodHysteresis;
		if (distSqFromPlayer >= _dist * _dist) { break; }
		--m_meshLod;
	}
}

void EnemyBase::UpdateForcedKnockDown()
{
	// アニメーション
	UpdateSkeleton();

	// 空中にいたら落下させる(接地はPostUpdateで処理される)
	const float dt = Application::Instance().GetDeltaTime() * 60;
	m_pos.y -= m_gravity * dt;
	m_gravity += 0.02f * dt;
}
