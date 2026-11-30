#include "SpriteEffectManager.h"

#include "../../main.h"

namespace
{
	//-------------------------------------------------------------------------
	// シェーダーのバイナリ
	// .shaderInc は「const BYTE compiledBuffer[] = { ... };」を定義するだけのファイル。
	// 関数の中で include すると、約55KBの配列がスタックに乗ってしまう(警告 C6262)。
	// 名前空間ごとに分けて、静的領域(プログラム全体で1つ)に置く。
	//-------------------------------------------------------------------------
	namespace SpawnCS
	{
#include "SpriteEffect_CS_Spawn.shaderInc"
	}
	namespace SimulateCS
	{
#include "SpriteEffect_CS_Simulate.shaderInc"
	}
	namespace DrawVS
	{
#include "SpriteEffect_VS.shaderInc"
	}
	namespace DrawPS
	{
#include "SpriteEffect_PS.shaderInc"
	}

	// これより短いベクトルは「向きなし」として扱う(長さの2乗)
	constexpr float kMinDirLengthSq = 0.0001f;

	// 最後の粒が消えるまでの余裕(秒)
	constexpr float kActiveMargin = 0.1f;

	// JSONに書ける項目名(書き間違いの警告用)
	const std::unordered_set<std::string> kKnownKeys =
	{
		"Texture", "Billboard", "Blend", "SizeEase",
		"Count", "Life", "Speed", "StartSize", "EndSize", "Rotation", "RotationSpeed",
		"Spread", "UpBias", "Gravity", "Drag", "PosRadius", "OffsetY",
		"StretchRatio", "StretchSpeed",
		"Split", "FrameMode", "FrameSpeed",
		"GrowRate", "FadeStart", "Bright",
		"StartColor", "EndColor",
		"MaxParticles",
	};

	// 知らない項目名があれば出力ウィンドウに警告を出す(大文字小文字の間違いなどに気づくため)
	void WarnUnknownKeys(const std::string& name, const nlohmann::json& json)
	{
		for (auto it = json.begin(); it != json.end(); ++it)
		{
			if (kKnownKeys.find(it.key()) == kKnownKeys.end())
			{
				OutputDebugStringA(("SpriteEffect: 未知の項目です(無視されます) [" + name + "] " + it.key() + "\n").c_str());
			}
		}
	}

	// 描画前のパイプライン(シェーダー・入力レイアウト・トポロジー)を覚えておき、
	// スコープを抜けるときに元へ戻す
	class PipelineStateScope
	{
	public:
		explicit PipelineStateScope(ID3D11DeviceContext* pDevCon) : m_pDevCon(pDevCon)
		{
			m_pDevCon->VSGetShader(&m_pVS, nullptr, nullptr);
			m_pDevCon->PSGetShader(&m_pPS, nullptr, nullptr);
			m_pDevCon->IAGetInputLayout(&m_pLayout);
			m_pDevCon->IAGetPrimitiveTopology(&m_topology);
		}

		~PipelineStateScope()
		{
			m_pDevCon->VSSetShader(m_pVS, nullptr, 0);
			m_pDevCon->PSSetShader(m_pPS, nullptr, 0);
			m_pDevCon->IASetInputLayout(m_pLayout);
			if (m_topology != D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED)
			{
				m_pDevCon->IASetPrimitiveTopology(m_topology);
			}

			KdSafeRelease(m_pVS);
			KdSafeRelease(m_pPS);
			KdSafeRelease(m_pLayout);
		}

		PipelineStateScope(const PipelineStateScope&) = delete;
		PipelineStateScope& operator=(const PipelineStateScope&) = delete;

	private:
		ID3D11DeviceContext* m_pDevCon = nullptr;
		ID3D11VertexShader* m_pVS = nullptr;
		ID3D11PixelShader* m_pPS = nullptr;
		ID3D11InputLayout* m_pLayout = nullptr;
		D3D11_PRIMITIVE_TOPOLOGY	m_topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
	};
}

float SpriteEffectManager::Range::Random() const
{
	return (maxValue > minValue) ? KdRandom::GetFloat(minValue, maxValue) : minValue;
}

//=============================================================================
// 初期化・解放
//=============================================================================

bool SpriteEffectManager::Init()
{
	if (m_isInitialized) { return true; }

	// 定数バッファ・発生依頼バッファ
	m_cbSimulate.Create();
	m_cbSpawn.Create();
	m_cbDraw.Create();

	m_requestBuffer.CreateStructured(sizeof(SpriteSpawnRequest), kMaxSpawnPerFrame, D3D11_USAGE_DYNAMIC, nullptr);

	if (!CreateShaders())
	{
		Release();
		return false;
	}

	m_isInitialized = true;

	LoadDefinitions();

	return true;
}

