#include "Attack.h"

#include "AssetManager.h"

#include "../../Scene/SceneManager.h"

#include "../../GameObject/Weapon/Sword/Sword.h"

#include "../../GameObject/Camera/TPSCamera/TPSCamera.h"

#include "../../GameSystem/SpriteEffect/SpriteEffectManager.h"
#include "../../GameSystem/Decal/DecalManager.h"

#include "../../main.h"

namespace
{
	// ヒット時のエフェクトを、hitNo発目で出すか(hitsが空なら毎回。-1は最後の1発)
	bool IsFxHit(const std::vector<int>& hits, int hitNo, bool isLastHit)
	{
		if (hits.empty()) return true;

		for (int n : hits)
		{
			if (n == hitNo) return true;
			if (n < 0 && isLastHit) return true;
		}

		return false;
	}
}

void Attack::Init()
{
	m_pCollider = std::make_unique<KdCollider>();

	m_pDebugWire = std::make_unique<KdDebugWireFrame>();

	m_isExpired = false;

	m_hitCntCache = -1;

	m_isAttackSE = false;
}

void Attack::Update()
{
	if (auto spSword = m_wpSword.lock())
	{
		m_pos = spSword->GetTipPos();
		spSword->AddTrailPoint();
	}

	m_offsetPos = m_mPlayerWorld.Forward() * 2.0f * m_boxSize;

	if (!m_isCustomRadius)
	{
		// 最後の攻撃の場合
		if (IsKnockdown())
		{
			m_radius = 2.5f;
		}
		else
		{
			m_radius = 1.0f;
		}
	}

	if (m_attackPath == "SpecialAttack")
	{
		if (m_elapsedFrame >= m_hitStartFrame - 3)
		{
			if (!m_isEffect)
			{
				m_isEffect = true;

				Math::Vector3 pos = m_playerPos + m_offsetPos;
				pos.y += 1.25f;
				m_wpSpecialEffect = KdEffekseerManager::GetInstance().Play
				(
					"Attack/SpecialAttack/SpecialAttackEfk.efkefc",
					pos,
					0.5f,
					1.25f
				);

				if (auto spSpecialEffect = m_wpSpecialEffect.lock())
				{
					Math::Vector3 forward = m_mPlayerWorld.Forward();
					float yAngle = atan2f(forward.x, forward.z);

					spSpecialEffect->SetRotation(Math::Vector3::Up, yAngle);
				}
			}
		}
	}

	if (m_isEffect)
	{
		if (auto spSpecialEffect = m_wpSpecialEffect.lock())
		{
			if (!spSpecialEffect->IsPlaying())
			{
				m_isEffect = false;
			}
		}
	}

	if (m_enableCnt > 0)
	{
		m_enableCnt -= (Application::Instance().GetDeltaTime() * 60);
	}
	else
	{
		// 期限切れ
		m_isExpired = true;
	}

	// 攻撃開始からの経過フレームを加算
	m_elapsedFrame += (Application::Instance().GetDeltaTime() * 60);

	if (!m_hitWindows.empty())
	{
		// 複数ヒット区間モード：区間ごとにSEを1回ずつ鳴らす
		if (m_nextWindowSEIndex < (int)m_hitWindows.size())
		{
			const HitWindow& window = m_hitWindows[m_nextWindowSEIndex];
			float seFrame = (window.seFrame >= 0.0f) ? window.seFrame : window.startFrame;
			const std::string& seName = !window.seName.empty() ? window.seName : m_attackSEName;

			if (m_elapsedFrame >= seFrame)
			{
				if (!seName.empty())
				{
					m_wpAttackSE = KdAudioManager::Instance().Play(seName);
					if (auto se = m_wpAttackSE.lock()) { se->SetVolume(0.08f); }
				}
				++m_nextWindowSEIndex;
			}
		}
	}
	else
	{
		// 単発モード：既存の回数方式のSE再生(今のコードをそのままここへ)
		if (m_attackSEFrame > 0.0f)
		{
			m_attackSEFrame -= Application::Instance().GetDeltaTime() * 60;
			m_isAttackSE = false;
		}

		if (m_elapsedFrame >= m_SEStartFrame)
		{
			if (!m_isAttackSE)
			{
				if (m_attackSENum > 0 && m_attackSEFrame <= 0.0f)
				{
					m_wpAttackSE = KdAudioManager::Instance().Play(m_attackSEName);
					if (auto se = m_wpAttackSE.lock()) { se->SetVolume(0.08f); }
					m_isAttackSE = true;
					--m_attackSENum;
					m_attackSEFrame = 12;
				}
			}
		}
	}

	//bool isLastAttack = false;
	//if (m_type == heavy)
	//{
	//	if (m_attackCnt >= m_attackCntMax)
	//	{ 
	//		isLastAttack = true;
	//	}
	//}

	//if (isLastAttack)
	//{
	//	if (m_elapsedFrame >= m_hitStartFrame)
	//	{
	//		m_wpHeavyAttackGroundEffect = KdEffekseerManager::GetInstance().Play
	//		(
	//			"Attack/HeavyAttack/FlyingSlashBlue.efkefc",
	//			m_pos,
	//			0.75f,
	//		);
	//	}
	//}

	// ====================================================
	// 技ごとのエフェクト(フレーム指定)：技の開始からの経過フレームで出す
	// ====================================================
	while (m_nextFrameFx < (int)m_frameFx.size() && m_elapsedFrame >= m_frameFx[m_nextFrameFx].frame)
	{
		Math::Vector3 _forward = m_mPlayerWorld.Forward();
		_forward.y = 0.0f;
		_forward.Normalize();

		PlayFx(m_frameFx[m_nextFrameFx], m_mPlayerWorld.Translation(), _forward);
		++m_nextFrameFx;
	}

	// 刀に追従するエフェクトを、刀の今の位置・向きに合わせる
	UpdateFollowFx();

	// ====================================================
	// 乱撃：ヒット区間の開始に合わせて、プレイヤーの周りに斬撃を出す
	// ====================================================
	if (m_type == flurry && !m_slashEffect.name.empty() &&
		m_nextWindowEffectIndex < (int)m_hitWindows.size())
	{
		if (m_elapsedFrame >= m_hitWindows[m_nextWindowEffectIndex].startFrame)
		{
			PlaySlashEffects();
			++m_nextWindowEffectIndex;
		}
	}
}

