#include "Framework/KdFramework.h"

#include "KdSpriteShader.h"

bool KdSpriteShader::Init()
{
	Release();

	//-------------------------------------
	// 頂点シェーダ
	//-------------------------------------
	{
		// コンパイル済みのシェーダーヘッダーファイルをインクルード
		#include "KdSpriteShader_VS.shaderInc"

		// 頂点シェーダー作成
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS))) {
			assert(0 && "頂点シェーダー作成失敗");
			Release();
			return false;
		}

		// １頂点の詳細な情報
		std::vector<D3D11_INPUT_ELEMENT_DESC> layout = {
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,		0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,			0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		};

		// 頂点インプットレイアウト作成
		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateInputLayout(
			&layout[0],
			(UINT)layout.size(),
			compiledBuffer,
			sizeof(compiledBuffer),
			&m_VLayout))
		){
			assert(0 && "CreateInputLayout失敗");
			Release();
			return false;
		}
	}

	//-------------------------------------
	// ピクセルシェーダ
	//-------------------------------------
	{
		// コンパイル済みのシェーダーヘッダーファイルをインクルード
		#include "KdSpriteShader_PS.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreatePixelShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_PS))) {
			assert(0 && "ピクセルシェーダー作成失敗");
			Release();
			return false;
		}
	}

	//-------------------------------------
	// 定数バッファ作成
	//-------------------------------------
	m_cb0.Create();
	m_cb1.Create();

	return true;
}

void KdSpriteShader::Release()
{
	KdSafeRelease(m_VS);
	KdSafeRelease(m_PS);
	KdSafeRelease(m_VLayout);
	m_cb0.Release();
	m_cb1.Release();
}

void KdSpriteShader::Begin(bool linear, bool disableZBuffer)
{
	// 既にBeginしている
	if (m_isBegin)return;
	m_isBegin = true;

	//---------------------------------------
	// 2D用正射影行列作成
	//---------------------------------------
	UINT pNumVierports = 1;
	D3D11_VIEWPORT vp;
	KdDirect3D::Instance().WorkDevContext()->RSGetViewports(&pNumVierports, &vp);
	m_mProj2D = DirectX::XMMatrixOrthographicLH(vp.Width, vp.Height, 0, 1);

	// 定数バッファ書き込み
	m_cb1.Work().mProj = m_mProj2D;
	m_cb1.Write();

	//---------------------------------------
	// 使用するステートをセット
	//---------------------------------------
	// Z判定、Z書き込み無効のステートをセット
	if (disableZBuffer) {
		KdShaderManager::Instance().ChangeDepthStencilState(KdDepthStencilState::ZDisable);
	}
	// Samplerステートをセット
	if (linear) {
		KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Linear_Clamp);
	}
	else {
		KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Point_Clamp);
	}
	// Rasterizerステートをセット
	KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullNone);

	//---------------------------------------
	// シェーダ
	//---------------------------------------

	// シェーダをセット
	KdDirect3D::Instance().WorkDevContext()->VSSetShader(m_VS, 0, 0);
	KdDirect3D::Instance().WorkDevContext()->PSSetShader(m_PS, 0, 0);

	// 頂点レイアウトセット
	KdDirect3D::Instance().WorkDevContext()->IASetInputLayout(m_VLayout);

	// 定数バッファセット
	KdDirect3D::Instance().WorkDevContext()->VSSetConstantBuffers(0, 1, m_cb0.GetAddress());
	KdDirect3D::Instance().WorkDevContext()->PSSetConstantBuffers(0, 1, m_cb0.GetAddress());

	KdDirect3D::Instance().WorkDevContext()->VSSetConstantBuffers(1, 1, m_cb1.GetAddress());
	KdDirect3D::Instance().WorkDevContext()->PSSetConstantBuffers(1, 1, m_cb1.GetAddress());
}

void KdSpriteShader::End()
{
	if (!m_isBegin) { return; }
	m_isBegin = false;

	//---------------------------------------
	// 記憶してたステートに戻す
	//---------------------------------------
	KdShaderManager::Instance().UndoDepthStencilState();
	KdShaderManager::Instance().UndoSamplerState();
	KdShaderManager::Instance().UndoRasterizerState();
}

