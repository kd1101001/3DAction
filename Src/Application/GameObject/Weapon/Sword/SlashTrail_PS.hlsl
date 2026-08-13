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
	float4 col = gTex.Sample(gSmp, p.uv);

    // 色はお好みで（白・青・赤など）
	float3 trailColor = float3(0.7f, 0.85f, 1.0f); // 青白い斬撃

	col.rgb = trailColor;
	col.a	= p.alpha; // 古いほど透明

	return col;
}
