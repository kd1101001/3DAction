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

	// 期限フラグの設定
	void SetExpired(const bool _isExpired) { m_isExpired = _isExpired; }

	// 期限フラグの取得
	bool IsExpired() const { return m_isExpired; }

private:

	// 画像変数
	std::shared_ptr<KdTexture> m_spTex = nullptr;

	// 描画位置
	Math::Vector2 m_pos = {};

	// 期限フラグ
	bool m_isExpired = false;

	// 画像のサイズ
	Math::Vector2 m_size = {};

};