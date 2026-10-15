// SlashTrail_PS.hlsl の先頭に追加
#pragma pack_matrix(row_major)

Texture2D gTex : register(t0); // トレイルテクスチャ（白いグラデ等）
SamplerState gSmp : register(s0);

struct PSIn
{
	float4 pos : SV_POSITION;
	float2 uv : TEXCOORD;
	float alpha : TEXCOORD1;
};

float4 main(PSIn p) : SV_TARGET
{
	// uv.y は 0=刀の先端 / 1=刀の根元
	const float3 tipColor  = float3(1.0f, 1.0f, 1.0f);    // 先端：白
	const float3 baseColor = float3(0.25f, 0.6f, 1.0f);   // 根元：青
	const float  tipAlpha  = 1.0f;
	const float  baseAlpha = 0.35f;

	float3 trailColor = lerp(tipColor, baseColor, p.uv.y);
	float  bladeAlpha = lerp(tipAlpha, baseAlpha, p.uv.y);

	// p.alpha は時間経過によるフェード(新しい=1、古い=0)
	return float4(trailColor, p.alpha * bladeAlpha);
}