bool SpriteEffectManager::CreateShaders()
{
	auto* _pDev = KdDirect3D::Instance().WorkDev();

	if (FAILED(_pDev->CreateComputeShader(SpawnCS::compiledBuffer, sizeof(SpawnCS::compiledBuffer), nullptr, &m_CS_Spawn)))
	{
		assert(0 && "SpriteEffect Spawn Compute Shader作成失敗");
		return false;
	}

	if (FAILED(_pDev->CreateComputeShader(SimulateCS::compiledBuffer, sizeof(SimulateCS::compiledBuffer), nullptr, &m_CS_Simulate)))
	{
		assert(0 && "SpriteEffect Simulate Compute Shader作成失敗");
		return false;
	}

	if (FAILED(_pDev->CreateVertexShader(DrawVS::compiledBuffer, sizeof(DrawVS::compiledBuffer), nullptr, &m_VS)))
	{
		assert(0 && "SpriteEffect 頂点シェーダー作成失敗");
		return false;
	}

	if (FAILED(_pDev->CreatePixelShader(DrawPS::compiledBuffer, sizeof(DrawPS::compiledBuffer), nullptr, &m_PS)))
	{
		assert(0 && "SpriteEffect ピクセルシェーダー作成失敗");
		return false;
	}

	return true;
}

void SpriteEffectManager::Release()
{
	for (auto& def : m_definitions)
	{
		ReleaseDefinition(def);
	}
	m_definitions.clear();
	m_nameToIndex.clear();

	KdSafeRelease(m_CS_Spawn);
	KdSafeRelease(m_CS_Simulate);
	KdSafeRelease(m_VS);
	KdSafeRelease(m_PS);

	m_requestBuffer.Release();

	m_cbSimulate.Release();
	m_cbSpawn.Release();
	m_cbDraw.Release();

	m_isInitialized = false;
}

void SpriteEffectManager::Reload()
{
	LoadDefinitions();
}

void SpriteEffectManager::ReleaseDefinition(Definition& def)
{
	if (def.spPool)
	{
		def.spPool->Release();
		def.spPool = nullptr;
	}

	def.requests.clear();
	def.activeTimer = 0.0f;
}

bool SpriteEffectManager::CreatePool(Definition& def)
{
	if (def.spPool)
	{
		def.spPool->Release();
	}
	else
	{
		def.spPool = std::make_shared<KdBuffer>();
	}

	// 全員「死んでいる」状態(Life=0)で初期化する(SpriteParticleGpu() で全項目が0になる)
	std::vector<SpriteParticleGpu> _initParticles(def.poolSize, SpriteParticleGpu());

	D3D11_SUBRESOURCE_DATA _srd = { _initParticles.data(), 0, 0 };
	if (!def.spPool->CreateStructuredRW(sizeof(SpriteParticleGpu), def.poolSize, &_srd))
	{
		assert(0 && "SpriteEffect パーティクルプール作成失敗");
		return false;
	}

	def.nextIndex = 0;
	def.activeTimer = 0.0f;
	def.requests.clear();

	return true;
}

//=============================================================================
// JSONの読み込み
//=============================================================================

bool SpriteEffectManager::LoadDefinitions()
{
	// 書き間違い(カンマ忘れなど)で例外が出ても落とさず、今の定義を使い続ける
	nlohmann::json _json;
	try
	{
		ASSET_MGR.LoadJson("SpriteEffectData", _json);
	}
	catch (const nlohmann::json::exception& e)
	{
		OutputDebugStringA(("SpriteEffectData.json の読み込みに失敗しました: " + std::string(e.what()) + "\n").c_str());
		return false;
	}

	// ここまで成功したら、古い定義(GPUリソース含む)を入れ替える
	for (auto& def : m_definitions)
	{
		ReleaseDefinition(def);
	}
	m_definitions.clear();
	m_nameToIndex.clear();

	for (auto it = _json.begin(); it != _json.end(); ++it)
	{
		// 1件が壊れていても、他のエフェクトは読み込む
		try
		{
			LoadDefinition(it.key(), it.value());
		}
		catch (const nlohmann::json::exception& e)
		{
			OutputDebugStringA(("SpriteEffect: 定義の読み込みに失敗しました [" + it.key() + "]: " + std::string(e.what()) + "\n").c_str());
		}
	}

	return true;
}

