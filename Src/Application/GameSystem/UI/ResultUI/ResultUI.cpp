#include "ResultUI.h"

#include "../BaseUI/BaseUI.h"

#include "../../../main.h"

#include "AssetManager.h"

void ResultUI::Init()
{
	// マウスを非表示
	Application::Instance().SetCursorVisible(true);

	m_spBackTex = std::make_shared<KdTexture>();
	m_spBackTex->Load(ASSET_MGR.GetFilePath("TransitionTex"));

	m_backCol = { 1,1,1,0 };
	m_alpha = 0.0f;
	m_isClear = false;
	m_clearFrame = 0;

	// 勝敗のアニメーション画像を読み込む(00～15)
	m_animFrame = 0.0f;
	m_spAnimTexList.clear();

	const char* _prefix = (m_resultType == ResultType::eVictory) ? "VictoryAnim" : "DefeatAnim";

	for (int i = 0; i < kAnimFrameNum; ++i)
	{
		char _key[64];
		sprintf_s(_key, "%s%02dTex", _prefix, i);

		m_spAnimTexList.push_back(KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(_key)));
	}
}

void ResultUI::PreUpdate()
{
	auto it = m_uiList.begin();

	// 期限切れのUIはリストから削する
	while (it != m_uiList.end())
	{
		if ((*it)->IsExpired())
		{
			m_uiList.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void ResultUI::Update()
{
	// 背景色を付ける
	{
		if (m_alpha >= kMaxAlpha)
		{
			m_alpha = kMaxAlpha;
			m_clearFrame += Application::Instance().GetDeltaTime() * 60;

			// 画像が出ている間、アニメーションを進める
			m_animFrame += Application::Instance().GetDeltaTime() * kAnimFps;

			// 往復の1周分を超えたら、同じ並びの位置に戻す(数値が増え続けないように)
			const int _span = kAnimFrameNum - 1 - kAnimLoopStart;	// 往復の幅(15 - 11 = 4)
			const float _period = static_cast<float>(_span * 2);	// 往復の1周(8コマ)

			if (m_animFrame >= (kAnimFrameNum - 1) + _period)
			{
				m_animFrame -= _period;
			}
		}
		else
		{
			m_alpha += 0.01f * Application::Instance().GetDeltaTime() * 60;
		}

		if (m_clearFrame > 30)
		{
			m_isClear = true;
		}

		m_backCol = { 1,1,1,m_alpha };
	}

	for (auto& ui : m_uiList)
	{
		ui->Update();
	}
}

void ResultUI::DrawSprite()
{
	KdShaderManager::Instance().m_spriteShader.DrawTex(m_spBackTex, 0, 0, 1280, 720, nullptr, &m_backCol);

	for (auto& ui : m_uiList)
	{
		ui->DrawSprite();
	}

	if (m_alpha == kMaxAlpha)
	{
		// 勝敗のアニメーション
		const int _index = GetAnimIndex();
		if (_index < static_cast<int>(m_spAnimTexList.size()) && m_spAnimTexList[_index])
		{
			KdShaderManager::Instance().m_spriteShader.DrawTex(m_spAnimTexList[_index].get(), 0, 120);
		}
	}
}

int ResultUI::GetAnimIndex() const
{
	const int _step = static_cast<int>(m_animFrame);

	// 最初は 0 → 15 まで順番に進む
	if (_step < kAnimFrameNum)
	{
		return _step;
	}

	// その後は、15 と 11 の間を往復する
	const int _span = kAnimFrameNum - 1 - kAnimLoopStart;
	const int _k = (_step - (kAnimFrameNum - 1)) % (_span * 2);

	return (_k <= _span)
		? (kAnimFrameNum - 1 - _k)		// 15 → 11 へ戻る
		: (kAnimLoopStart + (_k - _span));	// 11 → 15 へ進む
}
