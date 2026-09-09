#pragma once

struct KdEase
{
private:
	static float EaseClamp(float v)
	{
		return (std::clamp(v, 0.0f, 1.0f));
	}

	static float EaseMap(float minV, float maxV, float t)
	{
		return (minV + (maxV - minV) * t);
	}

public:

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 始めゆっくり→後半急加速
	static inline float InSine(float progress)
	{
		return 1 - cos((progress * DirectX::XM_PI) * 0.5f);
	}

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 始め速く→後半減速
	static inline float OutSine(float progress)
	{
		return sin((progress * DirectX::XM_PI) * 0.5f);
	}

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 始めと終わりが緩やかで中間が速い
	static inline float InOutSine(float progress)
	{
		return -(cos(DirectX::XM_PI * progress) - 1.0f) * 0.5f;
	}

	// ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== ===== =====
	// 着地時にバウンドするような、弾む演出
	static inline float OutBounce(float progress)
	{
		const float n1 = 7.5625f;
		const float d1 = 2.75f;

		if (progress < 1.0f / d1)
		{
			return n1 * progress * progress;
		}
		else if (progress < 2.0f / d1)
		{
			return n1 * (progress -= 1.5f / d1) * progress + 0.75f;
		}
		else if (progress < 2.5f / d1)
		{
			return n1 * (progress -= 2.25f / d1) * progress + 0.9375f;
		}
		else
		{
			return n1 * (progress -= 2.625f / d1) * progress + 0.984375f;
		}
	}
};
