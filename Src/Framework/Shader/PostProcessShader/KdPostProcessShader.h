#pragma once

class KdPostProcessShader
{
public:
	KdPostProcessShader() {}
	~KdPostProcessShader()
	{
		Release();
	}

	void SetNearClippingDistance(float distance) { m_cb0_DoFInfo.Work().NearClippingDistance = distance; }
	void SetFarClippingDistance(float distance) { m_cb0_DoFInfo.Work().FarClippingDistance = distance; }
	void SetFocusDistance(float distance) { m_cb0_DoFInfo.Work().FocusDistance = distance; }
	void SetFocusRange(float fore, float back) { m_cb0_DoFInfo.Work().FocusForeRange = fore; m_cb0_DoFInfo.Work().FocusBackRange = back; }

	void SetBrightThreshold(float threshold) { m_cb0_BrightInfo.Work().Threshold = threshold; }

	struct Vertex
	{
		Math::Vector3 Pos;
		Math::Vector2 UV;
	};

	bool Init();

	void Release();

	void Draw();

	// ヒット演出用ブラーを発動する(強さ・持続時間は固定値)
	void TriggerHitRadialBlur(float duration)
	{
		m_radialBlurDuration = duration;
		m_radialBlurTimer = duration;
	}

	// 色収差を発動する(強さ・持続時間は固定値)
	void TriggerChromaticAberration(float duration = 10.0f, float strength = 0.05f)
	{
		m_chromaticAberrationStrength = strength;
		m_chromaticAberrationDuration = duration;
		m_chromaticAberrationTimer = duration;
	}

	// 白黒(モノクロ)を発動する。duration フレームの間、画面を白黒にし、終わり際に色が戻る
	void TriggerMonochrome(float duration)
	{
		m_monochromeDuration = duration;
		m_monochromeTimer = duration;
	}

	void BeginBright();
	void EndBright();

	void PostEffectProcess();

	void GenerateBlurTexture(std::shared_ptr<KdTexture>& spSrcTex, std::shared_ptr<KdTexture>& spDstTex, D3D11_VIEWPORT& VP, int blurRadius);

private:

	void BlurProcess();
	void RadialBlurProcess();
	void ChromaticAberrationProcess();
	void MonochromeProcess();
	void LightBloomProcess();
	void DepthOfFieldProcess();

	void CreateBlurOffsetList(std::vector<Math::Vector3>& dstInfo, const std::shared_ptr<KdTexture>& spSrcTex, int samplingSize, const Math::Vector2& dir);

	void DrawTexture(std::shared_ptr<KdTexture>* spSrcTex, int srcTexSize, std::shared_ptr<KdTexture> spDstTex, D3D11_VIEWPORT* pVP);

	void SetBlurInfo(const std::shared_ptr<KdTexture>& spSrcTex, int samplingSize, const Math::Vector2& dir);
	void SetBlurInfo(const std::vector<Math::Vector3>& srcInfo);
	void SetRadialBlurInfo(const std::vector<Math::Vector2>& srcInfo);

	void SetBlurToDevice();
	void SetRadialBlurToDevice();
	void SetChromaticAberrationToDevice();
	void SetMonochromeToDevice();
	void SetDoFToDevice();
	void SetBrightToDevice();

	ID3D11VertexShader* m_VS = nullptr;
	ID3D11InputLayout* m_inputLayout = nullptr;

	ID3D11PixelShader* m_PS_Blur = nullptr;
	ID3D11PixelShader* m_PS_RadialBlur = nullptr;
	ID3D11PixelShader* m_PS_ChromaticAberration = nullptr;
	ID3D11PixelShader* m_PS_Monochrome = nullptr;
	ID3D11PixelShader* m_PS_DoF = nullptr;
	ID3D11PixelShader* m_PS_Bright = nullptr;

	static const int kBlurSamplingRadius = 8;
	static const int kLightBloomSamplingRadius = 4;

	static const int kMaxSampling = 31;
	struct cbBlur
	{
		Math::Vector4 Info[kMaxSampling];

		int SamplingNum = 0;
		int _blank[3] = { 0, 0 ,0 };
	};
	KdConstantBuffer<cbBlur>	m_cb0_BlurInfo;

	struct cbRadial
	{
		Math::Vector2	Center = { 0.5f,0.5f };
		float			Strength = 0.0f;
		int				SampleNum = 12;
	};
	KdConstantBuffer<cbRadial> m_cb0_RadialBlurInfo;

	// 色収差用
	struct cbChromaticAberration
	{
		Math::Vector2	Center = { 0.5f,0.5f };
		float			Strength = 0.0f;
		int				_blank = 0;
	};
	KdConstantBuffer<cbChromaticAberration> m_cb0_ChromaticAberrationInfo;

	// 白黒用
	struct cbMonochrome
	{
		float	Strength = 0.0f;
		float	Contrast = 1.0f;
		float	Pivot = 0.5f;
		float	_blank = 0.0f;
	};
	KdConstantBuffer<cbMonochrome> m_cb0_MonochromeInfo;

	struct cbDepthOfField
	{
		float NearClippingDistance = 0.0f;
		float FarClippingDistance = 1000.0f;

		float FocusDistance = 0.0f;
		float FocusForeRange = 0.0f;
		float FocusBackRange = 1000.0f;
		int   _blank[3] = { 0, 0, 0 };
	};
	KdConstantBuffer<cbDepthOfField>	m_cb0_DoFInfo;

	struct cbBrightFilter
	{
		float Threshold = 0.0f;
		int _blank[3] = { 0, 0, 0 };
	};
	KdConstantBuffer<cbBrightFilter>	m_cb0_BrightInfo;

	KdRenderTargetPack	m_postEffectRTPack;

	KdRenderTargetPack	m_blurRTPack;
	KdRenderTargetPack	m_strongBlurRTPack;
	KdRenderTargetPack	m_radialBlurRTPack;
	KdRenderTargetPack	m_chromaticAberrationRTPack;
	KdRenderTargetPack	m_monochromeRTPack;

	KdRenderTargetPack	m_depthOfFieldRTPack;

	KdRenderTargetPack	m_brightEffectRTPack;
	static const int	kLightBloomNum = 4;
	KdRenderTargetPack	m_lightBloomRTPack[kLightBloomNum];

	KdRenderTargetChanger m_postEffectRTChanger;
	KdRenderTargetChanger m_brightRTChanger;

	Vertex m_screenVert[4];

	// ラジアルブラー
	static constexpr float kRadialBlurStrength = 0.1f;
	float m_radialBlurDuration = 0.0f;
	float m_radialBlurTimer = 0.0f;

	// 色収差
	float m_chromaticAberrationStrength = 0.05f;
	float m_chromaticAberrationDuration = 0.0f;
	float m_chromaticAberrationTimer = 0.0f;

	// 白黒
	// 残り時間の割合がこれ以下になったら、色を戻し始める(1.0 … 始めから戻し始める / 0.5 … 半分までは完全な白黒)
	static constexpr float kMonochromeFadeRatio = 1.0f;
	// 白と黒の分かれ方(コントラストを上げるほど、はっきり分かれる)と、その境目の明るさ
	static constexpr float kMonochromeContrast = 3.0f;
	static constexpr float kMonochromePivot = 0.5f;
	float m_monochromeDuration = 0.0f;
	float m_monochromeTimer = 0.0f;
};
