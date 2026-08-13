#include "Framework/KdFramework.h"

#include "KdBuffer.h"



bool KdBuffer::Create(UINT bindFlags, UINT bufferSize, D3D11_USAGE bufferUsage, const D3D11_SUBRESOURCE_DATA* initData)
{
	Release();

	//----------------------------------
	// 定数バッファとして作成する場合はサイズチェックを行う
	// ※定数バッファは16バイトアライメント(16の倍数)にする必要がある
	//----------------------------------
	if (bindFlags == D3D11_BIND_CONSTANT_BUFFER)
	{

		if (bufferSize % 16 != 0) {
			assert(0 && "コンスタントバッファ作成のサイズは16の倍数バイトでなければならないよ!!(Buffer)");
			return false;
		}

		// サイズを16の倍数バイトにする
//		bufferSize = ((bufferSize + 16 - 1) / 16) * 16;

	}

	//--------------------------------
	// バッファ作成のための詳細データ
	//--------------------------------
	D3D11_BUFFER_DESC desc;
	desc.BindFlags			= bindFlags;		// デバイスにバインドするときの種類(頂点バッファ、インデックスバッファ、定数バッファなど)
	desc.ByteWidth			= bufferSize;		// 作成するバッファのバイトサイズ
	desc.MiscFlags			= 0;				// その他のフラグ
	desc.StructureByteStride= 0;				// 構造化バッファの場合、その構造体のサイズ

	desc.Usage				= bufferUsage;		// 作成するバッファの使用法

	// 動的ビデオメモリバッファ
	//  GPUからWrite× Read○
	//  CPUからWrite○ Read×
	// 頻繁に更新されるようなバッファはこれが効率良いが、DEFAULTに比べたら少し速度は落ちる
	if (desc.Usage == D3D11_USAGE_DYNAMIC)
	{
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	}
	// 静的ビデオメモリバッファ
	//  GPUからWrite○ Read○
	//  CPUからWrite× Read×　(ただしUpdateSubresource()で更新は可能)
	// ビデオメモリーのバッファ　頻繁に更新するには向いていないが描画が高速
	else if(desc.Usage == D3D11_USAGE_DEFAULT)
	{
		desc.CPUAccessFlags = 0;
	}
	// ステージングバッファ
	//  GPUからWrite× Read×
	//  CPUからWrite○ Read○
	// Direct3Dへバインドは出来ないが、DEFAULTやDYNAMICのバッファに対して読み書き転送が可能
	// (例)DEFAULTバッファの内容を取得したい！ -> STAGINGバッファを作成し、DEFAULTバッファからコピーしてくる(CopyResource関数)。そしてSTAGINGバッファにアクセス(Map/Unmap)する。
	else if (desc.Usage == D3D11_USAGE_STAGING)
	{
		desc.BindFlags = 0;
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ | D3D11_CPU_ACCESS_WRITE;
	}
	
	//--------------------------------
	// バッファ作成
	//--------------------------------
	if (FAILED(KdDirect3D::Instance().WorkDev()->CreateBuffer(&desc, initData, &m_pBuffer)))
	{
		assert(0 && "バッファ作成失敗(Buffer)");
		return false;
	}

	// 
	m_bufUsage = bufferUsage;
	m_bufSize = bufferSize;

	return true;
}

// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
// 構造化バッファ(StructuredBuffer)を作成する
// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// ///// /////
bool KdBuffer::CreateStructured(UINT elementByteStride, UINT elementCount, D3D11_USAGE bufferUsage, const D3D11_SUBRESOURCE_DATA* initData)
{
	Release();

	//--------------------------------
	// ① バッファ本体(ID3D11Buffer)を作成
	//--------------------------------
	D3D11_BUFFER_DESC desc = {};

	// 構造化バッファはシェーダーから「読み取り」するために使うので BIND_SHADER_RESOURCE
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	// バッファ全体のサイズ = (1要素のバイト数) × (要素数)
	// 例：float4x4(64byte) × 3000本 = 192000byte
	desc.ByteWidth = elementByteStride * elementCount;

	// ここが構造化バッファの本質：
	// MiscFlagsに D3D11_RESOURCE_MISC_BUFFER_STRUCTURED を立てることで
	// 「このバッファは構造体の配列である」とGPUに教える
	desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;

	// 1要素分のバイトサイズ。HLSL側の StructuredBuffer<float4x4> なら 64 になる
	desc.StructureByteStride = elementByteStride;

	desc.Usage = bufferUsage;

	// DYNAMICを指定した場合、CPUからMap/Unmapで書き換え可能にする
	// (毎フレーム敵のボーン行列を書き込みたいので、基本的にDYNAMICを使う想定)
	desc.CPUAccessFlags = (bufferUsage == D3D11_USAGE_DYNAMIC) ? D3D11_CPU_ACCESS_WRITE : 0;

	if (FAILED(KdDirect3D::Instance().WorkDev()->CreateBuffer(&desc, initData, &m_pBuffer)))
	{
		assert(0 && "構造化バッファ作成失敗(Buffer)");
		return false;
	}

	//--------------------------------
	// ② シェーダーから読むための「窓口」= SRV(ShaderResourceView) を作成
	//--------------------------------
	// ID3D11Bufferを作っただけでは、頂点シェーダーからは直接読めない。
	// 「このバッファをこういう解釈で読んでいいよ」という説明書のようなものがSRV。
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};

	// 構造化バッファの場合、フォーマットは「不明(UNKNOWN)」でよい
	// (要素の中身の解釈はHLSL側の StructuredBuffer<型> の型情報が使われるため)
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;

	// BUFFEREX = 拡張版バッファビュー。構造化バッファではこちらを使う
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFEREX;

	// バッファ内に何要素分のデータが入っているか
	srvDesc.BufferEx.NumElements = elementCount;

	if (FAILED(KdDirect3D::Instance().WorkDev()->CreateShaderResourceView(m_pBuffer, &srvDesc, &m_pSRV)))
	{
		assert(0 && "構造化バッファSRV作成失敗(Buffer)");
		return false;
	}

	m_bufUsage = bufferUsage;
	m_bufSize = desc.ByteWidth;

	return true;
}

