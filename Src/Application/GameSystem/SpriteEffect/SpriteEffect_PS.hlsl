// ============================================================================
// SpriteEffect_PS.hlsl
// 画像の色 × 粒の色(寿命で変化)をそのまま出力する。合成方法(Alpha/Add)はC++側のブレンドステートで決まる
// ============================================================================

Texture2D g_tex : register(t0);
SamplerState g_ss : register(s0);

struct PSInput
{
	float4 Pos : SV_POSITION;
	float2 UV : TEXCOORD0;
	float4 Color : COLOR0;
};

float4 main(PSInput In) : SV_TARGET
{
	float4 col = g_tex.Sample(g_ss, In.UV) * In.Color;

	if (col.a < 0.01f)
	{
		discard;
	}

	return col;
}
