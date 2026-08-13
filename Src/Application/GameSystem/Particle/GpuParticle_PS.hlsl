// ============================================================================
// GpuParticle_PS.hlsl
// テクスチャを使わず、UV座標から数式で円形の光の玉を生成する
// ============================================================================

struct PSInput
{
	float4 Pos   : SV_POSITION;
	float2 UV    : TEXCOORD0;
	float3 Color : COLOR0;
	float  Alpha : TEXCOORD1;
};

float4 main(PSInput In) : SV_TARGET
{
	// UV(0～1)を中心からの距離(0～1)に変換
	float2 centered = In.UV * 2.0f - 1.0f;
	float dist = length(centered);

	// 中心が明るく、外側に向かって滑らかに減衰する円形グラデーション
	float intensity = saturate(1.0f - dist);
	intensity = intensity * intensity; // カーブを急にして輪郭をやわらかくする

	float alpha = intensity * In.Alpha;

	if (alpha <= 0.001f) { discard; }

	// 加算合成前提なので、色 × 強さ をそのまま出力する
	return float4(In.Color * intensity, alpha);
}