void SpriteEffectManager::ReadRange(const nlohmann::json& json, const char* key, Range& out)
{
	if (!json.contains(key)) { return; }

	const nlohmann::json& _v = json[key];
	if (_v.is_array() && _v.size() >= 2)
	{
		out.minValue = _v[0].get<float>();
		out.maxValue = _v[1].get<float>();

		// [大, 小] の順に書かれていても、小さい方を最小として扱う
		if (out.minValue > out.maxValue)
		{
			std::swap(out.minValue, out.maxValue);
		}
	}
	else if (_v.is_number())
	{
		out.minValue = out.maxValue = _v.get<float>();
	}
}

void SpriteEffectManager::ReadColor(const nlohmann::json& json, const char* key, Math::Color& out)
{
	if (!json.contains(key)) { return; }

	const nlohmann::json& _v = json[key];
	if (_v.is_array() && _v.size() >= 4)
	{
		out = Math::Color(_v[0].get<float>(), _v[1].get<float>(), _v[2].get<float>(), _v[3].get<float>());
	}
}

void SpriteEffectManager::LoadDefinition(const std::string& name, const nlohmann::json& json)
{
	WarnUnknownKeys(name, json);

	// ----- 画像 -----
	const std::string _texName = json.value("Texture", std::string(""));
	if (_texName.empty())
	{
		OutputDebugStringA(("SpriteEffect: \"Texture\" が指定されていません [" + name + "]\n").c_str());
		return;
	}

	std::shared_ptr<KdTexture> _spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(_texName));
	if (!_spTex)
	{
		OutputDebugStringA(("SpriteEffect: 画像を読み込めません [" + name + "] " + _texName + "\n").c_str());
		return;
	}

	Definition _def;
	_def.spTex = _spTex;

	// ----- 種類 -----
	const std::string _billboard = json.value("Billboard", std::string("Camera"));
	if (_billboard == "Stretch")		_def.billboard = BillboardType::Stretch;
	else if (_billboard == "Ground")	_def.billboard = BillboardType::Ground;
	else								_def.billboard = BillboardType::Camera;

	const std::string _blend = json.value("Blend", std::string("Alpha"));
	_def.blend = (_blend == "Add") ? BlendType::Add : BlendType::Alpha;

	const std::string _sizeEase = json.value("SizeEase", std::string("Linear"));
	if (_sizeEase == "InSine")			_def.sizeEase = EaseType::InSine;
	else if (_sizeEase == "OutSine")	_def.sizeEase = EaseType::OutSine;
	else								_def.sizeEase = EaseType::Linear;

	// ----- 範囲 -----
	ReadRange(json, "Count", _def.count);
	ReadRange(json, "Life", _def.life);
	ReadRange(json, "Speed", _def.speed);
	ReadRange(json, "StartSize", _def.startSize);
	ReadRange(json, "EndSize", _def.endSize);
	ReadRange(json, "Rotation", _def.rotation);
	ReadRange(json, "RotationSpeed", _def.rotationSpeed);

	// ----- 数値 -----
	_def.spread = json.value("Spread", 0.0f);
	_def.upBias = json.value("UpBias", 0.0f);
	_def.gravity = json.value("Gravity", 0.0f);
	_def.drag = json.value("Drag", 0.0f);
	_def.posRadius = json.value("PosRadius", 0.0f);
	_def.offsetY = json.value("OffsetY", 0.0f);
	_def.stretchRatio = json.value("StretchRatio", 1.0f);
	_def.stretchSpeed = json.value("StretchSpeed", 0.0f);

	// 出現時の拡大・消滅時のフェード(どちらも寿命に対する割合 0〜1)
	_def.growRate = std::clamp(json.value("GrowRate", 0.0f), 0.0f, 1.0f);
	_def.fadeStart = std::clamp(json.value("FadeStart", 1.0f), 0.0f, 1.0f);

	// DrawBright描画
	_def.isBright = json.value("Bright", false);

	// ----- 色 -----
	ReadColor(json, "StartColor", _def.startColor);
	ReadColor(json, "EndColor", _def.endColor);

	// ----- 連番画像(複数コマが並んだ画像) -----
	// "Split": [横, 縦]
	if (json.contains("Split") && json["Split"].is_array() && json["Split"].size() >= 2)
	{
		_def.splitX = std::max(1, json["Split"][0].get<int>());
		_def.splitY = std::max(1, json["Split"][1].get<int>());
	}

	// コマの選び方: "Life"(寿命で順に進む。省略時) / "Random"(発生ごとにランダム)
	_def.isFrameRandom = (json.value("FrameMode", std::string("Life")) == "Random");

	// 連番を進める速さの倍率(1で寿命の間に1周)
	_def.frameSpeed = json.value("FrameSpeed", 1.0f);

	// ----- プール -----
	_def.poolSize = (UINT)std::max(kMinParticles, json.value("MaxParticles", (int)kDefaultMaxParticles));
	_def.requests.reserve(kMaxSpawnPerFrame);

	if (!CreatePool(_def))
	{
		return;
	}

	// ----- 登録 -----
	m_nameToIndex[name] = (int)m_definitions.size();
	m_definitions.push_back(std::move(_def));
}

