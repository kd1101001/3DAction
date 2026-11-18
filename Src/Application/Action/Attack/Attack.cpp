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
	// 時間(秒) → フレーム数(60fps換算)
	constexpr float kFramePerSecond = 60.0f;

	// 当たり判定
	constexpr float kForwardOffsetScale = 2.0f;			// 球の中心を、プレイヤーの前へずらす倍率(ボックスサイズに掛ける)
	constexpr float kBoxForwardScale = 0.5f;			// ボックスの中心を、プレイヤーの前へずらす倍率
	constexpr float kNormalRadius = 1.0f;				// 球の半径(通常の攻撃)
	constexpr float kKnockdownRadius = 2.5f;			// 球の半径(吹き飛ばす攻撃)

	// ヒットストップ(技のデータで指定されていない場合の、吹き飛ばす攻撃の秒数)
	constexpr float kKnockdownHitStop = 0.01f;

	// SE
	constexpr float kSEVolume = 0.08f;
	constexpr float kSEIntervalFrame = 12.0f;			// 単発モードで、同じSEを連続で鳴らす間隔

	// 必殺技のエフェクト
	constexpr float kSpecialEffectLeadFrame = 3.0f;		// ヒット判定の何フレーム前に出すか
	constexpr float kSpecialEffectHeight = 1.25f;		// 出す高さ(m)
	constexpr float kSpecialEffectScale = 0.5f;
	constexpr float kSpecialEffectSpeed = 1.25f;

	// 刀の根本→先端のベクトルが、これより短ければ「向きなし」として扱う(長さの2乗)
	constexpr float kMinBladeLengthSq = 0.0001f;
	// 回転軸が、これより短ければ「平行」として扱う(長さの2乗)
	constexpr float kMinRotAxisLengthSq = 0.000001f;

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

	// from の向きを to の向きへ回す回転行列(2つとも正規化済み)
	Math::Matrix CreateRotationBetween(const Math::Vector3& from, const Math::Vector3& to)
	{
		Math::Vector3 _rotAxis = from.Cross(to);
		const float _dot = std::clamp(from.Dot(to), -1.0f, 1.0f);

		if (_rotAxis.LengthSquared() > kMinRotAxisLengthSq)
		{
			_rotAxis.Normalize();
			return Math::Matrix::CreateFromAxisAngle(_rotAxis, acosf(_dot));
		}

		if (_dot < 0.0f)
		{
			// 真逆: 軸に直交する適当な軸で180度回す
			const Math::Vector3 _ortho = (fabsf(from.x) < 0.9f) ? Math::Vector3::Right : Math::Vector3::Up;
			_rotAxis = from.Cross(_ortho);
			_rotAxis.Normalize();
			return Math::Matrix::CreateFromAxisAngle(_rotAxis, DirectX::XM_PI);
		}

		// 同じ向き
		return Math::Matrix::Identity;
	}

	// Sprite の名前: names があれば出すたびにランダムで1つ
	const std::string& SelectFxName(const Attack::FxParam& fx)
	{
		if (fx.names.empty()) return fx.name;

		return fx.names[KdRandom::GetInt(0, (int)fx.names.size() - 1)];
	}

	// Sprite の角度(指定がなければ nullopt = プリセットの値)
	std::optional<float> ResolveFxRotation(const Attack::FxParam& fx)
	{
		switch (fx.rotationMode)
		{
		case Attack::FxParam::RotationMode::Fixed:
			return fx.rotation;

		case Attack::FxParam::RotationMode::Range:
			return KdRandom::GetFloat(std::min(fx.rotation, fx.rotationMax), std::max(fx.rotation, fx.rotationMax));

		default:
			return std::nullopt;
		}
	}

	// 経過時間(フレーム換算)。ヒットストップ中は0になる
	float GetFrameDelta()
	{
		return Application::Instance().GetDeltaTime() * kFramePerSecond;
	}
}

//=============================================================================
// 初期化
//=============================================================================

void Attack::Init()
{
	m_upDebugWire = std::make_unique<KdDebugWireFrame>();

	m_isExpired = false;

	m_hitCntCache = -1;

	m_isAttackSE = false;
}

//=============================================================================
// 更新
//=============================================================================

