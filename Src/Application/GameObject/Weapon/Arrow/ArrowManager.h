#pragma once

class Arrow;

//struct sbArrow
//{
//	DirectX::XMFLOAT3 pos = {};
//	float speed = 0;			//16
//
//	DirectX::XMFLOAT3 dir = {};
//	int dummy = 0;				//32
//
//	Math::Matrix mWorld = Math::Matrix::Identity;
//								//64
//};

class Player;

class ArrowManager : public KdGameObject
{
public:

	ArrowManager();
	~ArrowManager();

	void Init()				override;
	void PreUpdate()		override;
	void Update()			override;
	void DrawLitMDInstanced()	override;

	void SetPlayer(const std::shared_ptr<Player>& player)
	{
		m_wpPlayer = player;
	}

	void SetPlayFlg(bool isPlay);

	void Clear();

private:

	// GPUからデータを読み込む
	void ReadData(void* pDstData, UINT size);

	// デルタタイム定数バッファ
	struct cbDeltaTime
	{
		float DeltaTime = 0.0f;
		int _blank[3] = {};
	};

	std::shared_ptr<Arrow>			m_spArrow = nullptr;
	std::shared_ptr<KdModelData>	m_spModel = nullptr;

	std::weak_ptr<Player>			m_wpPlayer;

	// 矢の最大数
	static constexpr UINT			kMaxArrowNum = 100;

	KdBuffer						m_arrowBuffer;
	std::vector<std::shared_ptr<Arrow>>				m_arrowVec = {};
	//std::vector<sbArrow>			m_arrowBufferVec = {};

	ID3D11ComputeShader*			m_pCS_Arrow = nullptr;
	KdConstantBuffer<cbDeltaTime>	m_cbDeltaTime;


	float m_shotTimer = 0.0f;
	static constexpr float kShotInterval = 150.0f;

	static constexpr int kInitPosNum = 3;

	// 矢を発射する初期位置
	static constexpr Math::Vector3 kArrowInitPos[kInitPosNum]
	{
		{51,12,43},
		{51,12,32},
		{51,12,21}
	};

	// 発射グループ1つ分の管理情報
	struct ArrowGroup
	{
		int groupId = 0;
		int sphereId = 0;
		std::weak_ptr<Arrow> wpArrow;
		Math::Vector3 startPos;
		Math::Vector3 targetPos;
		Math::Vector3 nowPos;
		float distance = 0;
		float ratio = 0;
	};

	std::vector<ArrowGroup> m_activeGroups;
	int m_nextGroupId = 0;

	// エフェクトフラグ
	bool m_isEffect = false;

	void ShotArrowGroup();			// 15本まとめて1グループとして発射
	std::shared_ptr<Arrow> ShotArrow(int groupId, const Math::Vector3& targetPos, bool isEffect);	// 1本発射(所属グループIDを付与)
	void UpdateColorSpheres();		// グループの生存状況に応じてカラースフィアを更新
	void UpdateCalcDistance(std::vector<ArrowGroup>::iterator itr);

	void WriteArrowBuffer();
	void DispatchDeltaTime();

	// 矢を飛ばすか
	bool m_isPlay = false;
};