void Attack::PostUpdate()
{
	m_hitFxEnemyCount = 0;

	if (!m_hitWindows.empty())
	{
		// ====================================================
		// 複数ヒット区間モード(乱撃など)
		// ====================================================
		int currentWindowIndex = -1;

		for (size_t i = 0; i < m_hitWindows.size(); ++i)
		{
			const HitWindow& window = m_hitWindows[i];

			if (m_elapsedFrame >= window.startFrame &&
				m_elapsedFrame < window.startFrame + window.hitFrame)
			{
				currentWindowIndex = (int)i;
				break;
			}
		}

		// どの区間にも属していなければ、判定を出さない
		if (currentWindowIndex < 0) return;

		// 区間が切り替わったら、ヒット済み記録をリセットする
		// (同じ相手でも、新しい区間ではもう一度ヒットできるようにするため)
		if (currentWindowIndex != m_lastWindowIndex)
		{
			m_hitObjects.clear();
			m_lastWindowIndex = currentWindowIndex;
		}
	}
	else
	{
		// ====================================================
		// 単発ヒットモード(既存通り)
		// ====================================================
		if (m_elapsedFrame < m_hitStartFrame) return;
		if (m_elapsedFrame >= m_hitStartFrame + m_hitFrame) return;
	}

	if (m_colliderType == ColliderType::sphere)
	{
		SphereCheck();
	}
	else
	{
		BoxCheck();
	}
}

void Attack::DrawDebug()
{
	// 早期リターン
	if (!m_pDebugWire)return;

	m_pDebugWire->Draw();
}

