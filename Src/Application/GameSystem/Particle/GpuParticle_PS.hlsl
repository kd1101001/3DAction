// ============================================================================
// GpuParticle_PS.hlsl
// テクスチャを使わず、UV座標から数式で円形の光の玉を生成する
// ============================================================================

struct PSInput
{
	float4 Pos : SV_POSITION;
	float2 UV : TEXCOORD0;
	float3 Color : COLOR0;
	float Alpha : TEXCOORD1;
	nointerpolation uint Shape : TEXCOORD2;
};

float4 main(PSInput In) : SV_TARGET
{
	// UV(0～1)を中心からの距離(0～1)に変換
	float2 centered = In.UV * 2.0f - 1.0f;

	// Shape==0:円形(ユークリッド距離) / Shape==1:四角形(チェビシェフ距離)
	float dist = (In.Shape == 1) ? max(abs(centered.x), abs(centered.y)) : length(centered);

	// 中心が明るく、外側に向かって滑らかに減衰するグラデーション
	float intensity = saturate(1.0f - dist);
	intensity = intensity * intensity; // カーブを急にして輪郭をやわらかくする

	float alpha = intensity * In.Alpha;

	if (alpha <= 0.001f)
	{
		discard;
	}

	// 加算合成前提なので、色 × 強さ をそのまま出力する
	return float4(In.Color * intensity, alpha);
}
