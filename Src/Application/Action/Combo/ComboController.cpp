#include "ComboController.h"

void ComboController::SetData(const std::shared_ptr<const ComboData>& spData)
{
	m_spData = spData;

	Reset();
}

const AttackData* ComboController::Start(ComboInput input)
{
	if (!m_spData) return nullptr;

	const ComboNode* _pStart = m_spData->GetNode(ComboData::kStartNode);
	if (!_pStart) return nullptr;

	const int _next = _pStart->next[(int)input];
	if (_next < 0) return nullptr;

	m_stepCount = 0;

	return EnterNode(_next);
}

void ComboController::PushInput(ComboInput input)
{
	if (!IsActive()) return;

	// 先行入力は、最初の1つだけ受け付ける
	if (m_bufferedNode >= 0) return;

	const ComboNode* _pNode = m_spData->GetNode(m_nodeIndex);
	const AttackData* _pAttack = _pNode->pAttack;

	// 受付時間の外
	if (m_elapsedFrame < _pAttack->inputStart) return;
	if (_pAttack->inputEnd >= 0.0f && m_elapsedFrame > _pAttack->inputEnd) return;

	// 今の技から続かない入力は、覚えない(覚えると、あとで正しい入力が入らなくなる)
	const int _next = _pNode->next[(int)input];
	if (_next < 0) return;

	m_bufferedNode = _next;
}

ComboController::Result ComboController::Update(float deltaFrame, bool isHitWindowOver, bool isAnimationEnd)
{
	Result _result;

	if (!IsActive()) return _result;

	const ComboNode* _pNode = m_spData->GetNode(m_nodeIndex);
	const AttackData* _pAttack = _pNode->pAttack;

	// ----------------------------------------------------
	// 次の技へ移ってよいか
	//   cancelableFrame が指定されていれば、そのフレームを過ぎたら移れる
	//   (判定の終わりを待つ技は、判定が出終わってから)
	//   指定が無い、またはアニメーションが終わったら、そこで移れる
	// ----------------------------------------------------
	bool _canTransition = isAnimationEnd;

	if (_pAttack->cancelableFrame >= 0.0f)
	{
		const bool _isFrameReached = (m_elapsedFrame >= _pAttack->cancelableFrame);
		const bool _isHitOk = !_pAttack->isWaitHitEnd || isHitWindowOver;

		_canTransition = _canTransition || (_isFrameReached && _isHitOk);
	}

	if (_canTransition)
	{
		// 先行入力があればそれ、無ければ自動で進む先
		const int _next = (m_bufferedNode >= 0) ? m_bufferedNode : _pNode->autoNext;

		if (_next >= 0)
		{
			_result.type = Result::Type::StartAttack;
			_result.pAttack = EnterNode(_next);
			return _result;
		}

		// 次が無く、アニメーションも終わったら、コンボ終了
		if (isAnimationEnd)
		{
			Reset();

			_result.type = Result::Type::End;
			return _result;
		}
	}

	m_elapsedFrame += deltaFrame;

	return _result;
}

void ComboController::Reset()
{
	m_nodeIndex = -1;
	m_elapsedFrame = 0.0f;
	m_bufferedNode = -1;
}

const AttackData* ComboController::GetCurrentAttack() const
{
	const ComboNode* _pNode = GetCurrentNode();

	return _pNode ? _pNode->pAttack : nullptr;
}

const ComboNode* ComboController::GetCurrentNode() const
{
	if (!m_spData || !IsActive()) return nullptr;

	return m_spData->GetNode(m_nodeIndex);
}

const AttackData* ComboController::EnterNode(int nodeIndex)
{
	m_nodeIndex = nodeIndex;
	m_elapsedFrame = 0.0f;
	m_bufferedNode = -1;
	++m_stepCount;

	return m_spData->GetNode(nodeIndex)->pAttack;
}
