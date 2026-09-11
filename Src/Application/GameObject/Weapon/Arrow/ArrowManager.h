#pragma once

class Arrow;

struct sbArrow
{
	DirectX::XMFLOAT3 pos = {};
	float speed = 0;			//16

	DirectX::XMFLOAT3 dir = {};
	int dummy = 0;				//32

	Math::Matrix mWorld = Math::Matrix::Identity;
								//64
};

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
	std::vector<sbArrow>			m_arrowBufferVec = {};

	ID3D11ComputeShader*			m_pCS_Arrow = nullptr;
	KdConstantBuffer<cbDeltaTime>	m_cbDeltaTime;


	float m_shotTimer = 0.0f;
	static constexpr float kShotInterval = 120.0f;
	void ShotArrow();

	void WriteArrowBuffer();
	void DispatchDeltaTime();
};