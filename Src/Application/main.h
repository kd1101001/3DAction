#pragma once

//============================================================
// アプリケーションクラス
//	APP.～ でどこからでもアクセス可能
//============================================================
class Application
{
// メンバ
public:

	// アプリケーション実行
	void Execute();

	// アプリケーション終了
	void End()							{ m_endFlag = true; }

	HWND GetWindowHandle()		const	{ return m_window.GetWndHandle(); }
	int GetMouseWheelValue()	const	{ return m_window.GetMouseWheelVal(); }

	int		GetNowFPS()			const	{ return m_fpsController.m_nowfps; }
	int		GetMaxFPS()			const	{ return m_fpsController.m_maxFps; }

	void	StartSlowMotion(float duration, float slowScale)	{ m_hitStopController.SetSlowMotion(duration, slowScale); }
	void	StartHitStop(float duration)		{ m_hitStopController.SetHitStopTimer(duration); }

	float	GetDeltaTime()		const	{ return m_hitStopController.GetDeltaTime(); }		// 秒
	float	GetDeltaFrame()		const	{ return GetDeltaTime() * kBaseFps; }				// 60FPS換算(1.0 = 60FPSの1フレーム)

	bool	IsEditorMode()		const	{ return m_isEditorMode; }

	// isVisible : true でカーソル表示、false で非表示
	void SetCursorVisible(bool isVisible);
	
private:

	void KdBeginUpdate();
	void PreUpdate();
	void Update();
	void PostUpdate();
	void KdPostUpdate();

	void KdBeginDraw(bool usePostProcess = true);
	void PreDraw();
	void Draw();
	void PostDraw();
	void DrawSprite();
	void KdPostDraw();

	// アプリケーション初期化
	bool Init(int w, int h);

	// アプリケーション解放
	void Release();

	// カーソル画像の描画
	void DrawCursor();

	// ゲームウィンドウクラス
	KdWindow		m_window;

	// FPSコントローラー
	KdFPSController	m_fpsController;

	// ヒットストップコントローラー
	HitStopController m_hitStopController;

	// マウスの画像
	std::vector<std::weak_ptr<KdTexture>> m_wpCursorTex	= {};
	// マウスの座標
	Math::Vector2				m_cursorPos		= {};
	// マウス表示
	bool						m_isShowCursor	= false;

	// ゲーム終了フラグ trueで終了する
	bool		m_endFlag = false;

	bool		m_isEditorMode = true; // エディタモードかどうか

	// 「1フレームあたり」で書いた速度や加算量の基準FPS
	static constexpr float kBaseFps = 60.0f;

	// パッドの左スティックでカーソルを動かし、Aボタンを左クリックにする
	void UpdatePadCursor();
	void SendPadClick(bool isDown);

	static constexpr float kPadCursorSpeed = 900.0f;	// スティックを全部倒したときのカーソル速度(ピクセル/秒)

	bool m_isPadClick = false;							// パッドのAボタンでクリックを送っている最中か
	Math::Vector2 m_padCursorRemain = {};				// 整数にできずに余った移動量(遅い動きでも止まらないように)

//=====================================================
// シングルトンパターン
//=====================================================
private:
	// 
	Application() {}

public:
	static Application &Instance(){
		static Application Instance;
		return Instance;
	}
};
