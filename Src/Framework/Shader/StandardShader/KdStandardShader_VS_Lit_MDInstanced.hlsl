#include "inc_KdStandardShader.hlsli"
#include "../inc_KdCommon.hlsli"

struct VSInput
{
	float4 pos : POSITION;		// 頂点座標
	float2 uv : TEXCOORD0;		// テクスチャUV座標
	float4 color : COLOR;		// 頂点カラー
	float3 normal : NORMAL;		// 法線
	float3 tangent : TANGENT;	// 接線
	row_major float4x4 instWorld : WORLD;
	float instDitherRate : DITHERRATE;
};

VSOutput main(VSInput In)
{
	// 元のVS_Litでは pos / normal を直接書き換えていたが、
	// ここでは分かりやすさのためローカル変数に受けてから処理する
	float4 pos = In.pos;
	float3 normal = In.normal;
	float3 tangent = In.tangent;

	VSOutput Out;
	
	Out.Pos = mul(pos, In.instWorld); // ローカル座標系 -> ワールド座標系
	Out.wPos = Out.Pos.xyz; // ワールド座標を別途保存(ライティング計算で使う)
	Out.Pos = mul(Out.Pos, g_mView); // ワールド座標系 -> ビュー座標系
	Out.Pos = mul(Out.Pos, g_mProj); // ビュー座標系   -> 射影座標系

	// 色
	Out.Color = In.color;

	// 法線・接線・従接線も同様に、cbufferのg_mWorldではなくInstWorldで変換する
	Out.wN = normalize(mul(normal, (float3x3) In.instWorld));
	Out.wT = normalize(mul(tangent, (float3x3) In.instWorld));
	float3 binormal = cross(normal, tangent);
	Out.wB = normalize(mul(binormal, (float3x3) In.instWorld));

	// UVタイリング・オフセットはcb0_Obj(バッチ全体で共通の値)をそのまま使用
	Out.UV = In.uv * g_UVTiling + g_UVOffset;

	// アルファディザ
	Out.DitherRate = In.instDitherRate;

	return Out;
}
