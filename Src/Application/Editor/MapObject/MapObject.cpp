#include "MapObject.h"

#include "../../main.h"

#include "../../GameSystem/SpriteEffect/SpriteEffectManager.h"

namespace
{
	// 壊れたときに出す煙
	const std::string kBreakSmokeEffectName = "DustPuff";
	// 攻撃を受ける形の名前
	constexpr const char* kBreakShapeName = "Break";

	// モデル全体(全メッシュノード)を包む、モデルの座標系でのバウンディングボックスを求める
	bool CalcModelBox(const std::shared_ptr<KdModelData>& spModel, DirectX::BoundingBox& outBox)
	{
		if (!spModel) return false;

		bool _hasAny = false;
		DirectX::BoundingBox _merged;

		for (int nodeIdx : spModel->GetDrawMeshNodeIndices())
		{
			const auto& _node = spModel->GetOriginalNodes()[nodeIdx];
			if (!_node.m_spMesh) continue;

			DirectX::BoundingBox _worldBox;
			_node.m_spMesh->GetBoundingBox().Transform(_worldBox, _node.m_worldTransform);

			if (_hasAny) { DirectX::BoundingBox::CreateMerged(_merged, _merged, _worldBox); }
			else { _merged = _worldBox; _hasAny = true; }
		}

		outBox = _merged;
		return _hasAny;
	}
}

void MapObject::Init()
{
	m_RotFrame = 0.0f;
}

bool MapObject::IsEvent(float rotY, float frame)
{
	if (!m_isRotating)
	{
		// 開始時に1回だけ、回し始める前の行列を覚える
		m_eventStartWorld = m_mWorld;
		m_RotFrame = 0.0f;
		m_isRotating = true;
	}

	m_RotFrame += Application::Instance().GetDeltaFrame();
	const float _progress = std::clamp(m_RotFrame / frame, 0.0f, 1.0f);

	// 開始時の向きに、ワールドのY軸まわりの回転を足す
	// (オイラー角に分解しないので、保存された回転の表し方(例: 0,-90,0 と 180,-90,180)で向きが変わらない)
	// rotYがプラスなら+方向、マイナスなら逆方向に回る
	const float _rad = DirectX::XMConvertToRadians(rotY * KdEase::InOutSine(_progress));

	Math::Matrix _newMat = m_eventStartWorld;
	_newMat.Translation(Math::Vector3::Zero);
	_newMat *= Math::Matrix::CreateRotationY(_rad);
	_newMat.Translation(m_eventStartWorld.Translation());

	m_mWorld = _newMat;

	return _progress >= 1.0f;
}

void MapObject::SetAsset(const std::string& fileName)
{
	m_fileName = fileName;
	m_spModel = std::make_shared<KdModelData>();
	m_spModel->Load(fileName);

	SetupCollision();
}

void MapObject::SetAsset(const std::shared_ptr<KdModelData>& modelData, const std::string& fileName)
{
	m_fileName = fileName;
	m_spModel = modelData;

	SetupCollision();
}

void MapObject::SetupCollision()
{
	// 判定の形に登録するタイプ(あとからインスペクタで「地形」などを付けても効くように、地形も登録しておく)
	const UINT _shapeType = KdCollider::TypeGround | KdCollider::TypeBumpObject | KdCollider::TypeEditorPick | KdCollider::TypeCameraWall;

	// 配置した直後に有効にするタイプ(地形は、地面など必要なものだけ手動で付ける)
	m_hitType = KdCollider::TypeBumpObject | KdCollider::TypeEditorPick;

	m_pCollider = std::make_unique<KdCollider>();
	m_pCollider->RegisterCollisionShape("Pick", m_spModel, _shapeType);
	SetHitType(m_hitType);

	// 作り直した当たり判定にも、壊せる設定を付け直す
	if (m_isBreakable) { ApplyBreakable(); }

	LoadLodModels();
}

void MapObject::SetBreakable(bool isBreakable)
{
	m_isBreakable = isBreakable;
	ApplyBreakable();
}

