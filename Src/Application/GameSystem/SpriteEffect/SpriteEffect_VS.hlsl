// ============================================================================
// SpriteEffect_VS.hlsl
// 頂点バッファを使わず、SV_VertexID / SV_InstanceID だけで1粒の板ポリを展開する
// Billboard: 0=Camera(カメラ向き) / 1=Stretch(速度方向に伸びる) / 2=Ground(地面に寝る)
// ============================================================================

struct SpriteParticle
{
	float3 Pos;
	float Life;
	float3 Vel;
	float LifeMax;
	float StartSize;
	float EndSize;
	float Rot;
	float RotSpeed;
};

StructuredBuffer<SpriteParticle> g_Particles : register(t0);

// KdShaderManager::cbCamera と同じレイアウト(b7)
cbuffer cbCamera : register(b7)
{
	row_major float4x4 g_mView;
	row_major float4x4 g_mProj;
	row_major float4x4 g_mProjInv;
	float3 g_CamPos;
	int _blank;
}

// エフェクト1種類ぶんの描画設定(b4)
cbuffer cbDraw : register(b4)
{
	float g_StretchRatio;
	float g_StretchSpeed;
	uint g_Billboard;
	uint g_SizeEase; // 0=Linear / 1=InSine / 2=OutSine

	uint g_SplitX;
	uint g_SplitY;
	uint g_FrameRandom; // 1=コマを粒ごとにランダムで選ぶ
	float g_FrameSpeed; // 連番を進める速さの倍率

	float4 g_StartColor;
	float4 g_EndColor;

	float g_GrowRate; // 発生直後、寿命のこの割合の間に 0倍 → 1倍 へ大きくなる(0で無効)
	float g_FadeStart; // 寿命のこの割合を過ぎたら、アルファが 0 へ向かう(1で無効)
	float2 _padDraw;
}

struct VSOutput
{
	float4 Pos : SV_POSITION;
	float2 UV : TEXCOORD0;
	float4 Color : COLOR0;
};

static const float2 kCorners[6] =
{
	float2(-0.5f, -0.5f), float2(-0.5f, 0.5f), float2(0.5f, -0.5f),
	float2(0.5f, -0.5f), float2(-0.5f, 0.5f), float2(0.5f, 0.5f)
};

VSOutput main(uint vertexID : SV_VertexID, uint instanceID : SV_InstanceID)
{
	VSOutput Out = (VSOutput) 0;

	// 描かない粒は、クリップ空間の外へ飛ばして破棄させる
	Out.Pos = float4(0.0f, 0.0f, 2.0f, 1.0f);

	SpriteParticle p = g_Particles[instanceID];

	if (p.Life <= 0.0f || p.LifeMax <= 0.0f)
	{
		return Out;
	}

	// 0(発生直後)〜1(消える直前)
	float t = saturate(1.0f - p.Life / p.LifeMax);

	float sizeT = t;
	if (g_SizeEase == 1)
	{
		sizeT = 1.0f - cos(t * 1.57079633f);
	}
	else if (g_SizeEase == 2)
	{
		sizeT = sin(t * 1.57079633f);
	}

	float size = lerp(p.StartSize, p.EndSize, sizeT);

	// 出現: ほぼ0の大きさから、ゆっくり立ち上がるように大きくなる(smoothstep)
	if (g_GrowRate > 0.0f)
	{
		float g = saturate(t / g_GrowRate);
		size *= g * g * (3.0f - 2.0f * g);
	}

	if (size <= 0.0f)
	{
		return Out;
	}

	float2 corner = kCorners[vertexID];

	// カメラの右・上方向(ビュー行列の列)
	float3 camRight = float3(g_mView._11, g_mView._21, g_mView._31);
	float3 camUp = float3(g_mView._12, g_mView._22, g_mView._32);

	float3 worldPos;

	if (g_Billboard == 1)
	{
		// ----- Stretch: 速度の方向に長く伸びる -----
		float speed = length(p.Vel);
		float3 dir = (speed > 0.001f) ? (p.Vel / speed) : float3(0.0f, 1.0f, 0.0f);

		float3 toCam = normalize(g_CamPos - p.Pos);

		// 幅の向き = 速度の向きとカメラの向きの両方に直交する向き
		float3 side = cross(dir, toCam);
		if (dot(side, side) < 0.0001f)
		{
			side = camRight;
		}
		side = normalize(side);

		float width = size;
		float len = size * g_StretchRatio + speed * g_StretchSpeed;

		worldPos = p.Pos + side * (corner.x * width) + dir * (corner.y * len);
	}
	else if (g_Billboard == 2)
	{
		// ----- Ground: 地面(XZ平面)に寝かせる -----
		float c = cos(p.Rot);
		float s = sin(p.Rot);

		float3 r = float3(c, 0.0f, -s);
		float3 u = float3(s, 0.0f, c);

		worldPos = p.Pos + (r * corner.x + u * corner.y) * size;
	}
	else
	{
		// ----- Camera: 常にカメラの方を向く。回転は画面上での回転 -----
		float c = cos(p.Rot);
		float s = sin(p.Rot);

		float3 r = camRight * c + camUp * s;
		float3 u = camUp * c - camRight * s;

		worldPos = p.Pos + (r * corner.x + u * corner.y) * size;
	}

	float4 viewPos = mul(float4(worldPos, 1.0f), g_mView);
	Out.Pos = mul(viewPos, g_mProj);

	// UV(板ポリの上側が v=0)
	float2 uv = float2(corner.x + 0.5f, 0.5f - corner.y);

	// 連番画像: コマを選ぶ(既定は寿命の進み具合で順に進む。FrameRandom なら粒ごとにランダム)
	uint frameTotal = g_SplitX * g_SplitY;
	if (frameTotal > 1)
	{
		uint frame = ((uint) (t * frameTotal * g_FrameSpeed)) % frameTotal;

		if (g_FrameRandom != 0)
		{
			// 発生ごとに決まる値(粒の枠・寿命・大きさ)から乱数を作る。発生後は変わらないので、コマがちらつかない
			uint h = instanceID * 747796405u + asuint(p.LifeMax) * 2654435761u + asuint(p.StartSize) * 2246822519u;
			h ^= h >> 16;
			h *= 2246822519u;
			h ^= h >> 13;
			frame = h % frameTotal;
		}

		float2 cell = float2((float) (frame % g_SplitX), (float) (frame / g_SplitX));
		uv = (cell + uv) / float2((float) g_SplitX, (float) g_SplitY);
	}

	Out.UV = uv;
	Out.Color = lerp(g_StartColor, g_EndColor, t);

	// 消滅: g_FadeStart を過ぎたら、アルファを 0 へ(smoothstep)
	if (g_FadeStart < 1.0f)
	{
		float f = saturate((1.0f - t) / max(1.0f - g_FadeStart, 0.0001f));
		Out.Color.a *= f * f * (3.0f - 2.0f * f);
	}

	return Out;
}