void Attack::SphereCheck()
{
	// ====================================================
	// スフィアの設定
	// ====================================================
	KdCollider::SphereInfo sphere;
	sphere.m_sphere.Center = m_pos;
	sphere.m_sphere.Radius = m_radius;
	sphere.m_type = m_hitType;

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	m_pDebugWire->AddDebugSphere(sphere.m_sphere.Center, sphere.m_sphere.Radius);

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	if (m_isSpecificTarget)
	{
		// 対象が指定されている場合は、その1体だけを判定する
		// (対象が既に消えている場合は何もしない。全オブジェクトを探しに行かない)
		if (auto spTarget = m_wpSpecificTarget.lock())
		{
			// 対象が指定されていれば、その1体だけを判定する
			if (m_hitObjects.count(spTarget.get()) == 0)
			{
				if (spTarget->Intersects(sphere, nullptr))
				{
					OnHit(spTarget);
				}
			}
		}
	}
	else
	{
		// 従来通り、敵のリストから探す
		for (auto& obj : SceneManager::Instance().GetDamageObjList())
		{
			if (m_hitObjects.count(obj.get()) > 0) continue;
			if (obj->Intersects(sphere, nullptr))
			{
				OnHit(obj);
			}
		}
	}
}

void Attack::BoxCheck()
{
	// 最終段より前の区間は小さいボックス
	Math::Vector3 _boxSize = m_boxSize;
	if (m_isEarlyBox && !m_hitWindows.empty() &&
		m_lastWindowIndex < (int)m_hitWindows.size() - 1)
	{
		_boxSize = m_earlyBoxSize;
	}

	// ====================================================
	// ボックスの設定
	// ====================================================
	KdCollider::BoxInfo box;
	if (m_isCustomBoxOffset)
	{
		m_offsetPos = m_customBoxOffset;   // 指定されたオフセットをそのまま使う
	}
	else
	{
		m_offsetPos = m_mPlayerWorld.Forward() * 0.5f * _boxSize;
		m_offsetPos.y += _boxSize.y;
	}
	m_mBoxWorld = m_mPlayerWorld;
	box = KdCollider::BoxInfo(m_hitType, m_mBoxWorld, m_offsetPos, _boxSize, true);

	// ====================================================
	// デバッグワイヤー表示処理
	// ====================================================
	m_pDebugWire->AddDebugBox(m_mBoxWorld, _boxSize, m_offsetPos, true);

	// ====================================================
	// 全オブジェクトとの当たり判定
	// ====================================================
	if (m_isSpecificTarget)
	{
		// 対象が指定されている場合は、その1体だけを判定する
		// (対象が既に消えている場合は何もしない。全オブジェクトを探しに行かない)
		if (auto spTarget = m_wpSpecificTarget.lock())
		{
			// 対象が指定されていれば、その1体だけを判定する
			if (m_hitObjects.count(spTarget.get()) == 0)
			{
				if (spTarget->Intersects(box, nullptr))
				{
					OnHit(spTarget);

					if (!m_isHitStop)
					{
						m_isHitStop = true;
					}
				}
			}
		}
	}
	else
	{
		// 従来通り、敵のリストから探す
		for (auto& obj : SceneManager::Instance().GetDamageObjList())
		{
			if (m_hitObjects.count(obj.get()) > 0) continue;

			if (obj->Intersects(box, nullptr))
			{
				OnHit(obj);

				if (!m_isHitStop)
				{
					m_isHitStop = true;
				}
			}
		}
	}

	if (m_isHitStop)
	{
		if (m_attackCnt != m_hitCntCache)
		{
			if (m_isHitEffectSet)
			{
				// 技のデータで指定されたヒットストップ
				if (m_hitEffect.hitStop > 0.0f)
				{
					Application::Instance().StartHitStop(m_hitEffect.hitStop);
				}
			}
			else if (IsKnockdown())
			{
				Application::Instance().StartHitStop(0.01f);
			}

			m_hitCntCache = m_attackCnt;
			m_isHitStop = false;
		}
	}
}

