#include "inc_KdPostProcessShader.hlsli"

Texture2D g_inputTex : register(t0);
SamplerState g_ss : register(s0);

cbuffer cb : register(b0)
{
	float2 g_center;
	float g_strength;
	int g_sampleNum;
};

// ラジアルブラー
float4 main(VSOutput In) : SV_Target0
{
	float2 dir = In.UV - g_center;
	float4 color = 0;

	for (int i = 0; i < g_sampleNum; ++i)
	{
		float scale = 1.0 - g_strength * (i / (float) g_sampleNum);
		color += g_inputTex.Sample(g_ss, g_center + dir * scale);
	}

	return color / g_sampleNum;
}