void Attack::Update()
{
	if (auto _spSword = m_wpSword.lock())
	{
		m_pos = _spSword->GetTipPos();
		_spSword->AddTrailPoint();
	}

	m_offsetPos = m_mPlayerWorld.Forward() * kForwardOffsetScale * m_boxSize;

	UpdateRadius();
	UpdateSpecialEffect();

	// ★ 経過フレームの更新は、必殺技エフェクトの判定より後(判定は「前のフレームまでの経過」で行う)
	UpdateTimers();

	UpdateSE();
	UpdateFrameFx();
	UpdateFollowFx();
	UpdateFlurryEffect();
}

void Attack::UpdateRadius()
{
	if (m_isCustomRadius) return;

	// 最後の攻撃は大きく
	m_radius = IsKnockdown() ? kKnockdownRadius : kNormalRadius;
}

void Attack::UpdateSpecialEffect()
{
	// ヒット判定の少し前に、必殺技のエフェクトを出す
	if (m_attackPath == "SpecialAttack" && !m_isEffect && m_elapsedFrame >= m_hitStartFrame - kSpecialEffectLeadFrame)
	{
		m_isEffect = true;

		Math::Vector3 _pos = m_playerPos + m_offsetPos;
		_pos.y += kSpecialEffectHeight;

		m_wpSpecialEffect = KdEffekseerManager::GetInstance().Play(
			"Attack/SpecialAttack/SpecialAttackEfk.efkefc",
			_pos,
			kSpecialEffectScale,
			kSpecialEffectSpeed);

		if (auto _spEffect = m_wpSpecialEffect.lock())
		{
			const Math::Vector3 _forward = m_mPlayerWorld.Forward();
			const float _yAngle = atan2f(_forward.x, _forward.z);

			_spEffect->SetRotation(Math::Vector3::Up, _yAngle);
		}
	}

	// 再生が終わったら、フラグを戻す
	if (m_isEffect)
	{
		if (auto _spEffect = m_wpSpecialEffect.lock())
		{
			if (!_spEffect->IsPlaying())
			{
				m_isEffect = false;
			}
		}
	}
}

void Attack::UpdateTimers()
{
	const float _frameDelta = GetFrameDelta();

	if (m_enableCnt > 0)
	{
		m_enableCnt -= _frameDelta;
	}
	else
	{
		// 期限切れ
		m_isExpired = true;
	}

	// 攻撃開始からの経過フレームを加算
	m_elapsedFrame += _frameDelta;
}

//-----------------------------------------------------------------------------
// SE
//-----------------------------------------------------------------------------

void Attack::UpdateSE()
{
	if (!m_hitWindows.empty())
	{
		UpdateWindowSE();
	}
	else
	{
		UpdateSingleSE();
	}
}

void Attack::UpdateWindowSE()
{
	// 複数ヒット区間モード：区間ごとにSEを1回ずつ鳴らす
	if (m_nextWindowSEIndex >= (int)m_hitWindows.size()) return;

	const HitWindow& _window = m_hitWindows[m_nextWindowSEIndex];
	const float _seFrame = (_window.seFrame >= 0.0f) ? _window.seFrame : _window.startFrame;
	const std::string& _seName = !_window.seName.empty() ? _window.seName : m_attackSEName;

	if (m_elapsedFrame < _seFrame) return;

	if (!_seName.empty())
	{
		PlaySE(_seName);
	}
	++m_nextWindowSEIndex;
}

void Attack::UpdateSingleSE()
{
	// 単発モード：回数方式(間隔を空けて、指定回数だけ鳴らす)
	if (m_attackSEFrame > 0.0f)
	{
		m_attackSEFrame -= GetFrameDelta();
		m_isAttackSE = false;
	}

	if (m_elapsedFrame < m_SEStartFrame) return;
	if (m_isAttackSE) return;
	if (m_attackSENum <= 0 || m_attackSEFrame > 0.0f) return;

	PlaySE(m_attackSEName);
	m_isAttackSE = true;
	--m_attackSENum;
	m_attackSEFrame = kSEIntervalFrame;
}

void Attack::PlaySE(const std::string& seName)
{
	m_wpAttackSE = KdAudioManager::Instance().Play(seName);

	if (auto _spSE = m_wpAttackSE.lock())
	{
		_spSE->SetVolume(kSEVolume);
	}
}