void Attack::OnHit(const std::shared_ptr<KdGameObject>& obj)
{
	// このAttackインスタンス自身が「最終段かどうか」を確定値として持っている
	// 通常コンボ：m_attackCntで判定
	// 乱撃：複数ヒット区間の、最後の区間にいるかどうかで判定
	bool isLastStep = IsKnockdown();
	bool isLastWindow = m_hitWindows.empty() ||
		(m_lastWindowIndex == (int)m_hitWindows.size() - 1);

	bool isLastCombo;
	if (m_type == flurry)
	{
		isLastCombo = isLastWindow;                // 乱撃：各再生の最後の区間
	}
	else
	{
		isLastCombo = isLastStep && isLastWindow;  // 通常：最終段の、最後のヒット
	}

	// 先に分散方向を計算してから、OnHit()に直接渡す
	Math::Vector3 knockBackDir = obj->GetPos() - m_playerPos;
	knockBackDir.Normalize();

	// Playerの「今の」m_attackCntを見に行かず、
	// このAttack自身が生成された時点の値をそのまま渡す
	obj->OnHit(knockBackDir, isLastCombo, (int)m_type, m_dmg);

	// ヒット済みとして記録
	m_hitObjects.insert(obj.get());

	// ====================================================
	// 技ごとのエフェクト(ヒット時)：何発目かで出すものを選ぶ
	// ====================================================
	if (m_isFxSet && m_hitFxEnemyCount < kMaxHitFxEnemies)
	{
		++m_hitFxEnemyCount;

		if (m_hitFx.empty())
		{
			// ヒット時の指定が無い技は、従来の火花とヒットエフェクトを出す
			SpriteEffectManager::Instance().Play("Spark", obj->GetPos() + Math::Vector3(0.0f, 0.1f, 0.0f), knockBackDir);
			KdEffekseerManager::GetInstance().Play("Hit/Enemy/HitEffect.efkefc", obj->GetPos() + Math::Vector3(0.0f, 1.0f, 0.0f), 0.1f);
		}
		else
		{
			const int _hitTotal = std::max(1, (int)m_hitWindows.size());
			const int _hitNo = m_hitWindows.empty() ? 1 : (m_lastWindowIndex + 1);
			const bool _isLastHit = (_hitNo == _hitTotal);

			for (const FxParam& fx : m_hitFx)
			{
				if (IsFxHit(fx.hits, _hitNo, _isLastHit))
				{
					PlayFx(fx, obj->GetPos(), knockBackDir);
				}
			}
		}
	}

	// ====================================================
	// 攻撃が当たったので、カメラを揺らす
	// 最終段は大きく長め、通常段は控えめに
	// ====================================================
	if (m_isHitEffectSet)
	{
		// 技のデータで指定された演出
		if (m_hitEffect.shake > 0.0f)
		{
			auto spCamera = m_wpCamera.lock();
			spCamera->TriggerShake(m_hitEffect.shake);
		}
		if (m_hitEffect.radialBlurDuration > 0.0f)
		{
			KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(m_hitEffect.radialBlurDuration);
		}
		if (m_hitEffect.chromaticDuration > 0.0f)
		{
			if (m_hitEffect.chromaticStrength > 0.0f)
			{
				KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(m_hitEffect.chromaticDuration, m_hitEffect.chromaticStrength);
			}
			else
			{
				KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(m_hitEffect.chromaticDuration);
			}
		}
		return;
	}

	//if (!m_wpCamera.expired())
	//{
	//	if (m_type == special || m_type == finish)
	//	{
	//		m_wpCamera.lock()->TriggerShake(10.0f);
	//		Application::Instance().StartHitStop(0.1f);
	//		KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(90);
	//		KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(90, 0.15f);
	//		return;
	//	}
	//	if (isLastCombo)
	//	{
	//		m_wpCamera.lock()->TriggerShake(1.5f);
	//		KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(10);
	//		KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(20);
	//	}
	//	else
	//	{
	//		m_wpCamera.lock()->TriggerShake(0.6f);
	//		KdShaderManager::Instance().m_postProcessShader.TriggerHitRadialBlur(5);
	//		KdShaderManager::Instance().m_postProcessShader.TriggerChromaticAberration(10);
	//	}
	//}

	//SpriteEffectManager::Instance().Play("SlashArc", m_pos, Math::Vector3(0.0f, 0.1f, 0.0f));
	//SpriteEffectManager::Instance().Play("ShockRing", m_playerPos, Math::Vector3(0.0f, 0.0f, 0.0f));
	//SpriteEffectManager::Instance().Play("HitFlash", m_pos, Math::Vector3(KdRandom::GetFloat(-1, 1), KdRandom::GetFloat(-1, 1), KdRandom::GetFloat(-1, 1)));
}

