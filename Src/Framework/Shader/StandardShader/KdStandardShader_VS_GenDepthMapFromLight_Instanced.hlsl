// ============================================================================
// KdStandardShader_VS_GenDepthMapFromLight_Instanced.hlsl
//
// 影生成用(光源から見た深度を出力する)頂点シェーダーのインスタンシング版。
// 通常のVS_GenDepthMapFromLight.hlslとの違いは、VS_Lit_Instanced.hlslと同じく
//   1. ワールド行列をper-instanceデータ(instWorld)から受け取る
//   2. ボーン行列をStructuredBuffer(g_InstancedBones)から読む
// という2点のみ。光源への変換自体(g_DL_mLightVP)は非インスタンス版と同じ。
// ============================================================================

#include "inc_KdStandardShader.hlsli"
#include "../inc_KdCommon.hlsli"

struct BoneMatrix
{
	row_major float4x4 mat;
};

StructuredBuffer<BoneMatrix> g_InstancedBones : register(t0);

struct VSInput
{
	float4 pos : POSITION;
	float2 uv : TEXCOORD0;
	float4 color : COLOR;
	float3 normal : NORMAL;
	float3 tangent : TANGENT;
	uint4 skinIndex : SKININDEX;
	float4 skinWeight : SKINWEIGHT;

	// ---- per-instance ----
	row_major float4x4 instWorld : WORLD;
	uint instBoneOfs : BONEOFFSET;
	float instDitherRate : DITHERRATE;
};

VSOutputGenShadow main(VSInput In)
{
	float4 pos = In.pos;
	float3 normal = In.normal;
	float3 tangent = In.tangent;

	// スキニング---------------->
	if (g_IsSkinMeshObj)
	{
		row_major float4x4 mBones = 0;

		[unroll]
		for (int i = 0; i < 4; i++)
		{
			mBones += g_InstancedBones[In.instBoneOfs + In.skinIndex[i]].mat * In.skinWeight[i];
		}

		pos = mul(pos, mBones);
		normal = mul(normal, (float3x3) mBones);
	}
	// <----------------スキニング

	VSOutputGenShadow Out;

	// ローカル座標系 -> ワールド座標系(instWorldを使用。cbufferのg_mWorldは使わない)
	Out.Pos = mul(pos, In.instWorld);

	// ワールド座標系 -> 光源のビュー×射影座標系(非インスタンス版と全く同じ行列を使用)
	Out.Pos = mul(Out.Pos, g_DL_mLightVP);

	// 射影行列を変換されないように保存(非インスタンス版と同じ)
	Out.pPos = Out.Pos;

	Out.UV = In.uv;
	Out.Color = In.color;

	Out.DitherRate = In.instDitherRate;

	return Out;
}
