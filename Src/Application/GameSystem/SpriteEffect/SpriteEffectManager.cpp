#include "SpriteEffectManager.h"

#include "AssetManager.h"

#include "../../main.h"

float SpriteEffectManager::Range::Random() const
{
	return (maxValue > minValue) ? KdRandom::GetFloat(minValue, maxValue) : minValue;
}

bool SpriteEffectManager::Init()
{
	if (m_isInitialized) { return true; }

	//-------------------------------------------------
	// 定数バッファ・発生依頼バッファ
	//-------------------------------------------------
	m_cbSimulate.Create();
	m_cbSpawn.Create();
	m_cbDraw.Create();

	m_requestBuffer.CreateStructured(sizeof(SpriteSpawnRequest), kMaxSpawnPerFrame, D3D11_USAGE_DYNAMIC, nullptr);

	//-------------------------------------------------
	// シェーダー生成
	//-------------------------------------------------
	{
#include "SpriteEffect_CS_Spawn.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateComputeShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_CS_Spawn)))
		{
			assert(0 && "SpriteEffect Spawn Compute Shader作成失敗");
			Release();
			return false;
		}
	}
	{
#include "SpriteEffect_CS_Simulate.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateComputeShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_CS_Simulate)))
		{
			assert(0 && "SpriteEffect Simulate Compute Shader作成失敗");
			Release();
			return false;
		}
	}
	{
#include "SpriteEffect_VS.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreateVertexShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_VS)))
		{
			assert(0 && "SpriteEffect 頂点シェーダー作成失敗");
			Release();
			return false;
		}
	}
	{
#include "SpriteEffect_PS.shaderInc"

		if (FAILED(KdDirect3D::Instance().WorkDev()->CreatePixelShader(compiledBuffer, sizeof(compiledBuffer), nullptr, &m_PS)))
		{
			assert(0 && "SpriteEffect ピクセルシェーダー作成失敗");
			Release();
			return false;
		}
	}

	m_isInitialized = true;

	LoadDefinitions();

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

void SpriteEffectManager::ReleaseDefinition(Definition& _def)
{
	if (_def.spPool)
	{
		_def.spPool->Release();
		_def.spPool = nullptr;
	}

	_def.requests.clear();
	_def.activeTimer = 0.0f;
}

bool SpriteEffectManager::CreatePool(Definition& _def)
{
	if (_def.spPool)
	{
		_def.spPool->Release();
	}
	else
	{
		_def.spPool = std::make_shared<KdBuffer>();
	}

	// 全員「死んでいる」状態(Life=0)で初期化する
	std::vector<SpriteParticleGpu> initParticles(_def.poolSize);
	for (auto& p : initParticles)
	{
		p = SpriteParticleGpu();
		p.Pos = Math::Vector3::Zero;
		p.Vel = Math::Vector3::Zero;
		p.Life = 0.0f;
		p.LifeMax = 0.0f;
		p.StartSize = 0.0f;
		p.EndSize = 0.0f;
		p.Rot = 0.0f;
		p.RotSpeed = 0.0f;
	}

	D3D11_SUBRESOURCE_DATA srd = { initParticles.data(), 0, 0 };
	if (!_def.spPool->CreateStructuredRW(sizeof(SpriteParticleGpu), _def.poolSize, &srd))
	{
		assert(0 && "SpriteEffect パーティクルプール作成失敗");
		return false;
	}

	_def.nextIndex = 0;
	_def.activeTimer = 0.0f;
	_def.requests.clear();

	return true;
}

bool SpriteEffectManager::LoadDefinitions()
{
	// ====================================================
	// JSONの読み込み
	// 書き間違い(カンマ忘れなど)で例外が出ても落とさず、今の定義を使い続ける
	// ====================================================
	nlohmann::json json;
	try
	{
		ASSET_MGR.LoadJson("SpriteEffectData", json);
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

	for (auto it = json.begin(); it != json.end(); ++it)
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

void SpriteEffectManager::LoadDefinition(const std::string& _name, const nlohmann::json& _json)
{
	// ----- 読み込み用の小さな道具 -----

	// [最小, 最大] の配列を読む(単一の数値なら 最小=最大)
	auto readRange = [&](const char* _key, Range& _out)
		{
			if (!_json.contains(_key)) return;

			const nlohmann::json& v = _json[_key];
			if (v.is_array() && v.size() >= 2)
			{
				_out.minValue = v[0].get<float>();
				_out.maxValue = v[1].get<float>();
			}
			else if (v.is_number())
			{
				_out.minValue = _out.maxValue = v.get<float>();
			}
		};

	// [r, g, b, a] の配列を読む
	auto readColor = [&](const char* _key, Math::Color& _out)
		{
			if (!_json.contains(_key)) return;

			const nlohmann::json& v = _json[_key];
			if (v.is_array() && v.size() >= 4)
			{
				_out = Math::Color(v[0].get<float>(), v[1].get<float>(), v[2].get<float>(), v[3].get<float>());
			}
		};

	// ----- 画像 -----
	const std::string texName = _json.value("Texture", std::string(""));
	if (texName.empty())
	{
		OutputDebugStringA(("SpriteEffect: \"Texture\" が指定されていません [" + _name + "]\n").c_str());
		return;
	}

	std::shared_ptr<KdTexture> spTex = KdAssets::Instance().m_textures.GetData(ASSET_MGR.GetFilePath(texName));
	if (!spTex)
	{
		OutputDebugStringA(("SpriteEffect: 画像を読み込めません [" + _name + "] " + texName + "\n").c_str());
		return;
	}

	Definition def;
	def.spTex = spTex;

	// ----- 種類 -----
	const std::string billboard = _json.value("Billboard", std::string("Camera"));
	if (billboard == "Stretch")			def.billboard = BillboardType::Stretch;
	else if (billboard == "Ground")		def.billboard = BillboardType::Ground;
	else								def.billboard = BillboardType::Camera;

	const std::string blend = _json.value("Blend", std::string("Alpha"));
	def.blend = (blend == "Add") ? BlendType::Add : BlendType::Alpha;

	const std::string sizeEase = _json.value("SizeEase", std::string("Linear"));
	if (sizeEase == "InSine")			def.sizeEase = EaseType::InSine;
	else if (sizeEase == "OutSine")		def.sizeEase = EaseType::OutSine;
	else								def.sizeEase = EaseType::Linear;

	// ----- 数値 -----
	readRange("Count", def.count);
	readRange("Life", def.life);
	readRange("Speed", def.speed);
	readRange("StartSize", def.startSize);
	readRange("EndSize", def.endSize);
	readRange("Rotation", def.rotation);
	readRange("RotationSpeed", def.rotationSpeed);

	def.spread = _json.value("Spread", 0.0f);
	def.upBias = _json.value("UpBias", 0.0f);
	def.gravity = _json.value("Gravity", 0.0f);
	def.drag = _json.value("Drag", 0.0f);
	def.posRadius = _json.value("PosRadius", 0.0f);
	def.offsetY = _json.value("OffsetY", 0.0f);
	def.stretchRatio = _json.value("StretchRatio", 1.0f);
	def.stretchSpeed = _json.value("StretchSpeed", 0.0f);

	readColor("StartColor", def.startColor);
	readColor("EndColor", def.endColor);

	// 連番画像(複数コマが並んだ画像)の場合の分割数: "Split": [横, 縦]
	if (_json.contains("Split") && _json["Split"].is_array() && _json["Split"].size() >= 2)
	{
		def.splitX = std::max(1, _json["Split"][0].get<int>());
		def.splitY = std::max(1, _json["Split"][1].get<int>());
	}

	// 連番のコマの選び方: "Life"(寿命で順に進む。省略時) / "Random"(発生ごとにランダム)
	def.isFrameRandom = (_json.value("FrameMode", std::string("Life")) == "Random");

	// 連番を進める速さの倍率(1で寿命の間に1周)
	def.frameSpeed = _json.value("FrameSpeed", 1.0f);

	// ----- プール -----
	def.poolSize = (UINT)std::max(16, _json.value("MaxParticles", (int)kDefaultMaxParticles));
	def.requests.reserve(kMaxSpawnPerFrame);

	if (!CreatePool(def))
	{
		return;
	}

	// ----- 登録 -----
	m_nameToIndex[_name] = (int)m_definitions.size();
	m_definitions.push_back(std::move(def));
}

void SpriteEffectManager::Play(const std::string& _name, const Math::Vector3& _pos, const Math::Vector3& _dir, std::optional<float> _rotationDeg)
{
	if (!m_isInitialized) { return; }

	auto it = m_nameToIndex.find(_name);
	if (it == m_nameToIndex.end())
	{
		OutputDebugStringA(("SpriteEffect: 未定義のエフェクト名です: " + _name + "\n").c_str());
		return;
	}

	Definition& def = m_definitions[it->second];

	// 向きが指定されていなければ、上向きを基準にする
	Math::Vector3 dir = _dir;
	if (dir.LengthSquared() > 0.0001f)
	{
		dir.Normalize();
	}
	else
	{
		dir = Math::Vector3::Up;
	}

	const int countMin = (int)def.count.minValue;
	const int countMax = std::max(countMin, (int)def.count.maxValue);
	const int count = KdRandom::GetInt(countMin, countMax);

	for (int i = 0; i < count; ++i)
	{
		// 1フレームの上限に達したら、これ以上は受け付けない
		if (def.requests.size() >= kMaxSpawnPerFrame) { break; }

		SpriteSpawnRequest req;

		// 飛ぶ向き = 指定された向き + ばらつき + 上向きの偏り
		Math::Vector3 v = dir;
		if (def.spread > 0.0f)
		{
			v += Math::Vector3(
				KdRandom::GetFloat(-def.spread, def.spread),
				KdRandom::GetFloat(-def.spread, def.spread),
				KdRandom::GetFloat(-def.spread, def.spread));
		}
		v.y += def.upBias;

		if (v.LengthSquared() < 0.0001f)
		{
			v = Math::Vector3::Up;
		}
		v.Normalize();

		req.Vel = v * def.speed.Random();

		// 発生位置
		req.Pos = _pos;
		if (def.posRadius > 0.0f)
		{
			// Ground は地面に寝ているので、高さはばらつかせない(水平方向だけ)
			const float posRadiusY = (def.billboard == BillboardType::Ground) ? 0.0f : def.posRadius;

			req.Pos += Math::Vector3(
				KdRandom::GetFloat(-def.posRadius, def.posRadius),
				(posRadiusY > 0.0f) ? KdRandom::GetFloat(-posRadiusY, posRadiusY) : 0.0f,
				KdRandom::GetFloat(-def.posRadius, def.posRadius));
		}
		req.Pos.y += def.offsetY;

		// 寿命
		req.Life = std::max(0.01f, def.life.Random());

		// 大きさ(開始と終了で同じ乱数を使い、粒ごとの大小の関係を保つ)
		const float r = KdRandom::GetFloat(0.0f, 1.0f);
		req.StartSize = def.startSize.minValue + (def.startSize.maxValue - def.startSize.minValue) * r;
		req.EndSize = def.endSize.minValue + (def.endSize.maxValue - def.endSize.minValue) * r;

		// 回転
		req.Rot = DirectX::XMConvertToRadians(_rotationDeg ? *_rotationDeg : def.rotation.Random());
		req.RotSpeed = DirectX::XMConvertToRadians(def.rotationSpeed.Random());

		// リングバッファの次の枠を割り当てる
		req.Target = def.nextIndex;
		def.nextIndex = (def.nextIndex + 1) % def.poolSize;

		def.requests.push_back(req);
	}

	// この種類の粒が残っている可能性のある時間を延ばす(余裕を少し持たせる)
	def.activeTimer = std::max(def.activeTimer, def.life.maxValue + 0.1f);
}

void SpriteEffectManager::Update()
{
	if (!m_isInitialized) { return; }

	// ====================================================
	// 調整用: F5キーで JSON を読み直す(押しっぱなしでは1回だけ)
	// 不要になったら、このブロックごと削除してよい
	// ====================================================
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

	// ヒットストップ中は0になり、粒の動きも止まる
	const float dt = Application::Instance().GetDeltaTime();

	ID3D11DeviceContext* pDevCon = KdDirect3D::Instance().WorkDevContext();

	bool isDispatched = false;

	for (auto& def : m_definitions)
	{
		// 発生依頼も生きている粒もなければ、この種類は何もしない
		if (def.requests.empty() && def.activeTimer <= 0.0f) { continue; }

		//===========================================================
		// ① 発生依頼の反映(Spawn Compute Shader)
		//===========================================================
		if (!def.requests.empty())
		{
			const UINT requestCount = (UINT)def.requests.size();

			m_requestBuffer.WriteData(def.requests.data(), sizeof(SpriteSpawnRequest) * requestCount);

			m_cbSpawn.Work().RequestCount = requestCount;
			m_cbSpawn.Write();

			pDevCon->CSSetShader(m_CS_Spawn, nullptr, 0);
			pDevCon->CSSetConstantBuffers(0, 1, m_cbSpawn.GetAddress());
			pDevCon->CSSetShaderResources(0, 1, m_requestBuffer.GetSRVAddress());
			pDevCon->CSSetUnorderedAccessViews(0, 1, def.spPool->GetUAVAddress(), nullptr);

			// 64スレッド/グループ
			pDevCon->Dispatch((requestCount + 63) / 64, 1, 1);

			def.requests.clear();

			isDispatched = true;
		}

		//===========================================================
		// ② シミュレーション(Simulate Compute Shader)
		//===========================================================
		cbSimulate& cb = m_cbSimulate.Work();
		cb.DeltaTime = dt;
		cb.Gravity = def.gravity;
		cb.Drag = def.drag;
		cb.Count = def.poolSize;
		m_cbSimulate.Write();

		pDevCon->CSSetShader(m_CS_Simulate, nullptr, 0);
		pDevCon->CSSetConstantBuffers(0, 1, m_cbSimulate.GetAddress());
		pDevCon->CSSetUnorderedAccessViews(0, 1, def.spPool->GetUAVAddress(), nullptr);

		// 256スレッド/グループ
		pDevCon->Dispatch((def.poolSize + 255) / 256, 1, 1);

		isDispatched = true;

		def.activeTimer -= dt;
	}

	//-----------------------------------------------------------
	// CSで使ったUAV/SRV/シェーダーの後始末(次の描画に影響を残さないため)
	// UAVを外さないと、頂点シェーダーのSRVとして使えない
	//-----------------------------------------------------------
	if (isDispatched)
	{
		ID3D11UnorderedAccessView* pNullUAV = nullptr;
		pDevCon->CSSetUnorderedAccessViews(0, 1, &pNullUAV, nullptr);
		ID3D11ShaderResourceView* pNullSRV = nullptr;
		pDevCon->CSSetShaderResources(0, 1, &pNullSRV);
		pDevCon->CSSetShader(nullptr, nullptr, 0);
	}
}

void SpriteEffectManager::Draw()
{
	if (!m_isInitialized) { return; }

	// 描くものがあるか
	bool isAnyActive = false;
	for (auto& def : m_definitions)
	{
		if (def.activeTimer > 0.0f || !def.requests.empty())
		{
			isAnyActive = true;
			break;
		}
	}
	if (!isAnyActive) { return; }

	ID3D11DeviceContext* pDevCon = KdDirect3D::Instance().WorkDevContext();

	//-------------------------------------------------
	// 今のパイプラインを覚えておく(描画後に元へ戻す)
	//-------------------------------------------------
	ID3D11VertexShader* pPrevVS = nullptr;
	ID3D11PixelShader* pPrevPS = nullptr;
	ID3D11InputLayout* pPrevLayout = nullptr;
	D3D11_PRIMITIVE_TOPOLOGY prevTopology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;

	pDevCon->VSGetShader(&pPrevVS, nullptr, nullptr);
	pDevCon->PSGetShader(&pPrevPS, nullptr, nullptr);
	pDevCon->IAGetInputLayout(&pPrevLayout);
	pDevCon->IAGetPrimitiveTopology(&prevTopology);

	//-------------------------------------------------
	// 共通の設定
	//-------------------------------------------------
	pDevCon->VSSetShader(m_VS, nullptr, 0);
	pDevCon->PSSetShader(m_PS, nullptr, 0);

	// 頂点バッファ・入力レイアウトは使わない(SV_VertexID/SV_InstanceIDのみで完結)
	pDevCon->IASetInputLayout(nullptr);
	pDevCon->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	pDevCon->VSSetConstantBuffers(7, 1, KdShaderManager::Instance().GetCameraCBAddress());
	pDevCon->VSSetConstantBuffers(4, 1, m_cbDraw.GetAddress());

	// 奥行きは見るが書かない / 両面描画 / 画像の端は延長
	KdShaderManager::Instance().ChangeDepthStencilState(KdDepthStencilState::ZWriteDisable);
	KdShaderManager::Instance().ChangeRasterizerState(KdRasterizerState::CullNone);
	KdShaderManager::Instance().ChangeSamplerState(KdSamplerState::Linear_Clamp, 0);

	// 半透明(Alpha)を先に、加算(Add)を後に描く
	DrawBlend(BlendType::Alpha);
	DrawBlend(BlendType::Add);

	//-------------------------------------------------
	// 後始末
	//-------------------------------------------------
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	pDevCon->VSSetShaderResources(0, 1, &pNullSRV);
	pDevCon->PSSetShaderResources(0, 1, &pNullSRV);

	KdShaderManager::Instance().UndoSamplerState(0);
	KdShaderManager::Instance().UndoRasterizerState();
	KdShaderManager::Instance().UndoDepthStencilState();

	pDevCon->VSSetShader(pPrevVS, nullptr, 0);
	pDevCon->PSSetShader(pPrevPS, nullptr, 0);
	pDevCon->IASetInputLayout(pPrevLayout);
	if (prevTopology != D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED)
	{
		pDevCon->IASetPrimitiveTopology(prevTopology);
	}

	KdSafeRelease(pPrevVS);
	KdSafeRelease(pPrevPS);
	KdSafeRelease(pPrevLayout);
}

void SpriteEffectManager::DrawBlend(BlendType _blend)
{
	ID3D11DeviceContext* pDevCon = KdDirect3D::Instance().WorkDevContext();

	for (auto& def : m_definitions)
	{
		if (def.blend != _blend) { continue; }
		if (def.activeTimer <= 0.0f && def.requests.empty()) { continue; }

		// この種類の描画設定を転送する
		cbDraw& cb = m_cbDraw.Work();
		cb.StretchRatio = def.stretchRatio;
		cb.StretchSpeed = def.stretchSpeed;
		cb.Billboard = (UINT)def.billboard;
		cb.SizeEase = (UINT)def.sizeEase;
		cb.SplitX = (UINT)def.splitX;
		cb.SplitY = (UINT)def.splitY;
		cb.FrameRandom = def.isFrameRandom ? 1u : 0u;
		cb.FrameSpeed = def.frameSpeed;
		cb.StartColor = Math::Vector4(def.startColor.x, def.startColor.y, def.startColor.z, def.startColor.w);
		cb.EndColor = Math::Vector4(def.endColor.x, def.endColor.y, def.endColor.z, def.endColor.w);
		m_cbDraw.Write();

		pDevCon->VSSetShaderResources(0, 1, def.spPool->GetSRVAddress());
		pDevCon->PSSetShaderResources(0, 1, def.spTex->WorkSRViewAddress());

		const KdBlendState blend = (_blend == BlendType::Add) ? KdBlendState::Add : KdBlendState::Alpha;
		KdShaderManager::Instance().ChangeBlendState(blend);

		// 6頂点(2三角形=1枚の板) × プールの大きさ。死んでいる粒は頂点シェーダーで破棄される
		pDevCon->DrawInstanced(6, def.poolSize, 0, 0);

		KdShaderManager::Instance().UndoBlendState();
	}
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
