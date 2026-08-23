// ============================================================================
// GpuParticle_CS_Spawn.hlsl
// 今フレームの発生依頼(SpawnRequest)を、パーティクルプールの指定インデックスへ書き込む
// ============================================================================

struct GpuParticle
{
	float3 Pos;
	float Life;
	float3 Velocity;
	float LifeMax;
	float3 Color;
	float Size;
	uint Shape;
	float3 _pad;
};

struct SpawnRequest
{
	float3 Pos;
	float Life;
	float3 Velocity;
	float Size;
	float3 Color;
	uint TargetIndex;
	uint Shape;
	float3 _pad;
};

RWStructuredBuffer<GpuParticle> g_Particles : register(u0);
StructuredBuffer<SpawnRequest> g_Requests : register(t0);

cbuffer cbSpawn : register(b0)
{
	uint g_RequestCount;
	float3 _pad;
}

[numthreads(64, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
	if (id.x >= g_RequestCount)
	{
		return;
	}

	SpawnRequest req = g_Requests[id.x];

	GpuParticle p = (GpuParticle) 0;
	p.Pos = req.Pos;
	p.Velocity = req.Velocity;
	p.Color = req.Color;
	p.Size = req.Size;
	p.Life = req.Life;
	p.LifeMax = req.Life;
	p.Shape = req.Shape;

	// リングバッファ方式なので、まだ生きていた古いパーティクルがいても
	// 容赦なく上書きする(発生ペースが速すぎる場合のトレードオフ)
	g_Particles[req.TargetIndex] = p;
}
