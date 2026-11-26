#include "Framework/KdFramework.h"
#include "KdShaderManager.h"

namespace
{
	// カメラの向きを水平に直したときの長さ(の2乗)がこれ以下なら、真下・真上を向いているとして、ずらさない
	constexpr float kMinShadowForwardLengthSq = 0.0001f;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 全てのシェーダーオブジェクトの生成
// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
// 描画するシェーダー本体の作成（メモリ確保）
// 全ての描画に必要であろうカメラ・ライトの定数バッファの作成
// 描画に関する様々なステートの作成（実行中に切り替える用：切り替えるたびに新しく作るのは無駄
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::Init()
{
	//============================================
	// シェーダ
	//============================================
	m_spriteShader.Init();
	m_StandardShader.Init();
	m_postProcessShader.Init();

	//============================================
	// 定数バッファ
	//============================================

	// カメラ：ビュー行列・射影行列
	m_cb7_Camera.Create();
	KdDirect3D::Instance().WorkDevContext()->VSSetConstantBuffers(7, 1, m_cb7_Camera.GetAddress());
	KdDirect3D::Instance().WorkDevContext()->PSSetConstantBuffers(7, 1, m_cb7_Camera.GetAddress());

	// フォグ：高さフォグ・距離フォグ
	m_cb8_Fog.Create();
	m_cb8_Fog.Write();
	KdDirect3D::Instance().WorkDevContext()->VSSetConstantBuffers(8, 1, m_cb8_Fog.GetAddress());
	KdDirect3D::Instance().WorkDevContext()->PSSetConstantBuffers(8, 1, m_cb8_Fog.GetAddress());

	// ライト：平行光源・点光源・環境光
	m_cb9_Light.Create();
	m_cb9_Light.Write();
	KdDirect3D::Instance().WorkDevContext()->VSSetConstantBuffers(9, 1, m_cb9_Light.GetAddress());
	KdDirect3D::Instance().WorkDevContext()->PSSetConstantBuffers(9, 1, m_cb9_Light.GetAddress());

	// カラースフィア
	m_cb10_ColorSphere.Create();
	m_cb10_ColorSphere.Write();
	KdDirect3D::Instance().WorkDevContext()->VSSetConstantBuffers(10, 1, m_cb10_ColorSphere.GetAddress());
	KdDirect3D::Instance().WorkDevContext()->PSSetConstantBuffers(10, 1, m_cb10_ColorSphere.GetAddress());

	// カラーボックス
	m_cb11_ColorBox.Create();
	m_cb11_ColorBox.Write();
	KdDirect3D::Instance().WorkDevContext()->VSSetConstantBuffers(11, 1, m_cb11_ColorBox.GetAddress());
	KdDirect3D::Instance().WorkDevContext()->PSSetConstantBuffers(11, 1, m_cb11_ColorBox.GetAddress());

	//============================================
	// パイプラインステート関係
	//============================================
	//深度ステンシルステート作成（奥行情報の使い方・手前にあるものを無視して描画したりできる
	m_depthStencilStates[(int)KdDepthStencilState::ZEnable] = KdDirect3D::Instance().CreateDepthStencilState(true, true);
	m_depthStencilStates[(int)KdDepthStencilState::ZWriteDisable] = KdDirect3D::Instance().CreateDepthStencilState(true, false);
	m_depthStencilStates[(int)KdDepthStencilState::ZDisable] = KdDirect3D::Instance().CreateDepthStencilState(false, false);

	// 初期深度ステートの設定
	KdDirect3D::Instance().WorkDevContext()->OMSetDepthStencilState(m_depthStencilStates[(int)KdDepthStencilState::ZEnable], 0);

	// ラスタライザステート作成（ポリゴンの任意の面の描画を省略できる、処理を軽減する目的で運用する事が多い
	m_rasterizerStates[(int)KdRasterizerState::CullNone] = KdDirect3D::Instance().CreateRasterizerState(D3D11_CULL_NONE, D3D11_FILL_SOLID, true, false);
	m_rasterizerStates[(int)KdRasterizerState::CullFront] = KdDirect3D::Instance().CreateRasterizerState(D3D11_CULL_FRONT, D3D11_FILL_SOLID, true, false);
	m_rasterizerStates[(int)KdRasterizerState::CullBack] = KdDirect3D::Instance().CreateRasterizerState(D3D11_CULL_BACK, D3D11_FILL_SOLID, true, false);

	// 初期ラスタライザステートの設定
	KdDirect3D::Instance().WorkDevContext()->RSSetState(m_rasterizerStates[(int)KdRasterizerState::CullBack]);

	// ブレンドステート作成（ピクセルの最終色を決めるときに既に塗られている色と、どう合成するのかの選択ができる
	m_blendStates[(int)KdBlendState::Alpha] = KdDirect3D::Instance().CreateBlendState(KdBlendMode::Alpha);
	m_blendStates[(int)KdBlendState::Add] = KdDirect3D::Instance().CreateBlendState(KdBlendMode::Add);

	// 初期ブレンドステートの設定
	KdDirect3D::Instance().WorkDevContext()->OMSetBlendState(m_blendStates[(int)KdBlendState::Alpha], Math::Color(0, 0, 0, 0), 0xFFFFFFFF);

	// サンプラーステート作成（テクスチャのピクセル色を取得する際にどのような補間や扱いで取得するかを選択できる
	m_samplerStates[(int)KdSamplerState::Anisotropic_Wrap] = KdDirect3D::Instance().CreateSamplerState(KdSamplerFilterMode::Anisotropic, 4, KdSamplerAddressingMode::Wrap, false);
	m_samplerStates[(int)KdSamplerState::Anisotropic_Clamp] = KdDirect3D::Instance().CreateSamplerState(KdSamplerFilterMode::Anisotropic, 4, KdSamplerAddressingMode::Clamp, false);
	m_samplerStates[(int)KdSamplerState::Linear_Clamp] = KdDirect3D::Instance().CreateSamplerState(KdSamplerFilterMode::Linear, 0, KdSamplerAddressingMode::Clamp, false);
	m_samplerStates[(int)KdSamplerState::Linear_Clamp_Cmp] = KdDirect3D::Instance().CreateSamplerState(KdSamplerFilterMode::Linear, 0, KdSamplerAddressingMode::Clamp, true);
	m_samplerStates[(int)KdSamplerState::Point_Wrap] = KdDirect3D::Instance().CreateSamplerState(KdSamplerFilterMode::Point, 0, KdSamplerAddressingMode::Wrap, false);
	m_samplerStates[(int)KdSamplerState::Point_Clamp] = KdDirect3D::Instance().CreateSamplerState(KdSamplerFilterMode::Point, 0, KdSamplerAddressingMode::Clamp, false);

	// 初期サンプラーステートの設定
	if (m_pixelArtStyle)
	{
		KdDirect3D::Instance().WorkDevContext()->PSSetSamplers(0, 1, &m_samplerStates[(int)KdSamplerState::Point_Wrap]);
	}
	else
	{
		KdDirect3D::Instance().WorkDevContext()->PSSetSamplers(0, 1, &m_samplerStates[(int)KdSamplerState::Anisotropic_Wrap]);
	}

	m_ambientController.Init();
}


//==========================
//
// 描画パイプライン系の設定
//
//==========================

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 頂点シェーダのセット（現行のシェーダーと同じ場合はキャンセル）
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
bool KdShaderManager::SetVertexShader(ID3D11VertexShader* pSetVS)
{
	if (!pSetVS) { return false; }

	ID3D11VertexShader* pNowVS = nullptr;
	KdDirect3D::Instance().WorkDevContext()->VSGetShader(&pNowVS, nullptr, nullptr);

	// セットしようとしているシェーダーが現行と同じならキャンセル
	bool needChange = pNowVS != pSetVS;

	if (needChange)
	{
		KdDirect3D::Instance().WorkDevContext()->VSSetShader(pSetVS, nullptr, 0);
	}

	KdSafeRelease(pNowVS);

	return needChange;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// ピクセルシェーダのセット（現行のシェーダーと同じ場合はキャンセル）
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
bool KdShaderManager::SetPixelShader(ID3D11PixelShader* pSetPS)
{
	if (!pSetPS) { return false; }

	ID3D11PixelShader* pNowPS = nullptr;
	KdDirect3D::Instance().WorkDevContext()->PSGetShader(&pNowPS, nullptr, nullptr);

	// セットしようとしているシェーダーが現行と同じならキャンセル
	bool needChange = pNowPS != pSetPS;

	if (needChange)
	{
		KdDirect3D::Instance().WorkDevContext()->PSSetShader(pSetPS, nullptr, 0);
	}

	KdSafeRelease(pNowPS);

	return needChange;
}


// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 現在のVS/PSを記憶した上で、一時的に別のシェーダーへ切り替える
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::ChangeVertexShader(ID3D11VertexShader* pSetVS)
{
	// 現在のVSを退避してから切り替える
	m_vs_Undo.push(m_currentVS);
	SetVertexShader(pSetVS);
}

void KdShaderManager::UndoVertexShader()
{
	if (m_vs_Undo.empty()) return;

	SetVertexShader(m_vs_Undo.top());
	m_vs_Undo.pop();
}

void KdShaderManager::ChangePixelShader(ID3D11PixelShader* pSetPS)
{
	m_ps_Undo.push(m_currentPS);
	SetPixelShader(pSetPS);
}

void KdShaderManager::UndoPixelShader()
{
	if (m_ps_Undo.empty()) return;

	SetPixelShader(m_ps_Undo.top());
	m_ps_Undo.pop();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 頂点入力レイアウトのセット（現行のレイアウトと同じ場合はキャンセル）
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
bool KdShaderManager::SetInputLayout(ID3D11InputLayout* pSetLayout)
{
	if (!pSetLayout) { return false; }

	ID3D11InputLayout* pNowLayout = nullptr;

	KdDirect3D::Instance().WorkDevContext()->IAGetInputLayout(&pNowLayout);

	// セットしようとしているレイアウトが現行と同じならキャンセル
	bool needChange = pNowLayout != pSetLayout;

	if (needChange)
	{
		KdDirect3D::Instance().WorkDevContext()->IASetInputLayout(pSetLayout);
	}

	KdSafeRelease(pNowLayout);

	return needChange;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 現在の入力レイアウトも同様に記憶・復元する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::ChangeInputLayout(ID3D11InputLayout* pSetLayout)
{
	m_il_Undo.push(m_currentInputLayout);
	SetInputLayout(pSetLayout);
}

void KdShaderManager::UndoInputLayout()
{
	if (m_il_Undo.empty()) return;

	SetInputLayout(m_il_Undo.top());
	m_il_Undo.pop();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 頂点シェーダーの定数バッファのセット（現行の定数バッファと同じ場合はキャンセル）
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
bool KdShaderManager::SetVSConstantBuffer(int startSlot, ID3D11Buffer* const* pSetVSBuffer)
{
	if (!pSetVSBuffer) { return false; }

	ID3D11Buffer* pNowVSBuffer = nullptr;

	KdDirect3D::Instance().WorkDevContext()->VSGetConstantBuffers(startSlot, 1, &pNowVSBuffer);

	// セットしようとしている定数バッファが現行と同じならキャンセル
	bool needChange = pNowVSBuffer != *pSetVSBuffer;

	if (needChange)
	{
		KdDirect3D::Instance().WorkDevContext()->VSSetConstantBuffers(startSlot, 1, pSetVSBuffer);
	}

	KdSafeRelease(pNowVSBuffer);

	return needChange;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// ピクセルシェーダーの定数バッファのセット（現行の定数バッファと同じ場合はキャンセル）
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
bool KdShaderManager::SetPSConstantBuffer(int startSlot, ID3D11Buffer* const* pSetPSBuffer)
{
	if (!pSetPSBuffer) { return false; }

	ID3D11Buffer* pNowPSBuffer = nullptr;

	KdDirect3D::Instance().WorkDevContext()->PSGetConstantBuffers(startSlot, 1, &pNowPSBuffer);

	bool needChange = pNowPSBuffer != *pSetPSBuffer;

	if (needChange)
	{
		KdDirect3D::Instance().WorkDevContext()->PSSetConstantBuffers(startSlot, 1, pSetPSBuffer);
	}

	KdSafeRelease(pNowPSBuffer);

	return needChange;
}


//==========================
//
// パイプラインステートの変更
//
//==========================

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 深度ステンシルステートの変更（現行と同じステートの場合はキャンセル
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::ChangeDepthStencilState(KdDepthStencilState stateId)
{
	ID3D11DepthStencilState* pNowDs = nullptr;
	KdDirect3D::Instance().WorkDevContext()->OMGetDepthStencilState(&pNowDs, 0);

	if (pNowDs != m_depthStencilStates[(int)stateId])
	{
		KdDirect3D::Instance().WorkDevContext()->OMSetDepthStencilState(m_depthStencilStates[(int)stateId], 0);
	}

	m_ds_Undo.push(pNowDs);

	KdSafeRelease(pNowDs);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 深度ステンシルステートを変更直前のステートに戻す
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::UndoDepthStencilState()
{
	if (!m_ds_Undo.size()) { return; }

	ID3D11DepthStencilState* pNowDs = nullptr;
	KdDirect3D::Instance().WorkDevContext()->OMGetDepthStencilState(&pNowDs, 0);

	if (pNowDs != m_ds_Undo.top())
	{
		KdDirect3D::Instance().WorkDevContext()->OMSetDepthStencilState(m_ds_Undo.top(), 0);
	}

	m_ds_Undo.pop();

	KdSafeRelease(pNowDs);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// ラスタライザステートの変更（現行と同じステートの場合はキャンセル
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::ChangeRasterizerState(KdRasterizerState stateId)
{
	ID3D11RasterizerState* pNowRs = nullptr;
	KdDirect3D::Instance().WorkDevContext()->RSGetState(&pNowRs);

	if (pNowRs != m_rasterizerStates[(int)stateId])
	{
		KdDirect3D::Instance().WorkDevContext()->RSSetState(m_rasterizerStates[(int)stateId]);
	}

	m_rs_Undo.push(pNowRs);

	KdSafeRelease(pNowRs);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// ラスタライザステンシルステートを変更直前のステートに戻す
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::UndoRasterizerState()
{
	if (!m_rs_Undo.size()) { return; }

	ID3D11RasterizerState* pNowRs = nullptr;
	KdDirect3D::Instance().WorkDevContext()->RSGetState(&pNowRs);

	if (pNowRs != m_rs_Undo.top())
	{
		KdDirect3D::Instance().WorkDevContext()->RSSetState(m_rs_Undo.top());
	}

	m_rs_Undo.pop();

	KdSafeRelease(pNowRs);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// ブレンドステートの変更（現行と同じステートの場合はキャンセル
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::ChangeBlendState(KdBlendState stateId)
{
	ID3D11BlendState* pNowBs = nullptr;
	KdDirect3D::Instance().WorkDevContext()->OMGetBlendState(&pNowBs, nullptr, nullptr);

	if (pNowBs != m_blendStates[(int)stateId])
	{
		KdDirect3D::Instance().WorkDevContext()->OMSetBlendState(m_blendStates[(int)stateId], Math::Color(0, 0, 0, 0), 0xFFFFFFFF);
	}

	m_bs_Undo.push(pNowBs);

	KdSafeRelease(pNowBs);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// ブレンドステートを変更直前のステートに戻す
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::UndoBlendState()
{
	if (!m_bs_Undo.size()) { return; }

	ID3D11BlendState* pNowBs = nullptr;
	KdDirect3D::Instance().WorkDevContext()->OMGetBlendState(&pNowBs, nullptr, nullptr);

	if (pNowBs != m_bs_Undo.top())
	{
		KdDirect3D::Instance().WorkDevContext()->OMSetBlendState(m_bs_Undo.top(), Math::Color(0, 0, 0, 0), 0xFFFFFFFF);
	}

	m_bs_Undo.pop();

	KdSafeRelease(pNowBs);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// サンプラーステートの変更（現行と同じステートの場合はキャンセル
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::ChangeSamplerState(KdSamplerState stateId, int slot)
{
	ID3D11SamplerState* pNowSs = nullptr;
	KdDirect3D::Instance().WorkDevContext()->PSGetSamplers(slot, 1, &pNowSs);

	if (pNowSs != m_samplerStates[(int)stateId])
	{
		KdDirect3D::Instance().WorkDevContext()->PSSetSamplers(slot, 1, &m_samplerStates[(int)stateId]);
	}

	m_ss_Undo.push(pNowSs);

	KdSafeRelease(pNowSs);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// サンプラーステートを変更直前のステートに戻す
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::UndoSamplerState(int slot)
{
	if (!m_ss_Undo.size()) { return; }

	ID3D11SamplerState* pNowSs = nullptr;
	KdDirect3D::Instance().WorkDevContext()->PSGetSamplers(0, 1, &pNowSs);

	if (pNowSs != m_ss_Undo.top())
	{
		KdDirect3D::Instance().WorkDevContext()->PSSetSamplers(slot, 1, &m_ss_Undo.top());
	}

	m_ss_Undo.pop();

	KdSafeRelease(pNowSs);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// カメラ情報をGPUに転送
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::WriteCBCamera(const Math::Matrix& cam, const Math::Matrix& proj)
{
	cbCamera& camera = m_cb7_Camera.Work();

	camera.mView = cam.Invert();

	camera.mProj = proj;
	camera.mProjInv = proj.Invert();

	camera.CamPos = cam.Translation();

	m_cb7_Camera.Write();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// フォグの有効フラグをGPUに転送
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::WriteCBFogEnable(bool distance, bool height)
{
	cbFog& fog = m_cb8_Fog.Work();

	fog.DistanceFogEnable = distance;
	fog.HeightFogEnable = height;

	m_cb8_Fog.Write();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 距離フォグのデータをGPUに転送
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::WriteCBDistanceFog(const Math::Vector3& col, float density)
{
	cbFog& fog = m_cb8_Fog.Work();

	fog.DistanceFogColor = col;
	fog.DistanceFogDensity = density;

	m_cb8_Fog.Write();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 高さフォグのデータをGPUに転送
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::WriteCBHeightFog(const Math::Vector3& col, float top, float bottom, float beginDistance)
{
	cbFog& fog = m_cb8_Fog.Work();

	fog.HeightFogColor = col;
	fog.HeightFogTopValue = top;
	fog.HeightFogBottomValue = bottom;
	fog.HeightFogBeginDistance = beginDistance;

	m_cb8_Fog.Write();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 環境光のデータをGPUに転送
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::WriteCBAmbientLight(const Math::Vector4& col)
{
	m_cb9_Light.Work().AmbientLight = col;

	m_cb9_Light.Write();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 平行光のデータをGPUに転送
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::WriteCBDirectionalLight(const Math::Vector3& dir, const Math::Vector3& col)
{
	cbLight& light = m_cb9_Light.Work();

	light.DirLight_Dir = dir;
	light.DirLight_Color = col;

	m_cb9_Light.Write();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 影生成エリアのデータをGPUに転送
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::WriteCBShadowArea(const Math::Matrix& proj, float dirLightHeight)
{
	Math::Vector3 lightDir = m_cb9_Light.Get().DirLight_Dir;
	Math::Vector3 lightPos = m_cb7_Camera.Get().CamPos;

	// 影の範囲の中心を、カメラが向いている方向(水平)へずらす(カメラの後ろに無駄な範囲が出ないように)
	if (m_shadowForwardShift != 0.0f)
	{
		// ビュー行列の3列目が、カメラのワールドでの前方向
		const Math::Matrix& _mView = m_cb7_Camera.Get().mView;
		Math::Vector3 _camForward(_mView._13, _mView._23, _mView._33);
		_camForward.y = 0.0f;

		if (_camForward.LengthSquared() > kMinShadowForwardLengthSq)
		{
			_camForward.Normalize();
			lightPos += _camForward * m_shadowForwardShift;
		}
	}

	Math::Vector3 upVec = (lightDir == Math::Vector3::Up) ? Math::Vector3::Right : Math::Vector3::Up;

	// ライトの中心をテクセルの整数倍にそろえる(カメラが動いても影の縁がちらつかない)
	const float _width = 2.0f / proj._11;
	const float _texel = _width / (float)KdStandardShader::kShadowMapSize;

	const Math::Matrix _lightRot = DirectX::XMMatrixLookAtLH(Math::Vector3::Zero, lightDir, upVec);
	Math::Vector3 _centerLS = Math::Vector3::Transform(lightPos, _lightRot);
	_centerLS.x = floorf(_centerLS.x / _texel) * _texel;
	_centerLS.y = floorf(_centerLS.y / _texel) * _texel;
	lightPos = Math::Vector3::Transform(_centerLS, _lightRot.Invert());

	Math::Matrix shadowVP = DirectX::XMMatrixLookAtLH(lightPos - lightDir * dirLightHeight, lightPos, upVec);

	shadowVP *= proj;

	m_cb9_Light.Work().DirLight_mVP = shadowVP;

	m_cb9_Light.Write();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 点光源の配列データをGPUに転送
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void KdShaderManager::WriteCBPointLight(const std::list<PointLight>& pointLights)
{
	cbLight& light = m_cb9_Light.Work();

	light.PointLight_Num = (signed)pointLights.size();

	UINT pointIndex = 0;

	for (const PointLight& pointlight : pointLights)
	{
		light.PointLights[pointIndex] = pointlight;

		++pointIndex;
	}

	m_cb9_Light.Write();
}

void KdShaderManager::WriteCBColorSpheres(const std::vector<ColorSphereData>& spheres)
{
	cbColorSphere& cb = m_cb10_ColorSphere.Work();

	int num = (std::min)((int)spheres.size(), cbColorSphere::MaxColorSphereNum);

	for (int i = 0; i < num; ++i)
	{
		const ColorSphereData& s = spheres[i];

		cb.ColorSpheresPos[i] = Math::Vector4(s.Pos.x, s.Pos.y, s.Pos.z, 0);
		cb.ColorSpheresRadius[i] = Math::Vector4(s.Radius, s.BaseRadius, 0, 0);
	}

	// 余ったスロットはベース半径を０にする
	for (int i = num; i < cbColorSphere::MaxColorSphereNum; ++i)
	{
		cb.ColorSpheresRadius[i].y = 0.0f;
	}

	m_cb10_ColorSphere.Write();
}

void KdShaderManager::WriteCBColorSphereEnable(bool enable)
{
	m_cb10_ColorSphere.Work().ColorSphereEnable = enable;

	m_cb10_ColorSphere.Write();
}

void KdShaderManager::WriteCBColorSphereNum(int num)
{
	int _num = (std::min)(num, cbColorSphere::MaxColorSphereNum);

	m_cb10_ColorSphere.Work().ColorSphereNum = _num;

	m_cb10_ColorSphere.Write();
}

void KdShaderManager::WriteCBColorBoxEnable(bool enable)
{
	m_cb11_ColorBox.Work().ColorBoxEnable = enable;

	m_cb11_ColorBox.Write();
}

void KdShaderManager::WriteCBColorBoxNum(int num)
{
	m_cb11_ColorBox.Work().ColorBoxNum = num;

	m_cb11_ColorBox.Write();
}

void KdShaderManager::WriteCBColorBoxes(const std::vector<ColorBoxData>& boxes)
{
	cbColorBox& cb = m_cb11_ColorBox.Work();

	int num = (std::min)((int)boxes.size(), cbColorBox::MaxColorBoxNum);

	for (int i = 0; i < num; ++i)
	{
		const ColorBoxData& s = boxes[i];

		cb.ColorBoxPosAndWid[i] = Math::Vector4(s.Pos.x, s.Pos.y, s.Pos.z, s.Width);
		cb.ColorBoxDepthAndFwd[i] = Math::Vector4(s.Depth, s.BaseDepth, s.Forward.x, s.Forward.y);
	}

	// 余ったスロットはベース半径を０にする
	for (int i = num; i < cbColorBox::MaxColorBoxNum; ++i)
	{
		cb.ColorBoxDepthAndFwd[i].y = 0.0f;
	}

	m_cb11_ColorBox.Write();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// パラメータの解放：シェーダー本体・共通の定数バッファ・各パイプラインステート
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
#pragma warning(disable:4239)
void KdShaderManager::Release()
{
	m_StandardShader.Release();
	m_postProcessShader.Release();
	m_spriteShader.Release();

	m_cb7_Camera.Release();
	m_cb8_Fog.Release();
	m_cb9_Light.Release();
	m_cb10_ColorSphere.Release();
	m_cb11_ColorBox.Release();

	//深度ステンシルステート開放
	for (auto& state : m_depthStencilStates)
	{
		KdSafeRelease(state);
	}

	auto ds = std::stack<ID3D11DepthStencilState*>();
	m_ds_Undo.swap(ds);

	// ラスタライザステート解放
	for (auto& state : m_rasterizerStates)
	{
		KdSafeRelease(state);
	}

	auto rs = std::stack<ID3D11RasterizerState*>();
	m_rs_Undo.swap(rs);

	// ブレンドステート解放
	for (auto& state : m_blendStates)
	{
		KdSafeRelease(state);
	}

	auto bs = std::stack<ID3D11BlendState*>();
	m_bs_Undo.swap(bs);

	// サンプラーステート解放
	for (auto& state : m_samplerStates)
	{
		KdSafeRelease(state);
	}

	auto ss = std::stack<ID3D11SamplerState*>();
	m_ss_Undo.swap(ss);
}
#pragma warning(default:4239)
