#include "inc_KdPostProcessShader.hlsli"

Texture2D g_inputTex : register(t0);
SamplerState g_ss : register(s0);

cbuffer cb : register(b0)
{
	float g_strength; // 白黒にする度合い(0=元の色 / 1=完全な白黒)
	float g_contrast; // 白黒のコントラスト(1=そのまま / 大きいほど白と黒がはっきり分かれる)
	float g_pivot; // 白と黒の境目にする明るさ(0〜1)
	float g_blank;
};

// 白黒(モノクロ)
float4 main(VSOutput In) : SV_Target0
{
	float4 color = g_inputTex.Sample(g_ss, In.UV);

	// 人の目の明るさの感じ方に合わせた重み(ITU-R BT.601)
	float gray = dot(color.rgb, float3(0.299, 0.587, 0.114));

	// 境目の明るさを軸に差を広げ、明るい所は白へ、暗い所は黒へ寄せる
	gray = saturate((gray - g_pivot) * g_contrast + g_pivot);

	return float4(lerp(color.rgb, gray.xxx, g_strength), color.a);
}
