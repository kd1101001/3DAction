#include "inc_KdPostProcessShader.hlsli"

Texture2D g_inputTex : register(t0);
SamplerState g_ss : register(s0);

cbuffer cb : register(b0)
{
	float2 g_center;
	float g_strength;
	int g_sampleNum;
};

// 色収差
float4 main(VSOutput In) : SV_Target0
{
	// 画面中心からの方向・距離
	float2 dir = In.UV - g_center;

	// 中心から離れるほど、ずれを大きくする(距離に応じて収差が強くなる)
	float2 offset = dir * g_strength;

	// RGBそれぞれを、少しずつ違う位置からサンプリングする
	// R: 外側へ、B: 内側へずらすことで、青と赤が逆方向に分離して見える
	float r = g_inputTex.Sample(g_ss, In.UV + offset).r;
	float g = g_inputTex.Sample(g_ss, In.UV).g;
	float b = g_inputTex.Sample(g_ss, In.UV - offset).b;
	float a = g_inputTex.Sample(g_ss, In.UV).a;

	return float4(r, g, b, a);
}