//=============================================================================
// 発生
//=============================================================================

void SpriteEffectManager::Play(const std::string& name, const Math::Vector3& pos, const Math::Vector3& dir, std::optional<float> rotationDeg)
{
	if (!m_isInitialized) { return; }

	auto _it = m_nameToIndex.find(name);
	if (_it == m_nameToIndex.end())
	{
		OutputDebugStringA(("SpriteEffect: 未定義のエフェクト名です: " + name + "\n").c_str());
		return;
	}

	Definition& _def = m_definitions[_it->second];

	// 向きが指定されていなければ、上向きを基準にする
	Math::Vector3 _baseDir = dir;
	if (_baseDir.LengthSquared() > kMinDirLengthSq)
	{
		_baseDir.Normalize();
	}
	else
	{
		_baseDir = Math::Vector3::Up;
	}

	const int _countMin = (int)_def.count.minValue;
	const int _countMax = std::max(_countMin, (int)_def.count.maxValue);
	const int _count = KdRandom::GetInt(_countMin, _countMax);

	for (int n = 0; n < _count; ++n)
	{
		// 1フレームの上限に達したら、これ以上は受け付けない
		if (_def.requests.size() >= kMaxSpawnPerFrame) { break; }

		_def.requests.push_back(MakeRequest(_def, pos, _baseDir, rotationDeg));
	}

	// この種類の粒が残っている可能性のある時間を延ばす(余裕を少し持たせる)
	_def.activeTimer = std::max(_def.activeTimer, _def.life.maxValue + kActiveMargin);
}

SpriteEffectManager::SpriteSpawnRequest SpriteEffectManager::MakeRequest(Definition& def, const Math::Vector3& pos, const Math::Vector3& baseDir, std::optional<float> rotationDeg)
{
	SpriteSpawnRequest _req;

	// 飛ぶ向き = 指定された向き + ばらつき + 上向きの偏り
	Math::Vector3 _v = baseDir;
	if (def.spread > 0.0f)
	{
		_v += Math::Vector3(
			KdRandom::GetFloat(-def.spread, def.spread),
			KdRandom::GetFloat(-def.spread, def.spread),
			KdRandom::GetFloat(-def.spread, def.spread));
	}
	_v.y += def.upBias;

	if (_v.LengthSquared() < kMinDirLengthSq)
	{
		_v = Math::Vector3::Up;
	}
	_v.Normalize();

	_req.Vel = _v * def.speed.Random();

	// 発生位置
	_req.Pos = pos;
	if (def.posRadius > 0.0f)
	{
		// Ground は地面に寝ているので、高さはばらつかせない(水平方向だけ)
		const float _posRadiusY = (def.billboard == BillboardType::Ground) ? 0.0f : def.posRadius;

		_req.Pos += Math::Vector3(
			KdRandom::GetFloat(-def.posRadius, def.posRadius),
			(_posRadiusY > 0.0f) ? KdRandom::GetFloat(-_posRadiusY, _posRadiusY) : 0.0f,
			KdRandom::GetFloat(-def.posRadius, def.posRadius));
	}
	_req.Pos.y += def.offsetY;

	// 寿命
	_req.Life = std::max(0.01f, def.life.Random());

	// 大きさ(開始と終了で同じ乱数を使い、粒ごとの大小の関係を保つ)
	const float _r = KdRandom::GetFloat(0.0f, 1.0f);
	_req.StartSize = def.startSize.minValue + (def.startSize.maxValue - def.startSize.minValue) * _r;
	_req.EndSize = def.endSize.minValue + (def.endSize.maxValue - def.endSize.minValue) * _r;

	// 回転
	_req.Rot = DirectX::XMConvertToRadians(rotationDeg ? *rotationDeg : def.rotation.Random());
	_req.RotSpeed = DirectX::XMConvertToRadians(def.rotationSpeed.Random());

	// リングバッファの次の枠を割り当てる
	_req.Target = def.nextIndex;
	def.nextIndex = (def.nextIndex + 1) % def.poolSize;

	return _req;
}

