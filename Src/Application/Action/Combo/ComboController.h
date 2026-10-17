#pragma once

#include "ComboData.h"

// ===========================================================================
// コンボの進行を判断するクラス
//
// 「今どの技か」「先行入力があるか」「いつ次の技へ移るか」だけを扱う。
// Player や Attack には触らない。結果(次に始める技)を返すので、
// 実際のアニメーション再生や Attack の生成は呼び出し側(Player)が行う。
//
// 使い方
//   入力があったとき  … コンボ中でなければ Start()、コンボ中なら PushInput()
//   毎フレーム        … コンボ中なら Update() を呼び、結果に従う
// ===========================================================================
class ComboController
{
public:

	// Update() の結果
	struct Result
	{
		enum class Type
		{
			None,			// 何も起きなかった
			StartAttack,	// 次の技を始める(pAttack)
			End				// コンボが終わった(Idleへ戻す)
		};

		Type				type = Type::None;
		const AttackData* pAttack = nullptr;
	};

	// データを設定する(コンボ中なら終了する)
	void SetData(const std::shared_ptr<const ComboData>& spData);

	// コンボ中か
	bool IsActive() const { return m_nodeIndex >= 0; }

	// 何もしていない状態から、入力で最初の技を始める
	// 始められたらその技を返す。その入力で始まる技が無ければ nullptr
	const AttackData* Start(ComboInput input);

	// コンボ中の入力。先行入力として、最初の1つだけ覚える
	// 受付時間の外や、今の技から続かない入力は覚えない
	void PushInput(ComboInput input);

	// コンボ中に毎フレーム呼ぶ
	//   deltaFrame      … Application::Instance().GetDeltaTime() * 60
	//   isHitWindowOver … 今の技の判定が出終わったか
	//   isAnimationEnd  … 今の技のアニメーションが終わったか
	Result Update(float deltaFrame, bool isHitWindowOver, bool isAnimationEnd);

	// コンボを強制的に終わらせる(敗北など)
	void Reset();

	// 今の技(コンボ中でなければ nullptr)
	const AttackData* GetCurrentAttack() const;
	// 今のノード(将来、次に押せる入力を表示するために使う)
	const ComboNode* GetCurrentNode() const;

	// 今の技が始まってからの経過フレーム
	float GetElapsedFrame() const { return m_elapsedFrame; }
	// Start() してから始めた技の数
	int GetStepCount() const { return m_stepCount; }

private:

	// ノードに入り、その技を返す
	const AttackData* EnterNode(int nodeIndex);

	std::shared_ptr<const ComboData> m_spData = nullptr;

	int		m_nodeIndex = -1;		// 今のノード(-1=コンボ中でない)
	float	m_elapsedFrame = 0.0f;	// 今の技が始まってからのフレーム数
	int		m_bufferedNode = -1;	// 先行入力で決まった次のノード(-1=なし)
	int		m_stepCount = 0;
};