bool KdBuffer::CreateStructuredRW(UINT elementByteStride, UINT elementCount, const D3D11_SUBRESOURCE_DATA* initData)
{
	Release();

	//--------------------------------
	// ① バッファ本体
	//--------------------------------
	D3D11_BUFFER_DESC desc = {};

	// CSから書き込み(UAV) + VSから読み取り(SRV) の両方を許可する
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
	desc.ByteWidth = elementByteStride * elementCount;
	desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	desc.StructureByteStride = elementByteStride;

	// UAVを持つバッファはDYNAMICにできない(DEFAULT固定)。
	// CPUからの更新はWriteData()ではなく、CSのDispatch経由でのみ行う想定。
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.CPUAccessFlags = 0;

	if (FAILED(KdDirect3D::Instance().WorkDev()->CreateBuffer(&desc, initData, &m_pBuffer)))
	{
		assert(0 && "RWStructuredBuffer作成失敗(Buffer)");
		return false;
	}

	//--------------------------------
	// ② SRV(VS/PS側から読み取る用)
	//--------------------------------
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFEREX;
	srvDesc.BufferEx.NumElements = elementCount;

	if (FAILED(KdDirect3D::Instance().WorkDev()->CreateShaderResourceView(m_pBuffer, &srvDesc, &m_pSRV)))
	{
		assert(0 && "RWStructuredBuffer SRV作成失敗(Buffer)");
		return false;
	}

	//--------------------------------
	// ③ UAV(CS側から読み書きする用)
	//--------------------------------
	D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc = {};
	uavDesc.Format = DXGI_FORMAT_UNKNOWN;
	uavDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
	uavDesc.Buffer.NumElements = elementCount;
	uavDesc.Buffer.Flags = 0; // 通常の構造化バッファ(Append/Consumeではない)

	if (FAILED(KdDirect3D::Instance().WorkDev()->CreateUnorderedAccessView(m_pBuffer, &uavDesc, &m_pUAV)))
	{
		assert(0 && "RWStructuredBuffer UAV作成失敗(Buffer)");
		return false;
	}

	m_bufUsage = desc.Usage;
	m_bufSize = desc.ByteWidth;

	return true;
}

void KdBuffer::WriteData(const void* pSrcData, UINT size)
{
	// 動的バッファの場合
	if (m_bufUsage == D3D11_USAGE_DYNAMIC)
	{
		D3D11_MAPPED_SUBRESOURCE pData;
		// 書き込み専用
		if (SUCCEEDED(KdDirect3D::Instance().WorkDevContext()->Map(m_pBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &pData)))
		{
			memcpy_s(pData.pData, m_bufSize, pSrcData, size);

			KdDirect3D::Instance().WorkDevContext()->Unmap(m_pBuffer, 0);
		}
	}
	// 静的バッファの場合
	else if (m_bufUsage == D3D11_USAGE_DEFAULT)
	{
		// バッファに書き込み
		KdDirect3D::Instance().WorkDevContext()->UpdateSubresource(m_pBuffer, 0, 0, pSrcData, 0, 0);
	}
	// ステージングバッファの場合
	else if (m_bufUsage == D3D11_USAGE_STAGING)
	{
		// 読み書き両方
		D3D11_MAPPED_SUBRESOURCE pData;
		if (SUCCEEDED(KdDirect3D::Instance().WorkDevContext()->Map(m_pBuffer, 0, D3D11_MAP_READ_WRITE, 0, &pData)))
		{
			memcpy_s(pData.pData, m_bufSize, pSrcData, size);

			KdDirect3D::Instance().WorkDevContext()->Unmap(m_pBuffer, 0);
		}
	}

}

void KdBuffer::CopyFrom(const KdBuffer& srcBuffer)
{
	if (m_pBuffer == nullptr)return;
	if (srcBuffer.GetBuffer() == nullptr)return;

	KdDirect3D::Instance().WorkDevContext()->CopyResource(m_pBuffer, srcBuffer.GetBuffer());
}