void Attack::PlaySlashEffects()
{
	// [最小, 最大]からランダムに選ぶ(最小と最大が同じなら、その値)
	auto _random = [](float minValue, float maxValue)
		{
			return (maxValue > minValue) ? KdRandom::GetFloat(minValue, maxValue) : minValue;
		};

	// プレイヤーの足元の座標(SetMatrixで毎フレーム更新されている)
	const Math::Vector3 _center = m_mPlayerWorld.Translation();

	const int _count = KdRandom::GetInt(m_slashEffect.countMin, std::max(m_slashEffect.countMin, m_slashEffect.countMax));

	for (int _i = 0; _i < _count; ++_i)
	{
		// プレイヤーを中心にした輪の上の、ランダムな位置
		const float _angle = _random(0.0f, DirectX::XM_2PI);
		const float _radius = _random(m_slashEffect.radiusMin, m_slashEffect.radiusMax);

		Math::Vector3 _pos = _center;
		_pos.x += cosf(_angle) * _radius;
		_pos.z += sinf(_angle) * _radius;
		_pos.y += _random(m_slashEffect.heightMin, m_slashEffect.heightMax);

		SpriteEffectManager::Instance().Play(m_slashEffect.name, _pos);
	}
}

void Attack::PlayFx(const FxParam& fx, const Math::Vector3& enemyPos, const Math::Vector3& dir)
{
	// 位置の基準
	Math::Vector3 _pos;
	Math::Vector3 _dir = dir;
	switch (fx.anchor)
	{
	case FxParam::Anchor::Player: _pos = m_mPlayerWorld.Translation(); break;
	case FxParam::Anchor::Tip:
	{
		_pos = m_pos;

		// 向きは根本→先端(刃の延長方向)。炎などはこの向きへ飛ぶ
		if (auto _spSword = m_wpSword.lock())
		{
			const Math::Vector3 _bladeDir = m_pos - _spSword->GetRootPos();
			if (_bladeDir.LengthSquared() > 0.0001f)
			{
				_dir = _bladeDir;
				_dir.Normalize();
			}
		}
		break;
	}
	case FxParam::Anchor::Root:
	{
		// 刀の根本。向きは「根本→先端」にする(炎などが刃に沿って先端へ向かう)
		if (auto _spSword = m_wpSword.lock())
		{
			_pos = _spSword->GetRootPos();

			// m_pos は Update の頭で、刀の先端に更新されている
			const Math::Vector3 _bladeDir = m_pos - _pos;
			if (_bladeDir.LengthSquared() > 0.0001f)
			{
				_dir = _bladeDir;
				_dir.Normalize();
			}
		}
		else
		{
			_pos = m_mPlayerWorld.Translation();
		}
		break;
	}
	default:                      _pos = enemyPos;                     break;
	}

	// ずらしは、プレイヤーの向きに合わせる(右・上・前)
	_pos += m_mPlayerWorld.Right() * fx.offset.x
		+ m_mPlayerWorld.Up() * fx.offset.y
		+ m_mPlayerWorld.Forward() * fx.offset.z;

	switch (fx.kind)
	{
	case FxParam::Kind::Sprite:
	{
		// 名前: namesがあれば出すたびにランダムで1つ
		const std::string& _name = fx.names.empty()
			? fx.name
			: fx.names[KdRandom::GetInt(0, (int)fx.names.size() - 1)];

		// 角度
		std::optional<float> _rotationDeg = std::nullopt;
		switch (fx.rotationMode)
		{
		case FxParam::RotationMode::Fixed:
			_rotationDeg = fx.rotation;
			break;
		case FxParam::RotationMode::Range:
			_rotationDeg = KdRandom::GetFloat(std::min(fx.rotation, fx.rotationMax), std::max(fx.rotation, fx.rotationMax));
			break;
		default:
			break;
		}

		SpriteEffectManager::Instance().Play(_name, _pos, dir, _rotationDeg);
		break;
	}
	case FxParam::Kind::Effekseer:
	{
		std::weak_ptr<KdEffekseerObject> _wpEfk = KdEffekseerManager::GetInstance().Play(fx.name, _pos, fx.scale);

		// 刀に追従させる場合は、位置と向きを毎フレーム UpdateFollowFx が決める
		if (fx.isFollow)
		{
			m_followFx.push_back({ _wpEfk, fx });
			break;
		}

		if (auto _spEfk = _wpEfk.lock())
		{
			// プレイヤーの向きに合わせる(Yawで補正)
			const Math::Vector3 _forward = m_mPlayerWorld.Forward();
			const float _yAngle = atan2f(_forward.x, _forward.z) + DirectX::XMConvertToRadians(fx.yaw);

			_spEfk->SetRotation(Math::Vector3::Up, _yAngle);
		}
		break;
	}

	case FxParam::Kind::Decal:
	{
		const auto _spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(fx.name));
		DecalManager::Instance().AddDecal(_pos, _spTex, fx.scale);
		break;
	}
	}
}

