#pragma once

class BaseUI
{
public:
	BaseUI() {}
	~BaseUI() {}

	virtual void Init() {}
	virtual void Update() {}
	virtual void DrawSprite();

	// ======================================
	// 画像の設定
	// -----
	// ①画像の実体化
	// ②アセットマネージャーで画像のロード
	// ======================================
	virtual void SetAsset(const std::string& _texName);

	// 画像の配置位置を設定
	virtual void SetPos(const Math::Vector2& _pos) { m_pos = _pos; }

	// 画像のサイズをセット
	virtual void SetSize(const Math::Vector2& size) { m_size = size; }

	// 中心点の設定
	virtual void SetPivot(const Math::Vector2& pivot) { m_pivot = pivot; }

	// 期限フラグの設定
	void SetExpired(const bool _isExpired) { m_isExpired = _isExpired; }

	// 切り取り範囲
	void SetRectangle(const Math::Rectangle& rect)
	{
		m_rect	 = rect;
		m_isRect = true;
	}

	// 期限フラグの取得
	bool IsExpired() const { return m_isExpired; }

	// サイズを取得
	const Math::Vector2& GetSize()const { return m_size; }

private:

	void DrawTex();
	void DrawTex(const Math::Rectangle& rect);

	// 画像変数
	std::shared_ptr<KdTexture>	m_spTex = nullptr;

	// 描画位置
	Math::Vector2				m_pos = {};

	// 期限フラグ
	bool						m_isExpired = false;

	// 画像のサイズ
	Math::Vector2				m_size = {};

	// 中心点
	Math::Vector2				m_pivot = { 0.5f,0.5f };

	// 切り取り範囲
	Math::Rectangle				m_rect = {};

	// 切り取り範囲をしようしているか？
	bool						m_isRect = false;
};