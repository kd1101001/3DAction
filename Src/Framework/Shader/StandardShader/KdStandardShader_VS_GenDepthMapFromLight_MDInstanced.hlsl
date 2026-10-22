#include "inc_KdStandardShader.hlsli"
#include "../inc_KdCommon.hlsli"

//================================
// 頂点シェーダ：影深度
//================================
struct VSInput
{
	float4 pos : POSITION;
	float2 uv : TEXCOORD0;
	float4 color : COLOR;
	float3 normal : NORMAL;
	float3 tangent : TANGENT;
	row_major float4x4 instWorld : WORLD;
	float instDitherRate : DITHERRATE;
};

VSOutputGenShadow main(VSInput In)
{
	float4 pos = In.pos;
	float3 normal = In.normal;
	float3 tangent = In.tangent;

	VSOutputGenShadow Out;

	// ローカル座標系 -> ワールド座標系(instWorldを使用。cbufferのg_mWorldは使わない)
	Out.Pos = mul(pos, In.instWorld);

	// ワールド座標系 -> 光源のビュー×射影座標系(非インスタンス版と全く同じ行列を使用)
	Out.Pos = mul(Out.Pos, g_DL_mLightVP);

	// 射影行列を変換されないように保存(非インスタンス版と同じ)
	Out.pPos = Out.Pos;

	Out.UV = In.uv;
	Out.Color = In.color;

	// アルファディザの割合
	Out.DitherRate = In.instDitherRate;

	return Out;
}
