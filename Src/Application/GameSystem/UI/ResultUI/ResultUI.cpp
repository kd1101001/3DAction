#include "ResultUI.h"

#include "../../../main.h"

namespace
{
	// 背景
	constexpr const char* kBackTexName = "TransitionTex";
	constexpr float kMaxAlpha = 0.5f;				// 背景の濃さの上限
	constexpr float kFadeSpeed = 0.01f;				// 背景が濃くなる速さ(1フレームあたり)
	constexpr float kClearWaitFrame = 30.0f;		// 背景が濃くなり切ってから、ボタンを出すまでのフレーム数
	constexpr int kScreenWidth = 1280;
	constexpr int kScreenHeight = 720;

	// 勝敗のアニメーション画像: "<接頭辞>00Tex" 〜 "<接頭辞>15Tex"
	constexpr const char* kVictoryAnimPrefix = "VictoryAnim";
	constexpr const char* kDefeatAnimPrefix = "DefeatAnim";
	constexpr int   kAnimFrameNum = 16;				// 画像の枚数
	constexpr int   kAnimLastFrame = kAnimFrameNum - 1;
	constexpr int   kAnimLoopStart = 11;			// 往復する範囲の下限(上限は最後の画像)
	constexpr int   kAnimSpan = kAnimLastFrame - kAnimLoopStart;	// 往復の幅
	constexpr int   kAnimPeriod = kAnimSpan * 2;	// 往復の1周分のコマ数
	constexpr float kAnimFps = 15.0f;				// 1秒に進める枚数
	constexpr int   kAnimDrawX = 0;
	constexpr int   kAnimDrawY = 120;
}

void ResultUI::Init()
{
	// マウスを表示
	Application::Instance().SetCursorVisible(true);

	m_spBackTex = std::make_shared<KdTexture>();
	m_spBackTex->Load(ASSET_MGR.GetFilePath(kBackTexName));

	m_backCol = { 1.0f, 1.0f, 1.0f, 0.0f };
	m_alpha = 0.0f;
	m_isClear = false;
	m_clearFrame = 0.0f;

	// 勝敗のアニメーション画像を読み込む
	m_animFrame = 0.0f;
	m_spAnimTexList.clear();

	const char* _prefix = (m_resultType == ResultType::eVictory) ? kVictoryAnimPrefix : kDefeatAnimPrefix;

	for (int i = 0; i < kAnimFrameNum; ++i)
	{
		char _key[64];
		sprintf_s(_key, "%s%02dTex", _prefix, i);

		m_spAnimTexList.push_back(KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(_key)));
	}
}

void ResultUI::Update()
{
	if (m_alpha >= kMaxAlpha)
	{
		m_alpha = kMaxAlpha;
		m_clearFrame += Application::Instance().GetDeltaFrame();

		// 画像が出ている間、アニメーションを進める
		m_animFrame += Application::Instance().GetDeltaTime() * kAnimFps;

		// 往復の1周分を超えたら、同じ並びの位置に戻す(数値が増え続けないように)
		if (m_animFrame >= kAnimLastFrame + kAnimPeriod)
		{
			m_animFrame -= kAnimPeriod;
		}
	}
	else
	{
		m_alpha += kFadeSpeed * Application::Instance().GetDeltaFrame();
	}

	if (m_clearFrame > kClearWaitFrame)
	{
		m_isClear = true;
	}

	m_backCol = { 1.0f, 1.0f, 1.0f, m_alpha };
}

void ResultUI::DrawSprite()
{
	KdShaderManager::Instance().m_spriteShader.DrawTex(m_spBackTex, 0, 0, kScreenWidth, kScreenHeight, nullptr, &m_backCol);

	// 背景が濃くなり切ってから、勝敗のアニメーションを出す
	if (m_alpha >= kMaxAlpha)
	{
		const int _index = GetAnimIndex();
		if (_index < static_cast<int>(m_spAnimTexList.size()) && m_spAnimTexList[_index])
		{
			KdShaderManager::Instance().m_spriteShader.DrawTex(m_spAnimTexList[_index].get(), kAnimDrawX, kAnimDrawY);
		}
	}
}

int ResultUI::GetAnimIndex() const
{
	const int _step = static_cast<int>(m_animFrame);

	// 最初は 最初の画像 → 最後の画像 まで順番に進む
	if (_step < kAnimFrameNum)
	{
		return _step;
	}

	// その後は、最後の画像と往復の下限の間を往復する
	const int _k = (_step - kAnimLastFrame) % kAnimPeriod;

	return (_k <= kAnimSpan)
		? (kAnimLastFrame - _k)					// 最後 → 下限 へ戻る
		: (kAnimLoopStart + (_k - kAnimSpan));	// 下限 → 最後 へ進む
}
