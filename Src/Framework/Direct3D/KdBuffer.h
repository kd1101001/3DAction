#pragma once



//===============================================================
//
// 様々なバッファを作成・操作するクラス
//
// Direct3D11のID3D11Bufferを簡単に操作できるようにまとめたものです
//  (例)頂点バッファ、インデックスバッファ、定数バッファなど
//
//===============================================================
class KdBuffer {
public:

	//=================================================
	//
	// 取得
	//
	//=================================================

	// バッファインターフェイスを取得
	ID3D11Buffer*			GetBuffer() const { return m_pBuffer; }
	ID3D11Buffer* const*	GetAddress() const { return &m_pBuffer; }

	// バッファのサイズを取得
	UINT					GetBufferSize() const { return m_bufSize; }

	// 構造化バッファ用のSRV(ShaderResourceView)を取得
	// SRV = シェーダーから「読み取り専用」でアクセスするための入り口。
	// VSSetShaderResources() / PSSetShaderResources() にはこのSRVを渡す。
	ID3D11ShaderResourceView* const* GetSRVAddress() const { return &m_pSRV; }

	//=================================================
	//
	// 作成・解放
	//
	//=================================================

	// バッファを作成
	// ・bindFlags		… どのバッファとしてDirect3Dへバインドするかのフラグ　D3D11_BIND_FLAG定数を指定する
	// ・bufferSize		… 作成するバッファのサイズ(byte)
	// ・bufferUsage	… バッファの使用法　D3D11_USAGE定数を指定する
	// ・initData		… 作成時に書き込むデータ nullptrだと何も書き込まない
	bool Create(UINT bindFlags, UINT bufferSize, D3D11_USAGE bufferUsage, const D3D11_SUBRESOURCE_DATA* initData);
	
	// 構造化バッファ(StructuredBuffer)を作成する専用関数
	//
	// ・elementByteStride	… 配列1要素分のバイトサイズ (例：float4x4なら64)
	// ・elementCount		… 要素数 (例：ボーン300本×10体 なら 3000)
	// ・bufferUsage		… D3D11_USAGE_DYNAMIC を指定すると毎フレームMap/Unmapで書き換え可能になる
	// ・initData			… 初期データ(nullptr可)
	//
	// 通常のCreate()と違い、
	//  ・BindFlags は常に D3D11_BIND_SHADER_RESOURCE 固定
	//  ・MiscFlags に D3D11_RESOURCE_MISC_BUFFER_STRUCTURED を立てる
	//  ・StructureByteStride に要素サイズを指定する
	//  ・作成後、追加で ShaderResourceView(SRV) も生成する
	// という点が異なる。
	bool CreateStructured(UINT elementByteStride, UINT elementCount, D3D11_USAGE bufferUsage, const D3D11_SUBRESOURCE_DATA* initData);

	// Compute Shaderから読み書きできる構造化バッファ(RWStructuredBuffer)を作成する
	//
	// 既存のCreateStructured()との違い:
	//   ・BindFlagsに D3D11_BIND_UNORDERED_ACCESS も追加する(CSからの書き込みを許可)
	//   ・UAV(UnorderedAccessView)も同時に作成する
	//   ・SRVも作成するので、VS/PS側から「読み取り専用」として使うこともできる
	//     (今回のパーティクルシステムでは、CSからは書き込み、VSからは読み取りに使う)
	bool CreateStructuredRW(UINT elementByteStride, UINT elementCount, const D3D11_SUBRESOURCE_DATA* initData);

	// UAVのアドレス取得。CSSetUnorderedAccessViews()に渡す
	ID3D11UnorderedAccessView* const* GetUAVAddress() const { return &m_pUAV; }


	// 解放
	void Release()
	{
		KdSafeRelease(m_pBuffer);
		KdSafeRelease(m_pSRV);
		KdSafeRelease(m_pUAV);
		m_bufSize = 0;
		m_bufUsage = D3D11_USAGE_DEFAULT;
	}

	//=================================================
	//
	// 操作
	//
	//=================================================

	// バッファへ指定データを書き込み
	// Dynamicの場合はD3D11_MAP_WRITE_DISCARDでMap。
	// Defaultの場合はUpdateSubResource。
	// Stagingの場合はD3D11_MAP_READ_WRITEでMap。
	// ・pSrcData		… 書き込みたいデータの先頭アドレス
	// ・size			… 書き込むサイズ(byte)
	void WriteData(const void* pSrcData, UINT size);

