#pragma once

class KnockBackBase;

class KnockBackManager
{
public:

	void Init();

	void Update();

	// リストへ追加
	void AddKnockBack(const std::shared_ptr<KnockBackBase>& _knockBack)
	{
		m_knockBackList.push_back(_knockBack);
	}

private:

	// ノックバックのリスト
	std::list<std::shared_ptr<KnockBackBase>> m_knockBackList = {};

private:

	KnockBackManager() {}
	~KnockBackManager() {}

public:

	// シングルトンパターン
	static KnockBackManager& Instance()
	{
		static KnockBackManager instance;
		return instance;
	}

};