void Attack::UpdateFollowFx()
{
	if (m_followFx.empty()) return;

	auto _spSword = m_wpSword.lock();

	for (auto it = m_followFx.begin(); it != m_followFx.end();)
	{
		auto _spEfk = it->wpEfk.lock();
		const FxParam& _fx = it->fx;

		// 再生が終わった / 止めるフレームに来た / 刀が無い
		const bool _isStop = _fx.stopFrame >= 0.0f && m_elapsedFrame >= _fx.stopFrame;
		if (!_spEfk || _isStop || !_spSword)
		{
			if (_spEfk) _spEfk->StopEffect();
			it = m_followFx.erase(it);
			continue;
		}

		// 刃の向き(根本→先端)。m_pos は Update の頭で先端に更新されている
		const Math::Vector3 _rootPos = _spSword->GetRootPos();
		Math::Vector3 _bladeDir = m_pos - _rootPos;
		if (_bladeDir.LengthSquared() < 0.0001f)
		{
			++it;
			continue;
		}
		_bladeDir.Normalize();

		// 位置: Root なら根本、それ以外は先端。そこからプレイヤーの 右・上・前 へずらす
		Math::Vector3 _pos = (_fx.anchor == FxParam::Anchor::Root) ? _rootPos : m_pos;
		_pos += m_mPlayerWorld.Right() * _fx.offset.x
			+ m_mPlayerWorld.Up() * _fx.offset.y
			+ m_mPlayerWorld.Forward() * _fx.offset.z;

		// 向き: エフェクト側の軸(_fx.axis)を、刃の向きへ回す
		Math::Vector3 _axis = _fx.axis;
		_axis.Normalize();

		Math::Matrix _mRot = Math::Matrix::Identity;
		Math::Vector3 _rotAxis = _axis.Cross(_bladeDir);
		const float _dot = std::clamp(_axis.Dot(_bladeDir), -1.0f, 1.0f);

		if (_rotAxis.LengthSquared() > 0.000001f)
		{
			_rotAxis.Normalize();
			_mRot = Math::Matrix::CreateFromAxisAngle(_rotAxis, acosf(_dot));
		}
		else if (_dot < 0.0f)
		{
			// 真逆: 軸に直交する適当な軸で180度回す
			Math::Vector3 _ortho = (fabsf(_axis.x) < 0.9f) ? Math::Vector3::Right : Math::Vector3::Up;
			_rotAxis = _axis.Cross(_ortho);
			_rotAxis.Normalize();
			_mRot = Math::Matrix::CreateFromAxisAngle(_rotAxis, DirectX::XM_PI);
		}

		// 大きさも行列へ含める(SetWorldMatrix が全体を置き換えるため)
		_spEfk->SetWorldMatrix(Math::Matrix::CreateScale(_fx.scale) * _mRot * Math::Matrix::CreateTranslation(_pos));

		++it;
	}
}

void Attack::StopFollowFx()
{
	for (auto& follow : m_followFx)
	{
		if (auto _spEfk = follow.wpEfk.lock())
		{
			_spEfk->StopEffect();
		}
	}
	m_followFx.clear();
}
