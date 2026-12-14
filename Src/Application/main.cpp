#include "main.h"

#include "Scene/SceneManager.h"

#include "Editor/MapEditor/MapEditor.h"

#include "GameSystem/SpriteEffect/SpriteEffectManager.h"

#include "../Framework/Input/Controller/Controller.h"

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// エントリーポイント
// アプリケーションはこの関数から進行する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_  HINSTANCE, _In_ LPSTR, _In_ int)
{
	// メモリリークを知らせる
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	// COM初期化
	if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)))
	{
		CoUninitialize();

		return 0;
	}

	// mbstowcs_s関数で日本語対応にするために呼ぶ
	setlocale(LC_ALL, "japanese");

	//===================================================================
	// 実行]
	//===================================================================
	Application::Instance().Execute();

	// COM解放
	CoUninitialize();

	return 0;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// マウスを表示するか？
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::SetCursorVisible(bool isVisible)
{
	m_isShowCursor = isVisible;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新開始
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::KdBeginUpdate()
{
	// 入力状況の更新
	KdInputManager::Instance().Update();
	Controller::Instance().Update(m_isShowCursor);
	UpdatePadCursor();

	// 空間環境の更新
	KdShaderManager::Instance().WorkAmbientController().Update();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新終了
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::KdPostUpdate()
{
	// 3DSoundListnerの行列を更新
	KdAudioManager::Instance().SetListnerMatrix(KdShaderManager::Instance().GetCameraCB().mView.Invert());
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新の前処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::PreUpdate()
{
	SceneManager::Instance().PreUpdate();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::Update()
{
	SceneManager::Instance().Update();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション更新の後処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::PostUpdate()
{
	SceneManager::Instance().PostUpdate();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画開始
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::KdBeginDraw(bool usePostProcess)
{
	KdDirect3D::Instance().ClearBackBuffer();

	KdShaderManager::Instance().WorkAmbientController().Draw();

	if (!usePostProcess) return;
	KdShaderManager::Instance().m_postProcessShader.Draw();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画終了
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::KdPostDraw()
{
	// Imguiのレンダリング
	//KdDebugGUI::Instance().GuiProcess();
	if (m_isEditorMode)
	{
		MapEditor::Instance().GuiProcess();
	}

	// BackBuffer -> 画面表示
	KdDirect3D::Instance().WorkSwapChain()->Present(0, 0);
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画の前処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::PreDraw()
{
	SceneManager::Instance().PreDraw();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::Draw()
{
	SceneManager::Instance().Draw();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション描画の後処理
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::PostDraw()
{
	// 画面のぼかしや被写界深度処理の実施
	KdShaderManager::Instance().m_postProcessShader.PostEffectProcess();

	// 現在のシーンのデバッグ描画
	SceneManager::Instance().DrawDebug();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 2Dスプライトの描画
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::DrawSprite()
{
	SceneManager::Instance().DrawSprite();

	// カーソルは全UIの上に描く
	DrawCursor();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション初期設定
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
bool Application::Init(int w, int h)
{
	//===================================================================
	// ウィンドウ作成
	//===================================================================
	if (m_window.Create(w, h, "百斬一閃", "Window") == false) {
		MessageBoxA(nullptr, "ウィンドウ作成に失敗", "エラー", MB_OK);
		return false;
	}

	//===================================================================
	// フルスクリーン確認
	//===================================================================
	bool bFullScreen = false;
	//if (MessageBoxA(m_window.GetWndHandle(), "フルスクリーンにしますか？", "確認", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
	//	bFullScreen = true;
	//}

	//===================================================================
	// Direct3D初期化
	//===================================================================

	// デバイスのデバッグモードを有効にする
	bool deviceDebugMode = false;
#ifdef _DEBUG
	deviceDebugMode = true;
#endif

	// Direct3D初期化
	std::string errorMsg;
	if (KdDirect3D::Instance().Init(m_window.GetWndHandle(), w, h, deviceDebugMode, errorMsg) == false) {
		MessageBoxA(m_window.GetWndHandle(), errorMsg.c_str(), "Direct3D初期化失敗", MB_OK | MB_ICONSTOP);
		return false;
	}

	// フルスクリーン設定
	if (bFullScreen) {
		HRESULT hr;

		hr = KdDirect3D::Instance().SetFullscreenState(TRUE, 0);
		if (FAILED(hr))
		{
			MessageBoxA(m_window.GetWndHandle(), "フルスクリーン設定失敗", "Direct3D初期化失敗", MB_OK | MB_ICONSTOP);
			return false;
		}
	}

	//===================================================================
	// アセットマネージャー初期化
	//===================================================================
	ASSET_MGR.Init();

	//===================================================================
	// imgui初期化
	//===================================================================
	//KdDebugGUI::Instance().GuiInit(w, h);

	//===================================================================
	// シーンマネージャーの初期化
	//===================================================================
	SceneManager::Instance().Init();

	//===================================================================
	// 自作マップエディタ初期化
	//===================================================================
	MapEditor::Instance().GuiInit(w, h);
	DragAcceptFiles(m_window.GetWndHandle(), TRUE);

	//===================================================================
	// シェーダー初期化
	//===================================================================
	KdShaderManager::Instance().Init();
	//KdShaderManager::Instance().WorkAmbientController().SetDirLight({ 1, -2, 1 }, { 1.25f, 1.0f, 0.8f });
	KdShaderManager::Instance().WorkAmbientController().SetDistanceFog
	(
		Math::Vector3(0.72f, 0.65f, 0.75f),
		0.01f
	);
	KdShaderManager::Instance().WorkAmbientController().SetFogEnable(true, false);

	//===================================================================
	// エフェクシアの生成
	//===================================================================
	KdEffekseerManager::GetInstance().Create(w, h);

	//===================================================================
	// オーディオ初期化
	//===================================================================
	KdAudioManager::Instance().Init();

	//===================================================================
	// フォント初期化
	//===================================================================
	KdFontManager::Instance().Init(GetWindowHandle());
	KdFontManager::Instance().AddFont(0, "HGS行書体", 64);

	//===================================================================
	// スプライトエフェクト初期化
	//===================================================================
	SpriteEffectManager::Instance().Init();

	//===================================================================
	// 最初のシーンの開始
	// 全マネージャー初期化後に Enter する
	//===================================================================
	SceneManager::Instance().Start();

	//===================================================================
	// ゲーム固有の初期化
	//===================================================================
	// 例えばカーソルを消したい場合
	//ShowCursor(false);
	// カウンタが負になるまで減らす
	while (ShowCursor(FALSE) >= 0) {}
	SetCursorVisible(true);
	m_wpCursorTex.push_back(KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("CursorHoverTex")));
	m_wpCursorTex.push_back(KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath("CursorClickTex")));

	return true;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// アプリケーション実行
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::Execute()
{
	KdCSVData windowData("Asset/Data/WindowSettings.csv");
	const std::vector<std::string>& sizeData = windowData.GetLine(0);

	//===================================================================
	// 初期設定(ウィンドウ作成、Direct3D初期化など)
	//===================================================================
	if (Application::Instance().Init(atoi(sizeData[0].c_str()), atoi(sizeData[1].c_str())) == false) {
		return;
	}

	//===================================================================
	// ゲームループ
	//===================================================================

	// 時間
	m_fpsController.Init();

	// ループ
	while (1)
	{
		// 処理開始時間Get
		m_fpsController.UpdateStartTime();

		// ゲーム終了指定があるときはループ終了
		if (m_endFlag)
		{
			break;
		}

		//=========================================
		//
		// ウィンドウ関係の処理
		//
		//=========================================

		// ウィンドウのメッセージを処理する
		m_window.ProcessMessage();

		// ウィンドウが破棄されてるならループ終了
		if (m_window.IsCreated() == false)
		{
			break;
		}

		if (GetAsyncKeyState(VK_ESCAPE))
		{
			// カウンタが正になるまで増やす
			while (ShowCursor(TRUE) < 0) {}

			if (MessageBoxA(m_window.GetWndHandle(), "本当にゲームを終了しますか？",
				"終了確認", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES)
			{
				End();
			}
		}

		//=========================================
		//
		// アプリケーション更新処理
		//
		//=========================================

		KdBeginUpdate();
		{
			PreUpdate();

			Update();

			PostUpdate();
		}
		KdPostUpdate();

		//=========================================
		//
		// アプリケーション描画処理
		//
		//=========================================

		KdBeginDraw();
		{
			PreDraw();

			Draw();

			PostDraw();

			DrawSprite();
		}
		KdPostDraw();

		//=========================================
		//
		// フレームレート制御
		//
		//=========================================

		m_fpsController.Update();

		//=========================================
		// 
		// ヒットストップ処理
		// 
		//=========================================

		m_hitStopController.Update(m_fpsController.GetDeltaTime());

		std::string titleBar = "百斬一閃｜FPS:" + std::to_string(m_fpsController.m_nowfps);
		SetWindowTextA(m_window.GetWndHandle(), titleBar.c_str());
	}

	//===================================================================
	// アプリケーション解放
	//===================================================================
	Release();
}

// アプリケーション終了
void Application::Release()
{
	SpriteEffectManager::Instance().Release();

	KdInputManager::Instance().Release();

	MapEditor::Instance().GuiRelease();

	SceneManager::Instance().Release();

	KdShaderManager::Instance().Release();

	KdAudioManager::Instance().Release();

	KdFontManager::Instance().Release();

	KdAssets::Instance().Release();

	KdDirect3D::Instance().Release();

	// ウィンドウ削除
	m_window.Release();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 自作カーソルの描画
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::DrawCursor()
{
	// マップエディターを開いている間は、Windows標準のカーソルを使う
	if (!MapEditor::Instance().IsExpired())
	{
		// カウンタが正になるまで増やす
		while (ShowCursor(TRUE) < 0) {}

		return;
	}

	// エディタ中はWindowsのカーソルを使う
	if (m_isEditorMode)
	{
		// カウンタが負になるまで減らす
		while (ShowCursor(FALSE) >= 0) {}
	}
	else
	{
		// カウンタが正になるまで増やす
		while (ShowCursor(TRUE) < 0) {}

		return;
	}

	// マウス表示フラグ
	if (!m_isShowCursor) return;

	std::shared_ptr<KdTexture> _spTex =
		GetAsyncKeyState(VK_LBUTTON) & 0x8000 ?
		m_wpCursorTex[1].lock() :
		m_wpCursorTex[0].lock();

	if (!_spTex) return;

	// マウス座標(クライアント座標)を取得
	POINT _mousePos = {};
	GetCursorPos(&_mousePos);
	ScreenToClient(m_window.GetWndHandle(), &_mousePos);

	RECT _clientRect = {};
	GetClientRect(m_window.GetWndHandle(), &_clientRect);

	// 2D座標(画面中心が原点・上が+Y)に変換
	const float _x = _mousePos.x - (_clientRect.right - _clientRect.left) * 0.5f;
	const float _y = (_clientRect.bottom - _clientRect.top) * 0.5f - _mousePos.y;

	// 切っ先(画像の左上から3,3)がマウス位置に来るよう、画像の中心をずらす
	const float _hotSpot = 3.0f;
	const float _halfW = _spTex->GetWidth() * 0.5f;
	const float _halfH = _spTex->GetHeight() * 0.5f;

	auto& _sprite = KdShaderManager::Instance().m_spriteShader;
	_sprite.Begin();
	_sprite.SetMatrix(Math::Matrix::Identity);	// UIで設定した行列が残らないように戻す
	_sprite.DrawTex(_spTex.get(),
		static_cast<int>(_x + _halfW - _hotSpot),
		static_cast<int>(_y - _halfH + _hotSpot));
	_sprite.End();
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// パッドでカーソルを動かす(タイトル・リザルトなど、カーソルを出している間だけ)
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
void Application::UpdatePadCursor()
{
	Controller& _ctrl = Controller::Instance();

	// カーソルを出していて、パッドがつながり、このウィンドウが前面で、マップエディターを閉じている間だけ
	const bool _isEnable = m_isShowCursor
		&& _ctrl.IsPadConnected()
		&& MapEditor::Instance().IsExpired()
		&& GetForegroundWindow() == m_window.GetWndHandle();

	if (!_isEnable)
	{
		// 押したまま無効になったら、押しっぱなしにならないよう離す
		if (m_isPadClick)
		{
			SendPadClick(false);
			m_isPadClick = false;
		}
		m_padCursorRemain = {};
		return;
	}

	// ---- 移動(スティックの上が+なので、画面のYとは逆) ----
	const Math::Vector2& _stick = _ctrl.GetPadLeftStick();
	if (_stick.LengthSquared() > 0.0f)
	{
		const float _move = kPadCursorSpeed * m_fpsController.GetDeltaTime();
		m_padCursorRemain.x += _stick.x * _move;
		m_padCursorRemain.y -= _stick.y * _move;

		const int _dx = static_cast<int>(m_padCursorRemain.x);
		const int _dy = static_cast<int>(m_padCursorRemain.y);
		m_padCursorRemain.x -= static_cast<float>(_dx);
		m_padCursorRemain.y -= static_cast<float>(_dy);

		POINT _pos = {};
		GetCursorPos(&_pos);
		_pos.x += _dx;
		_pos.y += _dy;

		// ウィンドウの外へ出ないようにする
		RECT _clientRect = {};
		GetClientRect(m_window.GetWndHandle(), &_clientRect);
		POINT _topLeft = { _clientRect.left, _clientRect.top };
		POINT _bottomRight = { _clientRect.right, _clientRect.bottom };
		ClientToScreen(m_window.GetWndHandle(), &_topLeft);
		ClientToScreen(m_window.GetWndHandle(), &_bottomRight);

		_pos.x = std::clamp(_pos.x, _topLeft.x, _bottomRight.x - 1);
		_pos.y = std::clamp(_pos.y, _topLeft.y, _bottomRight.y - 1);

		SetCursorPos(_pos.x, _pos.y);

		// 自分で動かした分は、「マウスを触った」と数えない
		_ctrl.SyncCursorPos();
	}

	// ---- Aボタン = 左クリック ----
	const bool _isClick = (_ctrl.GetPadButtons() & XINPUT_GAMEPAD_A) != 0;
	if (_isClick != m_isPadClick)
	{
		SendPadClick(_isClick);
		m_isPadClick = _isClick;
	}
}

void Application::SendPadClick(bool isDown)
{
	INPUT _input = {};
	_input.type = INPUT_MOUSE;
	_input.mi.dwFlags = isDown ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
	SendInput(1, &_input, sizeof(INPUT));
}