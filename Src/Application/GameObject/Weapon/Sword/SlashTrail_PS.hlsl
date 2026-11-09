// SlashTrail_PS.hlsl の先頭に追加
#pragma pack_matrix(row_major)

Texture2D gTex : register(t0); // トレイルテクスチャ（白いグラデ等）
SamplerState gSmp : register(s0);

struct PSIn
{
	float4 pos : SV_POSITION;
	float2 uv : TEXCOORD;
	float alpha : TEXCOORD1;
	float4 tipColor : TEXCOORD2;
	float4 baseColor : TEXCOORD3;
};

float4 main(PSIn p) : SV_TARGET
{
	// uv.y は 0=刀の先端 / 1=刀の根元
	// 色と不透明度は、技ごとに C++ から渡される(rgb=色 / a=不透明度)
	const float3 tipColor = p.tipColor.rgb;
	const float3 baseColor = p.baseColor.rgb;
	const float tipAlpha = p.tipColor.a;
	const float baseAlpha = p.baseColor.a;

	float3 trailColor = lerp(tipColor, baseColor, p.uv.y);
	float bladeAlpha = lerp(tipAlpha, baseAlpha, p.uv.y);

	// p.alpha は時間経過によるフェード(新しい=1、古い=0)
	return float4(trailColor, p.alpha * bladeAlpha);
}
