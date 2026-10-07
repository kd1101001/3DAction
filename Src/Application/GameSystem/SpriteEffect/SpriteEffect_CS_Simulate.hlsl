// ============================================================================
// SpriteEffect_CS_Simulate.hlsl
// プール全員の1フレーム分の動きを計算する(CPU版と同じ順序: 寿命 → 重力 → 抵抗 → 移動 → 回転)
// ============================================================================

struct SpriteParticle
{
	float3 Pos;
	float Life;
	float3 Vel;
	float LifeMax;
	float StartSize;
	float EndSize;
	float Rot;
	float RotSpeed;
};

RWStructuredBuffer<SpriteParticle> g_Particles : register(u0);

cbuffer cbSimulate : register(b0)
{
	float g_DeltaTime;
	float g_Gravity;
	float g_Drag;
	uint g_Count;
}

[numthreads(256, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
	if (id.x >= g_Count)
	{
		return;
	}

	SpriteParticle p = g_Particles[id.x];

	// 死んでいる粒は何もしない
	if (p.Life <= 0.0f)
	{
		return;
	}

	p.Life -= g_DeltaTime;

	// 重力 → 空気抵抗 → 移動
	p.Vel.y -= g_Gravity * g_DeltaTime;
	p.Vel *= max(0.0f, 1.0f - g_Drag * g_DeltaTime);
	p.Pos += p.Vel * g_DeltaTime;

	p.Rot += p.RotSpeed * g_DeltaTime;

	g_Particles[id.x] = p;
}