void KdSpriteShader::DrawTex(const KdTexture* tex, int x, int y, int w, int h, const Math::Rectangle* srcRect, const Math::Color* color, const Math::Vector2& pivot)
{
	if (tex == nullptr)return;

	// もし開始していない場合は開始する(最後にEnd())
	bool bBgn = m_isBegin;
	if (!bBgn)Begin();

	// テクスチャ(ShaderResourceView)セット
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(0, 1, tex->WorkSRViewAddress());

	// 色
	if (color) {
		m_cb0.Work().Color = *color;
	}
	m_cb0.Write();

	// UV
	Math::Vector2 uvMin = { 0, 0 };
	Math::Vector2 uvMax = { 1, 1 };
	if (srcRect)
	{
		uvMin.x = srcRect->x / (float)tex->GetInfo().Width;
		uvMin.y = srcRect->y / (float)tex->GetInfo().Height;

		uvMax.x = (srcRect->x + srcRect->width) / (float)tex->GetInfo().Width;
		uvMax.y = (srcRect->y + srcRect->height) / (float)tex->GetInfo().Height;
	}

	// 頂点作成
	float x1 = (float)x;
	float y1 = (float)y;
	float x2 = (float)(x + w);
	float y2 = (float)(y + h);

	// 基準点(Pivot)ぶんずらす
	x1 -= pivot.x * w;
	x2 -= pivot.x * w;
	y1 -= pivot.y * h;
	y2 -= pivot.y * h;

	Vertex vertex[] = {
		{ {x1, y1, 0},	{uvMin.x, uvMax.y} },
		{ {x1, y2, 0},	{uvMin.x, uvMin.y} },
		{ {x2, y1, 0},	{uvMax.x, uvMax.y} },
		{ {x2, y2, 0},	{uvMax.x, uvMin.y} }

	};

	// 描画
	KdDirect3D::Instance().DrawVertices(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP, 4, vertex, sizeof(Vertex));

	// セットしたテクスチャを解除しておく
	ID3D11ShaderResourceView* srv = nullptr;
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(0, 1, &srv);

	// この関数でBeginした場合は、Endしておく
	if (!bBgn)End();
}

// 切り抜き範囲を設定する
// ・rect			… 範囲

void KdSpriteShader::SetScissorRect(const Math::Rectangle& rect)
{
	// ラスタライザステート作成・セット
	ID3D11RasterizerState* rs = KdDirect3D::Instance().CreateRasterizerState(D3D11_CULL_BACK, D3D11_FILL_SOLID, true, true);
	KdDirect3D::Instance().WorkDevContext()->RSSetState(rs);
	rs->Release();

	D3D11_RECT rc{};
	rc.left = rect.x;
	rc.top = rect.y;
	rc.right = rect.x + rect.width;
	rc.bottom = rect.y + rect.height;
	KdDirect3D::Instance().WorkDevContext()->RSSetScissorRects(1, &rc);
}

