struct sbArrow
{
	float3 pos;
	float speed;
	float3 dir;
	int dummy;
	float4x4 mWorld;
};

// CPUのWriteDataで書き込み、CSで読み書きするバッファ
RWStructuredBuffer<sbArrow> g_arrows : register(u0);

// デルタタイム用定数バッファ
cbuffer cbDeltaTime : register(b0)
{
	float DeltaTime;
	float3 _blank;
}

[numthreads(64,1,1)]
void main(uint3 DTid : SV_DispatchThreadID)
{
	uint index = DTid.x;

	uint arrowNum, stride;
	g_arrows.GetDimensions(arrowNum, stride);

	if (index >= arrowNum) return;

	sbArrow arrow = g_arrows[index];

	if (arrow.speed <= 0) return;

	// 座標処理
	arrow.pos = arrow.dir * arrow.speed * DeltaTime;

	arrow.mWorld._41 = arrow.pos.x;
	arrow.mWorld._42 = arrow.pos.y;
	arrow.mWorld._43 = arrow.pos.z;

	g_arrows[index] = arrow;
}
