// ============================================================================
// GpuParticle_VS.hlsl
// 頂点バッファを使わず、SV_VertexID/SV_InstanceIDだけで1粒のビルボードを展開する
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

StructuredBuffer<GpuParticle> g_Particles : register(t0);

// KdShaderManager::cbCameraと同じレイアウト(b7)
cbuffer cbCamera : register(b7)
{
	row_major float4x4 g_mView;
	row_major float4x4 g_mProj;
	row_major float4x4 g_mProjInv;
	float3 g_CamPos;
	int _blank;
}

struct VSOutput
{
	float4 Pos : SV_POSITION;
	float2 UV : TEXCOORD0;
	float3 Color : COLOR0;
	float Alpha : TEXCOORD1;
	nointerpolation uint Shape : TEXCOORD2;
};

VSOutput main(uint vertexID : SV_VertexID, uint instanceID : SV_InstanceID)
{
	VSOutput Out = (VSOutput) 0;

	GpuParticle p = g_Particles[instanceID];

	// 死んでいるパーティクルは、面積0のビルボードにして実質描画されないようにする
	float sizeScale = (p.Life > 0.0f) ? 1.0f : 0.0f;

	// フェードアウト: 寿命が尽きる直前ほど薄くなる
	float lifeRatio = (p.LifeMax > 0.0f) ? saturate(p.Life / p.LifeMax) : 0.0f;

	// 6頂点で1枚の四角形(2三角形、TriangleList)を構成する
	static const float2 kOffsets[6] =
	{
		float2(-1, -1), float2(-1, 1), float2(1, -1),
		float2(1, -1), float2(-1, 1), float2(1, 1)
	};
	static const float2 kUVs[6] =
	{
		float2(0, 1), float2(0, 0), float2(1, 1),
		float2(1, 1), float2(0, 0), float2(1, 0)
	};

	float2 offset = kOffsets[vertexID] * p.Size * sizeScale;
	float2 uv = kUVs[vertexID];

	// ----- 球面ビルボード：常にカメラの方を向く板を作る -----
	float3 toCam = normalize(g_CamPos - p.Pos);
	float3 worldUp = float3(0, 1, 0);
	float3 right = normalize(cross(worldUp, toCam));
	float3 up = cross(toCam, right);

	float3 worldPos = p.Pos + right * offset.x + up * offset.y;

	float4 viewPos = mul(float4(worldPos, 1.0f), g_mView);
	Out.Pos = mul(viewPos, g_mProj);

	Out.UV = uv;
	Out.Color = p.Color;
	Out.Alpha = lifeRatio * sizeScale;
	Out.Shape = p.Shape;

	return Out;
}
