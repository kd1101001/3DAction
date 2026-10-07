// ============================================================================
// SpriteEffect_CS_Spawn.hlsl
// 今フレームの発生依頼を、パーティクルプールの指定位置へ書き込む
// ★ C++ の SpriteParticleGpu / SpriteSpawnRequest とレイアウトを完全に一致させること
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

struct SpawnRequest
{
	float3 Pos;
	float Life;
	float3 Vel;
	float StartSize;
	float EndSize;
	float Rot;
	float RotSpeed;
	uint Target;
};

RWStructuredBuffer<SpriteParticle> g_Particles : register(u0);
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

	SpriteParticle p;
	p.Pos = req.Pos;
	p.Life = req.Life;
	p.Vel = req.Vel;
	p.LifeMax = req.Life;
	p.StartSize = req.StartSize;
	p.EndSize = req.EndSize;
	p.Rot = req.Rot;
	p.RotSpeed = req.RotSpeed;

	// リングバッファ方式: 生きている古い粒がいても上書きする
	g_Particles[req.Target] = p;
}
