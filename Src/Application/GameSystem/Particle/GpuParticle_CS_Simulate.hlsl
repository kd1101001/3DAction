// ============================================================================
// GpuParticle_CS_Simulate.hlsl
// パーティクルプール全員分、1フレーム分のシミュレーションを行う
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

RWStructuredBuffer<GpuParticle> g_Particles : register(u0);

cbuffer cbSimulate : register(b0)
{
	float g_DeltaTime;
	uint g_ParticleCount;
	float2 _pad;
}

[numthreads(256, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
	if (id.x >= g_ParticleCount)
	{
		return;
	}

	GpuParticle p = g_Particles[id.x];

	// 死んでいる(Life<=0)枠は何もしない。Spawn CSが新しいデータで上書きするまで放置
	if (p.Life <= 0.0f)
	{
		return;
	}

	p.Life -= g_DeltaTime;

	// 位置を速度分だけ進める。ゆるやかな上昇の減衰(空気抵抗っぽさ)を付ける
	p.Pos += p.Velocity * g_DeltaTime;
	p.Velocity *= (1.0f - 0.5f * g_DeltaTime);

	g_Particles[id.x] = p;
}