//=============================================================================
// 更新
//=============================================================================

void SpriteEffectManager::Update()
{
	if (!m_isInitialized) { return; }

	UpdateHotReload();

	// ヒットストップ中は0になり、粒の動きも止まる
	const float _dt = Application::Instance().GetDeltaTime();

	ID3D11DeviceContext* _pDevCon = KdDirect3D::Instance().WorkDevContext();

	bool _isDispatched = false;

	for (auto& def : m_definitions)
	{
		// 発生依頼も生きている粒もなければ、この種類は何もしない
		if (!def.IsActive()) { continue; }

		DispatchSpawn(_pDevCon, def);
		DispatchSimulate(_pDevCon, def, _dt);

		def.activeTimer -= _dt;
		_isDispatched = true;
	}

	//-----------------------------------------------------------
	// CSで使ったUAV/SRV/シェーダーの後始末(次の描画に影響を残さないため)
	// UAVを外さないと、頂点シェーダーのSRVとして使えない
	//-----------------------------------------------------------
	if (_isDispatched)
	{
		ID3D11UnorderedAccessView* _pNullUAV = nullptr;
		_pDevCon->CSSetUnorderedAccessViews(0, 1, &_pNullUAV, nullptr);
		ID3D11ShaderResourceView* _pNullSRV = nullptr;
		_pDevCon->CSSetShaderResources(0, 1, &_pNullSRV);
		_pDevCon->CSSetShader(nullptr, nullptr, 0);
	}
}

void SpriteEffectManager::UpdateHotReload()
{
	// 調整用: F5キーで JSON を読み直す(押しっぱなしでは1回だけ)
	// 不要になったら、この関数と Update() 内の呼び出しごと削除してよい
	if (GetAsyncKeyState(VK_F5) & 0x8000)
	{
		if (!m_isReloadKey)
		{
			Reload();
		}
		m_isReloadKey = true;
	}
	else
	{
		m_isReloadKey = false;
	}
}

void SpriteEffectManager::DispatchSpawn(ID3D11DeviceContext* pDevCon, Definition& def)
{
	if (def.requests.empty()) { return; }

	const UINT _requestCount = (UINT)def.requests.size();

	m_requestBuffer.WriteData(def.requests.data(), sizeof(SpriteSpawnRequest) * _requestCount);

	m_cbSpawn.Work().RequestCount = _requestCount;
	m_cbSpawn.Write();

	pDevCon->CSSetShader(m_CS_Spawn, nullptr, 0);
	pDevCon->CSSetConstantBuffers(0, 1, m_cbSpawn.GetAddress());
	pDevCon->CSSetShaderResources(0, 1, m_requestBuffer.GetSRVAddress());
	pDevCon->CSSetUnorderedAccessViews(0, 1, def.spPool->GetUAVAddress(), nullptr);

	pDevCon->Dispatch((_requestCount + kSpawnThreadGroupSize - 1) / kSpawnThreadGroupSize, 1, 1);

	def.requests.clear();
}

void SpriteEffectManager::DispatchSimulate(ID3D11DeviceContext* pDevCon, const Definition& def, float deltaTime)
{
	cbSimulate& _cb = m_cbSimulate.Work();
	_cb.DeltaTime = deltaTime;
	_cb.Gravity = def.gravity;
	_cb.Drag = def.drag;
	_cb.Count = def.poolSize;
	m_cbSimulate.Write();

	pDevCon->CSSetShader(m_CS_Simulate, nullptr, 0);
	pDevCon->CSSetConstantBuffers(0, 1, m_cbSimulate.GetAddress());
	pDevCon->CSSetUnorderedAccessViews(0, 1, def.spPool->GetUAVAddress(), nullptr);

	pDevCon->Dispatch((def.poolSize + kSimulateThreadGroupSize - 1) / kSimulateThreadGroupSize, 1, 1);
}

//=============================================================================
// 描画
//=============================================================================

bool SpriteEffectManager::HasActiveEffect(bool isBright) const
{
	for (const auto& def : m_definitions)
	{
		if (def.IsActive() && def.isBright == isBright) { return true; }
	}
	return false;
}

void SpriteEffectManager::DrawUnLit()
{
	Draw(false);
}