void KdSpriteShader::DrawFont(std::shared_ptr<KdFontSprite>& fontSprite, const Math::Vector2& Pos, const Math::Color* color, const int antiAliasingFlag, float scale, const Math::Vector2& pivot = { 0.5f, 0.5f }, const Math::Color* outlineColor = &kBlackColor, int outlineThickness = 1)
{
	if (fontSprite == nullptr)					return;
	if (fontSprite->GetTexList().size() == 0)	return;

	bool bBgn = m_isBegin;
	if (!bBgn)Begin();

	float lineHeight = (float)fontSprite->GetTexList()[0]->FontTex->GetInfo().Height * scale;

	//------------------------------------------------
	// 基準点補正のため、テキストブロックの幅・高さを先に計算
	//------------------------------------------------
	float blockWidth = 0.0f;
	float blockHeight = lineHeight;
	{
		float lineWidth = 0.0f;
		for (auto& data : fontSprite->GetTexList())
		{
			if (data->Code == '\n')
			{
				blockWidth = std::max(blockWidth, lineWidth);
				lineWidth = 0.0f;
				blockHeight += lineHeight;
			}
			else
			{
				lineWidth += (float)data->FontTex->GetInfo().Width * scale;
			}
		}
		blockWidth = std::max(blockWidth, lineWidth);
	}

	Math::Vector2 basePos = Pos;
	basePos.x -= pivot.x * blockWidth;
	basePos.y -= pivot.y * blockHeight;

	//------------------------------------------------
	// 実際に1文字ずつ描画するローカル関数
	//------------------------------------------------
	auto DrawGlyphs = [&](const Math::Vector2& offset, const Math::Color* drawColor)
		{
			if (drawColor) {
				m_cb0.Work().Color = *drawColor;
			}
			m_cb0.Write();

			float			_moveX = 0;
			Math::Vector2	_pos = { basePos.x + offset.x, basePos.y + offset.y };

			for (auto& data : fontSprite->GetTexList())
			{
				if (data->Code == '\n')
				{
					_pos.x -= _moveX;
					_pos.y -= lineHeight;
					_moveX = 0;
				}
				else
				{
					KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(0, 1, data->FontTex->WorkSRViewAddress());

					Math::Vector2 uvMin = { 0, 0 };
					Math::Vector2 uvMax = { 1, 1 };

					float imageW = (float)data->FontTex->GetInfo().Width * scale;
					float imageH = (float)data->FontTex->GetInfo().Height * scale;
					float x1 = _pos.x;
					float y1 = _pos.y;
					float x2 = x1 + imageW;
					float y2 = y1 + imageH;

					Vertex vertex[] = {
						{ {x1, y1, 0},	{uvMin.x, uvMax.y} },
						{ {x1, y2, 0},	{uvMin.x, uvMin.y} },
						{ {x2, y1, 0},	{uvMax.x, uvMax.y} },
						{ {x2, y2, 0},	{uvMax.x, uvMin.y} }
					};
					KdDirect3D::Instance().DrawVertices(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP, 4, vertex, sizeof(Vertex));

					_pos.x += imageW;
					_moveX += imageW;
				}
			}
		};

	//------------------------------------------------
	// アウトライン（本体の下敷きとして周囲に複数回描画）
	//------------------------------------------------
	if (outlineColor && outlineThickness > 0)
	{
		Math::Color col = *outlineColor;
		col.w = color->w;

		for (int oy = -outlineThickness; oy <= outlineThickness; oy++)
		{
			for (int ox = -outlineThickness; ox <= outlineThickness; ox++)
			{
				if (ox == 0 && oy == 0) continue;
				DrawGlyphs({ (float)ox, (float)oy }, &col);
			}
		}
	}

	//------------------------------------------------
	// 本体描画
	//------------------------------------------------
	DrawGlyphs({ 0, 0 }, color);

	ID3D11ShaderResourceView* srv = nullptr;
	KdDirect3D::Instance().WorkDevContext()->PSSetShaderResources(0, 1, &srv);

	if (!bBgn)End();
}

void KdSpriteShader::DrawFont(const Math::Vector2& Pos, const Math::Color* color, const char* format, ...)
{
	char tmpStr[128]{};
	va_list argptr;
	va_start(argptr, format);
	vsprintf_s(tmpStr, format, argptr);
	va_end(argptr);
	std::shared_ptr<KdFontSprite> fontSprite = KdFontManager::Instance().CreateFontTexture(0, tmpStr, false);

	DrawFont(fontSprite, Pos, color, 0, 1.0f);
}

void KdSpriteShader::DrawFont(const Math::Vector2& Pos, const Math::Color* color, float scale, const char* format, ...)
{
	char tmpStr[128]{};
	va_list argptr;
	va_start(argptr, format);
	vsprintf_s(tmpStr, format, argptr);
	va_end(argptr);
	std::shared_ptr<KdFontSprite> fontSprite = KdFontManager::Instance().CreateFontTexture(0, tmpStr, false);

	DrawFont(fontSprite, Pos, color, 0, scale);
}

void KdSpriteShader::DrawFont(const Math::Vector2& Pos, const Math::Color* color, float scale, const Math::Vector2& pivot, const Math::Color* outlineColor, int outlineThickness, const char* format, ...)
{
	char tmpStr[128]{};
	va_list argptr;
	va_start(argptr, format);
	vsprintf_s(tmpStr, format, argptr);
	va_end(argptr);
	std::shared_ptr<KdFontSprite> fontSprite = KdFontManager::Instance().CreateFontTexture(0, tmpStr, false);

	DrawFont(fontSprite, Pos, color, 0, scale, pivot, outlineColor, outlineThickness);
}