	// GPU上でバッファのコピーを実行する
	// ※詳細はDeviceContextのCopyResource()参照 https://msdn.microsoft.com/ja-jp/library/ee419574(v=vs.85).aspx
	//  一部抜粋
	//  ※異なるリソースである必要があります。
	//  ※同じ種類である必要があります。
	//  ※次元 (幅、高さ、深度、サイズなど) が同じである必要があります。
	//  ※単純なコピーのみが行われます。CopyResource では、引き伸ばし、カラー キー、ブレンド、フォーマット変換はサポートされません。
	//  ※DXGIフォーマットの互換性が必要です。
	// ・srcBuffer		… コピー元バッファ
	void CopyFrom(const KdBuffer& srcBuffer);

	//=================================================

	//
	KdBuffer() {}
	// 
	~KdBuffer() {
		Release();
	}

protected:

	// バッファ本体
	ID3D11Buffer*		m_pBuffer = nullptr;

	// 構造化バッファをシェーダーから読むためのSRV
	// 通常のCreate()(頂点バッファ・インデックスバッファ・定数バッファ)では使わないのでnullptrのまま
	ID3D11ShaderResourceView* m_pSRV = nullptr;

	// バッファのサイズ(byte)
	UINT				m_bufSize = 0;

	// バッファの使用法
	D3D11_USAGE			m_bufUsage = D3D11_USAGE_DEFAULT;

	// Compute Shaderからの読み書き用ビュー
	ID3D11UnorderedAccessView* m_pUAV = nullptr;

private:
	// コピー禁止用
	KdBuffer(const KdBuffer& src) = delete;
	void operator=(const KdBuffer& src) = delete;
};

//========================================================
//
// 作業データ付き 定数バッファクラス
//
//  Bufferに、バッファと同じサイズの作業データを持たせたり、
//  更新した時だけバッファに書き込みを行ったりと、管理を楽にしたクラス
//
//========================================================
template<class DataType>
class KdConstantBuffer {
public:

	//=================================================
	//
	// 取得・設定
	//
	//=================================================

	// 作業領域取得　※変更フラグがONになります
	DataType& Work()
	{
		m_isDirty = true;	// 変更フラグON
		return m_work;
	}

	// 作業領域取得　※読み取り専用　変更フラグは変化しません
	const DataType&			Get() const { return m_work; }

	// バッファアドレス取得
	ID3D11Buffer* const*	GetAddress() const { return m_buffer.GetAddress(); }


	// m_workを定数バッファへ書き込む
	// ※m_isDirtyがtrueの時のみ、バッファに書き込まれる
	void Write()
	{
		// 変更がある時だけ書き込む
		if (m_isDirty)
		{
			m_buffer.WriteData(&m_work, m_buffer.GetBufferSize());
			m_isDirty = false;
		}
	}


	//=================================================
	//
	// 作成・解放
	//
	//=================================================

	// DataType型のサイズの定数バッファを作成
	// ・initData		… 作成時にバッファに書き込むデータ　nullptrで何も書き込まない
	bool Create(const DataType* initData = nullptr)
	{
		if (initData)
		{
			m_work = *initData;
		}

		//----------------------------------
		// バッファ作成
		//----------------------------------
		// 書き込むデータ
		D3D11_SUBRESOURCE_DATA srd;
		srd.pSysMem = &m_work;
		srd.SysMemPitch = 0;
		srd.SysMemSlicePitch = 0;
		// 作成
		return m_buffer.Create(	D3D11_BIND_CONSTANT_BUFFER, sizeof(DataType), D3D11_USAGE_DYNAMIC, &srd);
	}

	// 解放
	void Release()
	{
		m_buffer.Release();
		m_isDirty = true;
	}

	// 
	~KdConstantBuffer()
	{
		Release();
	}

	KdConstantBuffer() = default;

private:

	// 定数バッファ
	KdBuffer			m_buffer;

	// 作業用 定数バッファ
	// この内容がWrite関数で定数バッファ本体に方に書き込まれる
	DataType			m_work;

	// データ更新フラグ　パフォーメンス向上のため、これがtrueの時だけWrite()でデータ書き込み実行されるようにしています
	bool				m_isDirty = true;

private:
	// コピー禁止用
	KdConstantBuffer(const KdConstantBuffer& src) = delete;
	void operator=(const KdConstantBuffer& src) = delete;
};
