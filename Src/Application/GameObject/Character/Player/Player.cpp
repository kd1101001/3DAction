#include "Player.h"

#include "AssetManager.h"

void Player::Init()
{
	m_spModelWork = std::make_shared<KdModelWork>();
	m_spModelWork->SetModelData(ASSET_MGR.GetFilePath("DanceTagaku"));

	//PlayAnimation("Run", true, 0, 0, 5.0f);
	PlayAnimation("HappyJump", true, 5.0f);
}

void Player::Update()
{
	static int cnt = 0;

	cnt++;
	if (cnt == 160)PlayAnimation("Run", true, 10.0f, 0, 5.0f);

	// 更新処理の中に
	m_animator.AdvanceTime(m_spModelWork->WorkNodes(), m_animSpeed);
	m_spModelWork->CalcNodeMatrices();
}

void Player::DrawLit()
{
	if (!m_spModelWork) return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModelWork);
}

// アニメーション名で再生
void Player::PlayAnimation(const std::string& animName, bool isLoop, float blendTime, float startTime, float loopStartTime)
{
	if (!m_spModelWork) return;

	const auto& spAnimData = m_spModelWork->GetAnimation(animName);

	if (!spAnimData) return;

	// Blender のフレーム数 を Visual Studio のフレーム数に変換
	float _blendTime	 = blendTime	 / 24.0f * 60.0f;
	float _startTime	 = startTime	 / 24.0f * 60.0f;
	float _loopStartTime = loopStartTime / 24.0f * 60.0f;

	m_animator.SetAnimation(spAnimData, isLoop, _blendTime, _startTime, _loopStartTime);
}