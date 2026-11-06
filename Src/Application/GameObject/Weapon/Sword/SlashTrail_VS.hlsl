cbuffer CbScene : register(b1)
{
	matrix matVP;
	float4 tipColor;
	float4 baseColor;
};

struct VSIn
{
	float3 pos : POSITION;
	float2 uv : TEXCOORD;
	float alpha : TEXCOORD1;
};

struct VSOut
{
	float4 pos : SV_POSITION;
	float2 uv : TEXCOORD;
	float alpha : TEXCOORD1;
	float4 tipColor : TEXCOORD2;
	float4 baseColor : TEXCOORD3;
};

VSOut main(VSIn v)
{
	VSOut o;
	o.pos = mul(float4(v.pos, 1.0f), matVP);
	o.uv = v.uv;
	o.alpha = v.alpha;
	o.tipColor = tipColor;
	o.baseColor = baseColor;
	return o;
}