void MapObject::ApplyBreakable()
{
	if (!m_pCollider || !m_spModel) return;

	if (!m_isBreakable)
	{
		SetHitTypeEnable(KdCollider::TypeDamage, false);
		return;
	}

	// モデルの形そのままでは、箱の攻撃判定が当たらない。モデルを包む箱を、攻撃を受ける形として登録する
	DirectX::BoundingBox _box;
	if (!CalcModelBox(m_spModel, _box)) return;

	m_breakCenterLocal = Math::Vector3(_box.Center.x, _box.Center.y, _box.Center.z);
	m_pCollider->RegisterCollisionShape(kBreakShapeName, _box, KdCollider::TypeDamage);

	SetHitTypeEnable(KdCollider::TypeDamage, true);
}

void MapObject::OnHit(const Math::Vector3& /*hitDir*/, bool /*isLastCombo*/, int /*attackType*/, int /*dmg*/)
{
	if (!m_isBreakable || m_isBroken) return;

	Break();
}

void MapObject::Break()
{
	m_isBroken = true;

	// 判定を全て止める(m_hitType はそのままなので、保存しても元の設定が残る)
	if (m_pCollider) { m_pCollider->SetEnableAll(false); }

	const Math::Vector3 _center = Math::Vector3::Transform(m_breakCenterLocal, m_mWorld);
	SpriteEffectManager::Instance().Play(kBreakSmokeEffectName, _center);
}

void MapObject::Restore()
{
	if (!m_isBroken) return;

	m_isBroken = false;
	if (m_pCollider) { m_pCollider->SetEnableAll(true); }
}

void MapObject::LoadLodModels()
{
	m_lodLevel = 0;

	const std::filesystem::path _base(m_fileName);

	for (int n = 0; n < kLodNum; ++n)
	{
		m_spLodModels[n] = nullptr;

		// 「Xxx.gltf」→「Xxx_LOD1.gltf」
		const std::filesystem::path _lodPath =
			_base.parent_path() / (_base.stem().string() + "_LOD" + std::to_string(n + 1) + _base.extension().string());

		if (!std::filesystem::exists(_lodPath)) continue;

		m_spLodModels[n] = KdAssets::Instance().m_modeldatas.GetData(_lodPath.generic_string());
	}
}

std::shared_ptr<KdModelData> MapObject::GetDrawModel(const Math::Vector3& camPos)
{
	// LODが1つも無いオブジェクトは、いつも元のモデル
	if (!m_spLodModels[0] && !m_spLodModels[1]) return m_spModel;

	const float _dist = (m_mWorld.Translation() - camPos).Length();

	// 今のLODより遠ければ上げる。戻るのは、境目より少し近づいたときだけ
	int _level = m_lodLevel;
	for (int n = 0; n < kLodNum; ++n)
	{
		const float _border = kLodDistance[n];
		if (_level <= n && _dist > _border)               _level = n + 1;
		else if (_level == n + 1 && _dist < _border * kLodHysteresis) _level = n;
	}
	m_lodLevel = _level;

	// 選んだLODのモデルが無ければ、近いほうの用意されているモデルを使う
	for (int n = std::min(m_lodLevel, kLodNum); n > 0; --n)
	{
		if (m_spLodModels[n - 1]) return m_spLodModels[n - 1];
	}
	return m_spModel;
}

std::shared_ptr<KdModelData> MapObject::GetShadowModel() const
{
	for (int n = kLodNum - 1; n >= 0; --n)
	{
		if (m_spLodModels[n]) return m_spLodModels[n];
	}
	return m_spModel;
}

void MapObject::ResetEvent()
{
	if (!m_isRotating) return;

	m_mWorld = m_eventStartWorld;
	m_isRotating = false;
	m_RotFrame = 0.0f;
}

void MapObject::SetHit(bool isHit)
{
	m_isHit = isHit;
	if (m_pCollider) { m_pCollider->SetEnable(static_cast<int>(KdCollider::TypeBumpObject), isHit); }
}
