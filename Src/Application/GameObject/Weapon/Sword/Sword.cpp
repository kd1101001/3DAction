#include "Sword.h"

#include "../../Character/Player/Player.h"
#include "../../Character/Enemy/Shogun/Shogun.h"

#include "../../../GameSystem/SpriteEffect/SpriteEffectManager.h"
#include "../../../GameSystem/FrustumCuller/FrustumCuller.h"

#include "../../../main.h"

namespace
{
	constexpr float kCullMargin = 1.0f;
}

void Sword::Init()
{
	if (m_isTrailEnable) m_trail.Init();
}

void Sword::Update()
{
	// ========================================================
	// プレイヤーからモデル情報を取得する
	// ========================================================
	std::shared_ptr<KdModelWork> _spModel = nullptr;
	Math::Matrix _mOwnerWorld = Math::Matrix::Identity;

	if (auto _spOwner = m_wpOwner.lock())
	{
		// 持ち主が破棄されたら刀も破棄する(1フレーム遅れを防ぐ)
		if (_spOwner->IsExpired())
		{
			m_isExpired = true;
			return;
		}
		_spModel = _spOwner->GetModel();
		_mOwnerWorld = _spOwner->GetMatrix();
	}

	// --------------------------------------------------------
	// 
	// モデルが存在しない場合は期限フラグを切る
	// 
	// --------------------------------------------------------
	if (!_spModel)
	{
		m_isExpired = true;

		return;
	}

	// 手のボーンは最初の1回だけ検索する
	if (!m_pHandNode)
	{
		m_pHandNode = _spModel->FindNode(m_handBoneName);
		if (!m_pHandNode) { return; }
	}

	// 行列 = ワールド行列(モデル内階層基準) × キャラクター自身のワールド行列
	m_mWorld = m_mOffsetWorld * (m_pHandNode->m_worldTransform * _mOwnerWorld);

	if (!m_isTrailEnable) return;

	// 前のフレームでトレイル点が追加されていなければ、刀先の追跡をやり直す
	if (!m_isTrailAdded) m_isPrevTipValid = false;
	m_isTrailAdded = false;

	// 攻撃の有無に関わらず、毎フレーム経過時間を進める
	// (これが無いと、攻撃が終わった瞬間にトレイルの時間経過が止まってしまう)
	m_trail.Update(Application::Instance().GetDeltaTime());
}

void Sword::DrawLit()
{
	if (m_isInstancedDraw) return;
	// ボーンが見つかるまでは(原点に出てしまうので)描かない
	if (!m_spModel || !m_pHandNode) return;
	if (!FrustumCuller::Instance().IsModelVisible(m_spModel, m_mWorld, kCullMargin)) return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

void Sword::GenerateDepthMapFromLight()
{
	if (m_isInstancedDraw) return;
	if (!m_spModel || !m_pHandNode) return;
	if (!FrustumCuller::Instance().IsModelShadowVisible(m_spModel, m_mWorld, kCullMargin)) return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

void Sword::DrawEffect()
{
	if (!m_isTrailEnable) return;

	const auto& cam = KdShaderManager::Instance().GetCameraCB();

	// Math::Matrix(SimpleMath)はXMMATRIXへ暗黙変換できるため、そのまま乗算できる
	DirectX::XMMATRIX matVP = cam.mView * cam.mProj;

	m_trail.Draw(matVP);
}

void Sword::SetOwner(const std::shared_ptr<AnimationObject>& owner)
{
	m_wpOwner = owner;
}

void Sword::SetParam(const std::string& modelName, const std::string& handBonName, const Math::Matrix& mOffsetWorld)
{
	// 刀のモデル(同じモデルは読み込み済みのものを共有する)
	m_spModel = KdAssets::Instance().m_modeldatas.GetData(ASSET_MGR.GetFilePath(modelName));

	m_handBoneName = handBonName;
	m_pHandNode = nullptr;	// ボーンは次のUpdateで探し直す
	m_mOffsetWorld = mOffsetWorld;
}

Math::Vector3 Sword::GetRootPos() const
{
	// 柄頭(原点)から剣元方向にオフセットした位置をワールド座標へ変換
	// ※どのローカル軸が刃の伸びる方向かはモデル依存のため要確認（下記は仮）
	Math::Vector3 _localTipOffset = { 0.0f, 0.0f, 0.1f };

	return Math::Vector3::Transform(_localTipOffset, m_mWorld);
}

void Sword::AddTrailPoint()
{
	// 攻撃中であることは伝える(刀先の追跡をやり直さないため)
	m_isTrailAdded = true;

	// ヒットストップ中は時間が止まっていて、刀も動かない。
	// 同じ位置の点が毎フレーム増えて、古い点が押し出されるのを防ぐ
	if (Application::Instance().GetDeltaTime() <= 0.0f) return;

	DirectX::XMFLOAT3 tip = GetTipPos();
	DirectX::XMFLOAT3 base = GetRootPos();

	m_trail.AddPoint(tip, base);

	PlayTipEffects();
}

void Sword::PlayTipEffects()
{
	const Math::Vector3 _tip = GetTipPos();
	const float _dt = Application::Instance().GetDeltaTime();

	// 攻撃の最初の1フレームは、位置を記録するだけ
	if (!m_isPrevTipValid)
	{
		m_prevTipPos = _tip;
		m_isPrevTipValid = true;
		m_tipDistAccum = 0.0f;
		return;
	}

	// ヒットストップ中(時間が止まっている間)は何もしない
	if (_dt <= 0.0f) return;

	const Math::Vector3 _prev = m_prevTipPos;
	const Math::Vector3 _delta = _tip - _prev;
	const float _dist = _delta.Length();
	m_prevTipPos = _tip;

	// ゆっくり動いているだけのときは出さない
	if (_dist / _dt < kMinTipSpeed)
	{
		m_tipDistAccum = 0.0f;
		return;
	}

	const Math::Vector3 _dir = _delta / _dist;

	// 2: 刀先の光点(毎フレーム、軌跡の先頭が光って見える)
	SpriteEffectManager::Instance().Play("BladeGlow", _tip, _dir);

	// 1: きらめき(一定距離ごと。前の位置から今の位置までの間に等間隔で置く)
	m_tipDistAccum += _dist;

	int _safety = 0;
	while (m_tipDistAccum >= kGlintInterval && _safety++ < 8)
	{
		m_tipDistAccum -= kGlintInterval;

		const float _t = std::clamp(1.0f - m_tipDistAccum / _dist, 0.0f, 1.0f);
		SpriteEffectManager::Instance().Play("BladeGlint", Math::Vector3::Lerp(_prev, _tip, _t), _dir);
	}

	// 一度に大きく動いた場合の取りこぼしは持ち越さない
	if (m_tipDistAccum >= kGlintInterval) m_tipDistAccum = 0.0f;
}