//-----------------------------------------------------------------------------
// エフェクト(技ごと・乱撃)
//-----------------------------------------------------------------------------

void Attack::UpdateFrameFx()
{
	// 技の開始からの経過フレームで出す(早い順に並んでいる)
	while (m_nextFrameFx < (int)m_frameFx.size() && m_elapsedFrame >= m_frameFx[m_nextFrameFx].frame)
	{
		Math::Vector3 _forward = m_mPlayerWorld.Forward();
		_forward.y = 0.0f;
		_forward.Normalize();

		PlayFx(m_frameFx[m_nextFrameFx], m_mPlayerWorld.Translation(), _forward);
		++m_nextFrameFx;
	}
}

void Attack::UpdateFlurryEffect()
{
	// 乱撃：ヒット区間の開始に合わせて、プレイヤーの周りに斬撃を出す
	if (m_type != flurry || m_slashEffect.name.empty()) return;
	if (m_nextWindowEffectIndex >= (int)m_hitWindows.size()) return;
	if (m_elapsedFrame < m_hitWindows[m_nextWindowEffectIndex].startFrame) return;

	PlaySlashEffects();
	++m_nextWindowEffectIndex;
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
		if (_bladeDir.LengthSquared() < kMinBladeLengthSq)
		{
			++it;
			continue;
		}
		_bladeDir.Normalize();

		// 位置: Root なら根本、それ以外は先端。そこからプレイヤーの 右・上・前 へずらす
		const Math::Vector3 _pos = OffsetByPlayer((_fx.anchor == FxParam::Anchor::Root) ? _rootPos : m_pos, _fx.offset);

		// 向き: エフェクト側の軸(_fx.axis)を、刃の向きへ回す
		Math::Vector3 _axis = _fx.axis;
		_axis.Normalize();
		const Math::Matrix _mRot = CreateRotationBetween(_axis, _bladeDir);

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

//=============================================================================
// 当たり判定
//=============================================================================

void Attack::PostUpdate()
{
	m_hitFxEnemyCount = 0;

	if (!UpdateHitWindow()) return;

	if (m_colliderType == ColliderType::sphere)
	{
		SphereCheck();
	}
	else
	{
		BoxCheck();
	}
}

bool Attack::UpdateHitWindow()
{
	// 単発ヒットモード
	if (m_hitWindows.empty())
	{
		return m_elapsedFrame >= m_hitStartFrame && m_elapsedFrame < m_hitStartFrame + m_hitFrame;
	}

	// 複数ヒット区間モード(乱撃など)
	int _currentWindowIndex = -1;

	for (int n = 0; n < (int)m_hitWindows.size(); ++n)
	{
		const HitWindow& _window = m_hitWindows[n];

		if (m_elapsedFrame >= _window.startFrame &&
			m_elapsedFrame < _window.startFrame + _window.hitFrame)
		{
			_currentWindowIndex = n;
			break;
		}
	}

	// どの区間にも属していなければ、判定を出さない
	if (_currentWindowIndex < 0) return false;

	// 区間が切り替わったら、ヒット済み記録をリセットする
	// (同じ相手でも、新しい区間ではもう一度ヒットできるようにするため)
	if (_currentWindowIndex != m_lastWindowIndex)
	{
		m_hitObjects.clear();
		m_lastWindowIndex = _currentWindowIndex;
	}

	return true;
}

void Attack::DrawDebug()
{
	if (!m_upDebugWire) return;

	m_upDebugWire->Draw();
}

template<class Info>
bool Attack::HitTargets(Info& info)
{
	bool _isHit = false;

	if (m_isSpecificTarget)
	{
		// 対象が指定されている場合は、その1体だけを判定する
		// (対象が既に消えている場合は何もしない。全オブジェクトを探しに行かない)
		if (auto _spTarget = m_wpSpecificTarget.lock())
		{
			if (m_hitObjects.count(_spTarget.get()) == 0 && _spTarget->Intersects(info, nullptr))
			{
				OnHit(_spTarget);
				_isHit = true;
			}
		}

		return _isHit;
	}

	// 敵のリストから探す
	for (auto& spObj : SceneManager::Instance().GetDamageObjList())
	{
		if (m_hitObjects.count(spObj.get()) > 0) continue;

		if (spObj->Intersects(info, nullptr))
		{
			OnHit(spObj);
			_isHit = true;
		}
	}

	return _isHit;
}

void Attack::SphereCheck()
{
	KdCollider::SphereInfo _sphere;
	_sphere.m_sphere.Center = m_pos;
	_sphere.m_sphere.Radius = m_radius;
	_sphere.m_type = m_hitType;

	// デバッグワイヤー表示
	m_upDebugWire->AddDebugSphere(_sphere.m_sphere.Center, _sphere.m_sphere.Radius);

	HitTargets(_sphere);
}

Math::Vector3 Attack::GetCurrentBoxSize() const
{
	// 最終段より前の区間は小さいボックス
	if (m_isEarlyBox && !m_hitWindows.empty() &&
		m_lastWindowIndex < (int)m_hitWindows.size() - 1)
	{
		return m_earlyBoxSize;
	}

	return m_boxSize;
}

void Attack::BoxCheck()
{
	const Math::Vector3 _boxSize = GetCurrentBoxSize();

	// ボックスの中心位置
	if (m_isCustomBoxOffset)
	{
		m_offsetPos = m_customBoxOffset;   // 指定されたオフセットをそのまま使う
	}
	else
	{
		m_offsetPos = m_mPlayerWorld.Forward() * kBoxForwardScale * _boxSize;
		m_offsetPos.y += _boxSize.y;
	}
	m_mBoxWorld = m_mPlayerWorld;

	KdCollider::BoxInfo _box(m_hitType, m_mBoxWorld, m_offsetPos, _boxSize, true);

	// デバッグワイヤー表示
	m_upDebugWire->AddDebugBox(m_mBoxWorld, _boxSize, m_offsetPos, true);

	if (HitTargets(_box))
	{
		m_isHitStop = true;
	}

	UpdateHitStop();
}

void Attack::UpdateHitStop()
{
	if (!m_isHitStop) return;

	// 同じ攻撃段では、1回だけヒットストップを出す
	if (m_attackCnt == m_hitCntCache) return;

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
		Application::Instance().StartHitStop(kKnockdownHitStop);
	}

	m_hitCntCache = m_attackCnt;
	m_isHitStop = false;
}