void SpriteEffectManager::DrawBright()
{
	Draw(true);
}

void SpriteEffectManager::Draw(bool isBright)
{
	if (!m_isInitialized) { return; }

	// 描くものがなければ、パイプラインの保存・復元も含めて何もしない
	if (!HasActiveEffect(isBright)) { return; }

	ID3D11DeviceContext* _pDevCon = KdDirect3D::Instance().WorkDevContext();

	// 今のパイプラインを覚えておく(スコープを抜けると元へ戻る)
	PipelineStateScope _pipelineScope(_pDevCon);

	//-------------------------------------------------
	// 共通の設定
	//-------------------------------------------------
	_pDevCon->VSSetShader(m_VS, nullptr, 0);
	_pDevCon->PSSetShader(m_PS, nullptr, 0);

	// 頂点バッファ・入力レイアウトは使わない(SV_VertexID/SV_InstanceIDのみで完結)
	_pDevCon->IASetInputLayout(nullptr);
	_pDevCon->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	_pDevCon->VSSetConstantBuffers(7, 1, KdShaderManager::Instance().GetCameraCBAddress());
	_pDevCon->VSSetConstantBuffers(4, 1, m_cbDraw.GetAddress());

	// 奥行きは見るが書かない / 両面描画 / 画像の端は延長
	KdShaderManager::Instance().ChangeDepthStencilState(KdDepthStencilState::ZWriteDisable);
	KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullNone);
	KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Linear_Clamp, 0);

	// 半透明(Alpha)を先に、加算(Add)を後に描く
	DrawBlend(BlendType::Alpha, isBright);
	DrawBlend(BlendType::Add, isBright);

	//-------------------------------------------------
	// 後始末
	//-------------------------------------------------
	ID3D11ShaderResourceView* _pNullSRV = nullptr;
	_pDevCon->VSSetShaderResources(0, 1, &_pNullSRV);
	_pDevCon->PSSetShaderResources(0, 1, &_pNullSRV);

	KdShaderManager::Instance().UndoSamplerState(0);
	KdShaderManager::Instance().UndoRasterizerState();
	KdShaderManager::Instance().UndoDepthStencilState();
}

void SpriteEffectManager::DrawBlend(BlendType blend, bool isBright)
{
	ID3D11DeviceContext* _pDevCon = KdDirect3D::Instance().WorkDevContext();

	for (auto& def : m_definitions)
	{
		if (def.blend != blend) { continue; }
		if (def.isBright != isBright) { continue; }
		if (!def.IsActive()) { continue; }

		WriteDrawConstants(def);

		_pDevCon->VSSetShaderResources(0, 1, def.spPool->GetSRVAddress());
		_pDevCon->PSSetShaderResources(0, 1, def.spTex->WorkSRViewAddress());

		KdShaderManager::Instance().ChangeBlendState((blend == BlendType::Add) ? KdBlendState::Add : KdBlendState::Alpha);

		// 6頂点(2三角形=1枚の板) × プールの大きさ。死んでいる粒は頂点シェーダーで破棄される
		_pDevCon->DrawInstanced(6, def.poolSize, 0, 0);

		KdShaderManager::Instance().UndoBlendState();
	}
}

void SpriteEffectManager::WriteDrawConstants(const Definition& def)
{
	cbDraw& _cb = m_cbDraw.Work();
	_cb.StretchRatio = def.stretchRatio;
	_cb.StretchSpeed = def.stretchSpeed;
	_cb.Billboard = (UINT)def.billboard;
	_cb.SizeEase = (UINT)def.sizeEase;
	_cb.SplitX = (UINT)def.splitX;
	_cb.SplitY = (UINT)def.splitY;
	_cb.FrameRandom = def.isFrameRandom ? 1u : 0u;
	_cb.FrameSpeed = def.frameSpeed;
	_cb.StartColor = Math::Vector4(def.startColor.x, def.startColor.y, def.startColor.z, def.startColor.w);
	_cb.EndColor = Math::Vector4(def.endColor.x, def.endColor.y, def.endColor.z, def.endColor.w);
	_cb.GrowRate = def.growRate;
	_cb.FadeStart = def.fadeStart;
	m_cbDraw.Write();
}

void SpriteEffectManager::Clear()
{
	if (!m_isInitialized) { return; }

	// GPU上の粒も消すため、プールを作り直す(全員「死んでいる」状態に戻る)
	for (auto& def : m_definitions)
	{
		CreatePool(def);
	}
}
