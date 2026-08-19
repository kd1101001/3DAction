// ============================================================================
// KdStandardShader_VS_Lit_Instanced.hlsl
//
// 既存の KdStandardShader_VS_Lit.hlsl のインスタンシング版。
// 「スキンメッシュを複数体まとめて描画する」ための頂点シェーダー。
//
// 元のVS_Litとの違いは主に2点：
//   1. ワールド行列を cbuffer(g_mWorld) からではなく、
//      頂点入力の per-instance データ(instWorld)から受け取る
//   2. ボーン行列を cbuffer(g_mBones[300]) からではなく、
//      StructuredBuffer(g_InstancedBones)から、インスタンスごとの
//      オフセット(instBoneOfs)をずらしながら読む
// ============================================================================

#include "inc_KdStandardShader.hlsli"
#include "../inc_KdCommon.hlsli"

// ----------------------------------------------------------------------------
// ★ ボーン行列を格納した構造化バッファ
//
// register(t0) は「テクスチャ用」のレジスタ空間だが、VS(頂点シェーダー)側のt0であり、
// PS(ピクセルシェーダー)側でg_BaseColorTexなどに使っているt0～t3とは
// 完全に別のスロット(ステージが違うため衝突しない)。
//
// C++側では VSSetShaderResources(0, 1, ...) でここにバインドする。
// ----------------------------------------------------------------------------
// ★修正: StructuredBuffer<row_major float4x4> という書き方は文法エラーになる
//        (row_majorはテンプレート引数として直接は指定できないため)。
//        行列1つだけを持つ構造体でラップして解決する。
struct BoneMatrix
{
	row_major float4x4 mat;
};

StructuredBuffer<BoneMatrix> g_InstancedBones : register(t0);
// メモリレイアウトはfloat4x4単体と全く同じ(64byte)なので、
// C++側のCreateStructured(sizeof(Math::Matrix), ...)はそのままで問題ない

// ----------------------------------------------------------------------------
// 頂点シェーダーへの入力
// 前半(POSITION～SKINWEIGHT)は元のVS_Litと同じ「頂点ごと」のデータ。
// 後半(instWorld, instBoneOfs)が今回追加した「インスタンスごと」のデータ。
// ----------------------------------------------------------------------------
struct VSInput
{
	float4 pos : POSITION;
	float2 uv : TEXCOORD0;
	float4 color : COLOR;
	float3 normal : NORMAL;
	float3 tangent : TANGENT;
	uint4 skinIndex : SKININDEX; // このボーンの何番目に影響されるか(最大4つ)
	float4 skinWeight : SKINWEIGHT; // それぞれの影響度

	// ---- ここから per-instance (C++側のInstancedVertexDataに対応) ----
	row_major float4x4 instWorld : WORLD; // このインスタンス・このメッシュノードの最終ワールド行列
	uint instBoneOfs : BONEOFFSET; // g_InstancedBones内での、このインスタンスのボーン開始位置
};

VSOutput main(VSInput In)
{
	// 元のVS_Litでは pos / normal を直接書き換えていたが、
	// ここでは分かりやすさのためローカル変数に受けてから処理する
	float4 pos = In.pos;
	float3 normal = In.normal;
	float3 tangent = In.tangent;

	// スキニング---------------->
	if (g_IsSkinMeshObj)
	{
		row_major float4x4 mBones = 0; // 行列を0埋め

		[unroll]
		for (int i = 0; i < 4; i++)
		{
			// ★ここが元のVS_Litとの最大の違い★
			//
			// 元: g_mBones[skinIndex[i]]
			//   → cbuffer配列を「そのままのボーン番号」で参照(1体分しか入っていないので単純)
			//
			// 今回: g_InstancedBones[In.instBoneOfs + In.skinIndex[i]]
			//   → 構造化バッファには「複数体分のボーン行列」が連結して並んでいるので、
			//     「このインスタンスのボーンが始まる位置(instBoneOfs)」を足してから
			//     ボーン番号(skinIndex)でアクセスする必要がある。
			//
			//     例：敵0が300本(0～299)、敵1が300本(300～599)並んでいるとして、
			//         敵1のskinIndex[i]=5番ボーンを引きたい場合は
			//         g_InstancedBones[300 + 5] を読むことになる。
			// ※構造体でラップしたので、末尾に .mat を付けて中の行列を取り出す
			mBones += g_InstancedBones[In.instBoneOfs + In.skinIndex[i]].mat * In.skinWeight[i];
		}

		// スキニング適用：ボーンの動きに合わせて頂点座標・法線を変形
		pos = mul(pos, mBones);
		normal = mul(normal, (float3x3) mBones);
	}
	// <----------------スキニング

	VSOutput Out;

	// ★ここも元のVS_Litとの違い★
	// 元: mul(pos, g_mWorld)      … cbuffer(1体分)のワールド行列を使用
	// 今回: mul(pos, In.instWorld) … このインスタンス専用のワールド行列(per-instance頂点データ)を使用
	Out.Pos = mul(pos, In.instWorld); // ローカル座標系 -> ワールド座標系
	Out.wPos = Out.Pos.xyz; // ワールド座標を別途保存(ライティング計算で使う)
	Out.Pos = mul(Out.Pos, g_mView); // ワールド座標系 -> ビュー座標系
	Out.Pos = mul(Out.Pos, g_mProj); // ビュー座標系   -> 射影座標系

	Out.Color = In.color;

	// 法線・接線・従接線も同様に、cbufferのg_mWorldではなくInstWorldで変換する
	Out.wN = normalize(mul(normal, (float3x3) In.instWorld));
	Out.wT = normalize(mul(tangent, (float3x3) In.instWorld));
	float3 binormal = cross(normal, tangent);
	Out.wB = normalize(mul(binormal, (float3x3) In.instWorld));

	// UVタイリング・オフセットはcb0_Obj(バッチ全体で共通の値)をそのまま使用
	Out.UV = In.uv * g_UVTiling + g_UVOffset;

	return Out;
}

// ============================================================================
// 【補足】ピクセルシェーダーは既存の KdStandardShader_PS_Lit.hlsl をそのまま使い回せます。
// 　　　　PS側はワールド座標・法線・UVなど「頂点シェーダーが計算し終えた後の値」しか
// 　　　　扱わないため、1体描画かインスタンシングかを区別する必要がありません。
// ============================================================================
