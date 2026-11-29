#include "BaseScene.h"

#include "../../Action/Hit/KnockBack/KnockBackManager.h"

#include "../../Action/Hit/SpatialGrid/SpatialGrid.h"

#include "../../GameSystem/Decal/DecalManager.h"

#include "../../Editor/MapEditor/MapEditor.h"

#include "../../GameSystem/SpriteEffect/SpriteEffectManager.h"

#include "../../GameSystem/FrustumCuller/FrustumCuller.h"

void BaseScene::PreUpdate()
{
	// Updateの前の更新処理
	// オブジェクトリストの整理 ・・・ 無効なオブジェクトを削除
	auto it = m_objList.begin();

	while (it != m_objList.end())
	{
		if ((*it)->IsExpired())	// IsExpired() ・・・ 無効ならtrue
		{
			// 無効なオブジェクトをリストから削除
			it = m_objList.erase(it);
		}
		else
		{
			++it;	// 次の要素へイテレータを進める
		}
	}

	// ↑の後には有効なオブジェクトだけのリストになっている


	// 当たり判定用キャッシュを一回だけ構築する
	RebuildCollisionCache();


	for (auto& obj : m_objList)
	{
		obj->PreUpdate();
	}

	// デカールの更新
	{
		DecalManager::Instance().PreUpdate();
	}
}

void BaseScene::Update()
{
	// シーン毎のイベント処理
	Event();

	KnockBackManager::Instance().Update();

	// KdGameObjectを継承した全てのオブジェクトの更新 (ポリモーフィズム)
	for (auto& obj : m_objList)
	{
		obj->Update();
	}

	// エフェクトの更新
	{
		KdEffekseerManager::GetInstance().Update();
	}

	// デカールの更新
	{
		DecalManager::Instance().Update();
	}

	SpriteEffectManager::Instance().Update();
}

void BaseScene::PostUpdate()
{
	for (auto& obj : m_objList)
	{
		obj->PostUpdate();
	}
}

void BaseScene::PreDraw()
{
	for (auto& obj : m_objList)
	{
		obj->PreDraw();
	}
}

void BaseScene::Draw()
{
	// 視錐台の更新(PreDrawでカメラ設定が終わった後なので、最新のカメラになる)
	FrustumCuller::Instance().Update();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 光を遮るオブジェクト(影を生み出す要因となるオブジェクト)をBeginとEndの間にまとめてDrawする
	KdShaderManager::Instance().m_StandardShader.BeginGenerateDepthMapFromLight();
	{
		for (auto& obj : m_objList)
		{
			obj->GenerateDepthMapFromLight();
		}
	}
	KdShaderManager::Instance().m_StandardShader.EndGenerateDepthMapFromLight();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// インスタンシング描画（影）：動的
	// ----- ----- ----- ----- -----
	// 光を遮るオブジェクト(影を生み出す要因となるオブジェクト)をBeginとEndの間にまとめてDrawする
	KdShaderManager::Instance().m_StandardShader.BeginGenerateDepthMapFromLightInstanced();
	{
		for (auto& obj : m_objList)
		{
			obj->GenerateDepthMapFromLightInstanced();
		}
	}
	KdShaderManager::Instance().m_StandardShader.EndGenerateDepthMapFromLightInstanced();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// インスタンシング描画（影）：静的
	// ----- ----- ----- ----- -----
	// 光を遮るオブジェクト(影を生み出す要因となるオブジェクト)をBeginとEndの間にまとめてDrawする
	KdShaderManager::Instance().m_StandardShader.BeginGenerateDepthMapFromLightMDInstanced();
	{
		for (auto& obj : m_objList)
		{
			obj->GenerateDepthMapFromLightMDInstanced();
		}

		MapEditor::Instance().GenerateDepthMapFromLightMDInstanced();
	}
	KdShaderManager::Instance().m_StandardShader.EndGenerateDepthMapFromLightMDInstanced();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 陰影のないオブジェクト(背景など)はBeginとEndの間にまとめてDrawする
	KdShaderManager::Instance().m_StandardShader.BeginUnLit();
	{
		for (auto& obj : m_objList)
		{
			obj->DrawUnLit();
		}
	}
	KdShaderManager::Instance().m_StandardShader.EndUnLit();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 陰影のあるオブジェクト(光源の影響を受けるオブジェクト)はBeginとEndの間にまとめてDrawする
	KdShaderManager::Instance().m_StandardShader.BeginLit();
	{
		for (auto& obj : m_objList)
		{
			obj->DrawLit();
		}

		// デカールの更新
		{
			DecalManager::Instance().DrawLit();
		}
	}
	KdShaderManager::Instance().m_StandardShader.EndLit();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// インスタンシング描画対象はBeginLitInstanced / EndLitInstancedの間でまとめてDrawする
	KdShaderManager::Instance().m_StandardShader.BeginLitInstanced();
	{
		for (auto& obj : m_objList)
		{
			obj->DrawLitInstanced();
		}
	}
	KdShaderManager::Instance().m_StandardShader.EndLitInstanced();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// インスタンシング描画対象はBeginLitInstanced / EndLitInstancedの間でまとめてDrawする
	KdShaderManager::Instance().m_StandardShader.BeginLitMDInstanced();
	{
		for (auto& obj : m_objList)
		{
			obj->DrawLitMDInstanced();
		}

		// マップオブジェクトも同じインスタンシングパスでまとめて描画する
		MapEditor::Instance().DrawLitMDInstanced();
	}
	KdShaderManager::Instance().m_StandardShader.EndLitMDInstanced();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 陰影のないオブジェクト(エフェクトなど)はBeginとEndの間にまとめてDrawする
	KdShaderManager::Instance().m_StandardShader.BeginUnLit();
	{
		for (auto& obj : m_objList)
		{
			obj->DrawEffect();
		}

		SpriteEffectManager::Instance().DrawUnLit();
	}
	KdShaderManager::Instance().m_StandardShader.EndUnLit();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// エフェクトを描画する
	KdEffekseerManager::GetInstance().Draw();

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 光源オブジェクト(自ら光るオブジェクトやエフェクト)はBeginとEndの間にまとめてDrawする
	KdShaderManager::Instance().m_postProcessShader.BeginBright();
	{
		for (auto& obj : m_objList)
		{
			obj->DrawBright();
		}

		SpriteEffectManager::Instance().DrawBright();
	}
	KdShaderManager::Instance().m_postProcessShader.EndBright();
}

