#include "Sword.h"

#include "AssetManager.h"

#include "../../Character/Player/Player.h"
#include "../../Character/Enemy/Boss/Boss.h"

#include "../../../main.h"

void Sword::Init()
{
	m_trail.Init();
}

void Sword::Update()
{
	// ========================================================
	// プレイヤーからモデル情報を取得する
	// ========================================================
	std::shared_ptr<KdModelWork>spModel = nullptr;
	Math::Matrix mPlayerWorld = Math::Matrix::Identity;

	if (!m_wpOwner.expired())
	{
		spModel = m_wpOwner.lock()->GetModel();
		mPlayerWorld  = m_wpOwner.lock()->GetMatrix();
	}

	// --------------------------------------------------------
	// 
	// モデルが存在しない場合は期限フラグを切る
	// 
	// --------------------------------------------------------
	if (!spModel)
	{
		m_isExpired = true;

		return;
	}

	// ③手のボーンノードを検索(②で再計算済みの最新ワールド行列を持っている)
	const KdModelWork::Node* pHandNode = spModel->FindNode(m_handBoneName);

	if (!pHandNode) { return; }

	// ④ボーンのワールド行列(モデル内階層基準) × キャラクター自身のワールド行列
	Math::Matrix boneWorldMatrix = pHandNode->m_worldTransform * mPlayerWorld;

	// 行列の合成
	m_mWorld = m_mOffsetWorld * boneWorldMatrix;

	// 攻撃の有無に関わらず、毎フレーム経過時間を進める
	// (これが無いと、攻撃が終わった瞬間にトレイルの時間経過が止まってしまう)
	m_trail.Update(Application::Instance().GetDeltaTime());
}

void Sword::DrawLit()
{
	if (!m_spModel) return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

void Sword::GenerateDepthMapFromLight()
{
	if (!m_spModel) return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

void Sword::DrawEffect()
{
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
	// 刀のモデル読み込み
	m_spModel = std::make_shared<KdModelData>();
	m_spModel->Load(ASSET_MGR.GetFilePath(modelName));

	// オーナーの手のボーン情報
	m_handBoneName = handBonName;

	// 
	m_mOffsetWorld = mOffsetWorld;
}

Math::Vector3 Sword::GetTipPos() const
{
	// 柄頭(原点)から剣先方向にオフセットした位置をワールド座標へ変換
	// ※どのローカル軸が刃の伸びる方向かはモデル依存のため要確認（下記は仮）
	Math::Vector3 _localTipOffset = { 0.0f, 0.0f, 1.1f };

	return Math::Vector3::Transform(_localTipOffset, m_mWorld);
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
	DirectX::XMFLOAT3 tip = GetTipPos();
	DirectX::XMFLOAT3 base = GetRootPos();

	m_trail.AddPoint(tip, base);
}