//=============================================================================
// ヒット時
//=============================================================================

void Attack::OnHit(const std::shared_ptr<KdGameObject>& obj)
{
	// このAttackインスタンス自身が「最終段かどうか」を確定値として持っている
	// 通常コンボ：最終段の、最後のヒット
	// 乱撃：各再生の、最後の区間
	const bool _isLastWindow = m_hitWindows.empty() ||
		(m_lastWindowIndex == (int)m_hitWindows.size() - 1);

	const bool _isLastCombo = (m_type == flurry) ? _isLastWindow : (IsKnockdown() && _isLastWindow);

	// 先に吹き飛ばす向きを計算してから、OnHit()に直接渡す
	Math::Vector3 _knockBackDir = obj->GetPos() - m_playerPos;
	_knockBackDir.Normalize();

	// Playerの「今の」m_attackCntを見に行かず、
	// このAttack自身が生成された時点の値をそのまま渡す
	obj->OnHit(_knockBackDir, _isLastCombo, (int)m_type, m_dmg);

	// ヒット済みとして記録
	m_hitObjects.insert(obj.get());

	// ヒット数のカウントなど
	if (m_onHit) { m_onHit(); }

	PlayHitFx(obj, _knockBackDir);
	ApplyHitEffect();
}

void Attack::PlayHitFx(const std::shared_ptr<KdGameObject>& obj, const Math::Vector3& knockBackDir)
{
	// 技のデータが渡されていない(ボスなど)、または今フレームの上限に達した
	if (!m_isFxSet || m_hitFxEnemyCount >= kMaxHitFxEnemies) return;

	++m_hitFxEnemyCount;

	if (m_hitFx.empty())
	{
		// ヒット時の指定が無い技は、従来の火花とヒットエフェクトを出す
		SpriteEffectManager::Instance().Play("Spark", obj->GetPos() + Math::Vector3(0.0f, 0.1f, 0.0f), knockBackDir);
		KdEffekseerManager::GetInstance().Play("Hit/Enemy/HitEffect.efkefc", obj->GetPos() + Math::Vector3(0.0f, 1.0f, 0.0f), 0.1f);
		return;
	}

	// 何発目か(複数区間なら何区間目か)で、出すものを選ぶ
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

void Attack::ApplyHitEffect()
{
	// 技のデータで指定された演出(指定がなければ何もしない)
	if (!m_isHitEffectSet) return;

	if (m_hitEffect.shake > 0.0f)
	{
		if (auto _spCamera = m_wpCamera.lock())
		{
			_spCamera->TriggerShake(m_hitEffect.shake);
		}
	}

	auto& _postProcess = KdShaderManager::Instance().m_postProcessShader;

	if (m_hitEffect.radialBlurDuration > 0.0f)
	{
		_postProcess.TriggerHitRadialBlur(m_hitEffect.radialBlurDuration);
	}

	if (m_hitEffect.chromaticDuration > 0.0f)
	{
		if (m_hitEffect.chromaticStrength > 0.0f)
		{
			_postProcess.TriggerChromaticAberration(m_hitEffect.chromaticDuration, m_hitEffect.chromaticStrength);
		}
		else
		{
			_postProcess.TriggerChromaticAberration(m_hitEffect.chromaticDuration);
		}
	}
}

//=============================================================================
// エフェクトを出す
//=============================================================================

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

	for (int n = 0; n < _count; ++n)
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

Math::Vector3 Attack::OffsetByPlayer(const Math::Vector3& base, const Math::Vector3& offset) const
{
	return base
		+ m_mPlayerWorld.Right() * offset.x
		+ m_mPlayerWorld.Up() * offset.y
		+ m_mPlayerWorld.Forward() * offset.z;
}

Math::Vector3 Attack::ResolveFxPos(const FxParam& fx, const Math::Vector3& enemyPos) const
{
	Math::Vector3 _base = enemyPos;

	switch (fx.anchor)
	{
	case FxParam::Anchor::Player:
		_base = m_mPlayerWorld.Translation();
		break;

	case FxParam::Anchor::Tip:
		_base = m_pos;
		break;

	case FxParam::Anchor::Root:
		// 刀の根本(刀が無ければプレイヤーの足元)
		if (auto _spSword = m_wpSword.lock())
		{
			_base = _spSword->GetRootPos();
		}
		else
		{
			_base = m_mPlayerWorld.Translation();
		}
		break;

	default:
		break;
	}

	return OffsetByPlayer(_base, fx.offset);
}

void Attack::PlayFx(const FxParam& fx, const Math::Vector3& enemyPos, const Math::Vector3& dir)
{
	const Math::Vector3 _pos = ResolveFxPos(fx, enemyPos);

	switch (fx.kind)
	{
	case FxParam::Kind::Sprite:		PlaySpriteFx(fx, _pos, dir);	break;
	case FxParam::Kind::Effekseer:	PlayEffekseerFx(fx, _pos);		break;
	case FxParam::Kind::Decal:		PlayDecalFx(fx, _pos);			break;
	}
}

void Attack::PlaySpriteFx(const FxParam& fx, const Math::Vector3& pos, const Math::Vector3& dir)
{
	SpriteEffectManager::Instance().Play(SelectFxName(fx), pos, dir, ResolveFxRotation(fx));
}

void Attack::PlayEffekseerFx(const FxParam& fx, const Math::Vector3& pos)
{
	std::weak_ptr<KdEffekseerObject> _wpEfk = KdEffekseerManager::GetInstance().Play(fx.name, pos, fx.scale);

	// 刀に追従させる場合は、位置と向きを毎フレーム UpdateFollowFx が決める
	if (fx.isFollow)
	{
		m_followFx.push_back({ _wpEfk, fx });
		return;
	}

	if (auto _spEfk = _wpEfk.lock())
	{
		// プレイヤーの向きに合わせる(Yawで補正)
		const Math::Vector3 _forward = m_mPlayerWorld.Forward();
		const float _yAngle = atan2f(_forward.x, _forward.z) + DirectX::XMConvertToRadians(fx.yaw);

		_spEfk->SetRotation(Math::Vector3::Up, _yAngle);
	}
}

void Attack::PlayDecalFx(const FxParam& fx, const Math::Vector3& pos)
{
	const auto _spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(fx.name));
	DecalManager::Instance().AddDecal(pos, _spTex, fx.scale);
}