void BaseScene::DrawSprite()
{
	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 2Dの描画はこの間で行う
	KdShaderManager::Instance().m_spriteShader.Begin();
	{
		for (auto& obj : m_objList)
		{
			obj->DrawSprite();
		}
	}
	KdShaderManager::Instance().m_spriteShader.End();
}

void BaseScene::DrawDebug()
{
	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// デバッグ情報の描画はこの間で行う
	KdShaderManager::Instance().m_StandardShader.BeginUnLit();
	{
		for (auto& obj : m_objList)
		{
			obj->DrawDebug();
		}

		MapEditor::Instance().DrawDebug();
	}
	KdShaderManager::Instance().m_StandardShader.EndUnLit();
}

void BaseScene::GetNearbyBumpObjList(const Math::Vector3& pos, std::vector<std::weak_ptr<KdGameObject>>& outList) const
{
	if (!m_spBumpGrid)return;

	outList.clear();
	m_spBumpGrid->QueryNearby(pos, outList);
}

void BaseScene::Event()
{
	// 各シーンで必要な内容を実装(オーバーライド)する
}

void BaseScene::Init()
{
	// 各シーンで必要な内容を実装(オーバーライド)する
}

void BaseScene::Enter()
{
	// シーン開始時に実行される
}

void BaseScene::Exit()
{
	// シーン終了時に実行される
}

void BaseScene::RebuildCollisionCache()
{
	MapEditor::Instance().RebuildBumpCache();
	// =================================
	// 
	// 各リストを空にする
	// 
	// =================================
	m_groundObjList.clear();
	m_bumpObjList.clear();
	m_damageObjList.clear();

	if (!m_spBumpGrid)
	{
		m_spBumpGrid = std::make_shared<SpatialGrid>();
	}

	m_spBumpGrid->Clear();

	// =================================
	// 
	// オブジェクトリストが持つ
	// 当たり判定の種類を各リストへ代入する
	// 
	// =================================
	for (auto& obj : m_objList)
	{
		UINT type = obj->GetHitType();

		// 地面
		if (type & KdCollider::TypeGround)
		{
			m_groundObjList.push_back(obj);
		}

		// 衝突
		if (type & KdCollider::TypeBump)
		{
			m_bumpObjList.push_back(obj);

			if (m_spBumpGrid)
			{
				m_spBumpGrid->Add(obj);
			}
		}

		// ダメージ
		if (type & KdCollider::TypeDamage)
		{
			m_damageObjList.push_back(obj);
		}
	}
	for (auto& obj : MapEditor::Instance().GetMapObject())
	{
		UINT type = obj->GetHitType();

		// 地面
		if (type & KdCollider::TypeGround)
		{
			m_groundObjList.push_back(obj);
		}
	}
}
