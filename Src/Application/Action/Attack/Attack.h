#pragma once

class Sword;
class TPSCamera;

// 攻撃1回ぶんの判定・演出を担当するクラス
//   Update()     … 毎フレーム: 経過フレームの更新、SE・エフェクトを出す
//   PostUpdate() … 毎フレーム: 当たり判定(ヒット区間の間だけ)
class Attack
{
public:

	enum AttackType
	{
		light,
		heavy,
		special,
		skill,
		flurry,		// 乱撃
		launch,		// 打ち上げ
		finish,		// 乱撃後の最終攻撃
	};

	// 1回のヒット判定区間
	struct HitWindow
	{
		float startFrame = 0.0f;
		float hitFrame = 0.0f;
		float seFrame = -1.0f;   // SEを鳴らすフレーム(負ならstartFrameで鳴らす)
		std::string seName = "";   // この区間で鳴らすSE(空なら、Attackに設定されたSE名を使う)
	};

	// 攻撃が当たったときの演出(技ごとに設定する。ComboData.json の "Hit")
	struct HitEffectParam
	{
		float shake = 0.0f;					// カメラの揺れの強さ(0なら揺らさない)
		float radialBlurDuration = 0.0f;	// ラジアルブラーの持続フレーム(0なら出さない)
		float chromaticDuration = 0.0f;		// 色収差の持続フレーム(0なら出さない)
		float chromaticStrength = 0.0f;		// 色収差の強さ(0なら既定の強さ)
		float hitStop = 0.0f;				// ヒットストップの秒数(0なら止めない)
		float monochromeDuration = 0.0f;	// 画面を白黒にする持続フレーム(0なら白黒にしない)
		float slowDuration = 0.0f;			// ヒットスローの時間(実時間の秒。0ならスローにしない)
		float slowScale = 1.0f;				// ヒットスローの始めの速さ(0.01〜1。小さいほど遅い。そこから元の速さへ戻る)
	};

	// 斬撃エフェクトの設定(乱撃の各ヒット区間の開始に合わせて、プレイヤーの周りに出す)
	struct SlashEffectParam
	{
		std::string name = "";		// SpriteEffectData.json のエフェクト名(空なら出さない)
		int   countMin = 2;			// 1区間あたりの本数
		int   countMax = 3;
		float radiusMin = 1.2f;		// プレイヤーからの水平距離(m)
		float radiusMax = 2.4f;
		float heightMin = 0.4f;		// 足元からの高さ(m)
		float heightMax = 2.0f;
	};

	// 技ごとのエフェクト1つ分(ComboData.json の "Fx" の1要素)
	struct FxParam
	{
		enum class Kind { Sprite, Effekseer, Decal };
		// Frame … 技の開始からのフレームで出す / Hit … 当たった瞬間に出す
		enum class Trigger { Frame, Hit };
		// Player … プレイヤーの足元 / Tip … 刀の先 / Root … 刀の根本(向きは根本→先端) / Enemy … 当たった敵(Frameでは足元になる)
		enum class Anchor { Player, Tip, Root, Enemy };
		// Preset … 指定なし(プリセットの値) / Fixed … rotation の角度 / Range … rotation〜rotationMax の間でランダム
		enum class RotationMode { Preset, Fixed, Range };

		Kind			kind = Kind::Sprite;
		std::string		name = "";		// Sprite … SpriteEffectData.json の名前 / Effekseer … efkefcのパス / Decal … テクスチャ名
		Trigger			trigger = Trigger::Hit;
		float			frame = 0.0f;	// Frame のとき(実時間に変換済み)
		std::vector<int> hits;			// Hit のとき、何発目で出すか(1始まり。-1は最後の1発。空なら毎回)
		Anchor			anchor = Anchor::Enemy;
		Math::Vector3	offset = Math::Vector3::Zero;	// 基準からのずらし(プレイヤーの 右・上・前)
		float			scale = 1.0f;	// Effekseer と Decal の大きさ(Spriteはプリセット側で決まる)
		float			yaw = 0.0f;		// Effekseer の向きの補正(度)
		RotationMode	rotationMode = RotationMode::Preset;
		float			rotation = 0.0f;	// Fixed … 角度 / Range … 最小
		float			rotationMax = 0.0f;	// Range … 最大
		std::vector<std::string> names;	// 空でなければ、出すたびにランダムで1つ選ぶ(nameより優先)

		// Effekseer を刀に追従させる(Anchor が Tip / Root のとき。向きは常に根本→先端)
		bool			isFollow = false;
		float			stopFrame = -1.0f;	// Follow のとき、この経過フレーム(実時間に変換済み)で止める。負なら攻撃が終わるまで
		Math::Vector3	axis = Math::Vector3::Up;	// Follow のとき、刃に沿わせたいエフェクト側の軸(ローカル)
	};

	enum AttackState
	{
		none,
		ready,
		active,
		end
	};

	enum ColliderType
	{
		sphere,
		box
	};

	Attack() = default;
	~Attack() { StopFollowFx(); }

	void Init();
	void Update();
	void PostUpdate();
	void DrawDebug();

	//-------------------------------------------------------------------------
	// 設定(攻撃を出す側が、Init の後に呼ぶ)
	//-------------------------------------------------------------------------

	void SetType(const AttackType type) { m_type = type; }
	AttackType GetType() const { return m_type; }

	void SetPlayerPos(const Math::Vector3& playerPos) { m_playerPos = playerPos; }

	void SetMatrix(const Math::Matrix& mWorld, float angle)
	{
		m_mPlayerWorld = mWorld;
		m_angle = angle;
	}

	void SetSword(const std::shared_ptr<Sword>& sword) { m_wpSword = sword; }
	void SetCamera(const std::shared_ptr<TPSCamera>& camera) { m_wpCamera = camera; }

	void SetColliderType(ColliderType type) { m_colliderType = type; }
	void SetHitType(const KdCollider::Type hitType) { m_hitType = hitType; }

	// 攻撃回数（コンボ数）の設定
	void SetAttackCnt(int attackCnt, int attackCntMax, int dmg)
	{
		m_attackCnt = attackCnt;
		m_attackCntMax = attackCntMax;
		m_dmg = dmg;
		m_isHitStop = false;
	}

	// 吹き飛ばす攻撃(最終段)かを直接指定する(コンボデータ用)
	// 指定しない場合は従来どおり m_attackCnt >= m_attackCntMax で判断する(ボスなど)
	void SetKnockdown(bool isKnockdown)
	{
		m_isKnockdown = isKnockdown;
		m_isKnockdownSet = true;
	}

	bool IsKnockdown() const
	{
		return m_isKnockdownSet ? m_isKnockdown : (m_attackCnt >= m_attackCntMax);
	}

	void SetBoxSize(const Math::Vector3& boxSize) { m_boxSize = boxSize; }
	void SetEarlyBoxSize(const Math::Vector3& size) { m_earlyBoxSize = size; m_isEarlyBox = true; }

	// ボックスの中心位置のオフセットを直接指定する(指定すると、Forwardに基づく自動計算を使わない)
	// 中心は「SetMatrixの行列の位置 + オフセット」になる。行列の平行移動が0なら、ワールド座標の中心になる
	void SetBoxOffset(const Math::Vector3& offset) { m_customBoxOffset = offset; m_isCustomBoxOffset = true; }

	void SetSwordPos(const Math::Vector3& swordPos) { m_pos = swordPos; }

	void SetRadius(float radius)
	{
		m_radius = radius;
		m_isCustomRadius = true;
	}

	// 攻撃の有効時間(フレーム)
	void SetEnableCnt(int cnt) { m_enableCnt = static_cast<float>(cnt); }

	// 攻撃判定が出現するフレーム（アタック開始からの経過フレーム）
	void SetHitStartFrame(float frame) { m_hitStartFrame = frame; }

	// 攻撃判定が出続けるフレーム数
	void SetHitFrame(const float frame) { m_hitFrame = frame; }

	// 複数のヒット区間を設定する(乱撃など、1回の再生で何度もヒットさせたい攻撃用)
	// これを設定した場合、SetHitStartFrame/SetHitFrameより優先される
	void SetHitWindows(const std::vector<HitWindow>& windows) { m_hitWindows = windows; }

	void SetSlashEffect(const SlashEffectParam& param) { m_slashEffect = param; }

	// 敵に当たるたびに呼ばれる関数を設定する(ヒット数のカウント用。1体ヒットさせるごとに1回呼ばれる)
	void SetOnHit(const std::function<void()>& onHit) { m_onHit = onHit; }

	// 技ごとのエフェクトを設定する(Frame指定と Hit指定に振り分ける)
	void SetFx(const std::vector<FxParam>& fxList)
	{
		m_frameFx.clear();
		m_hitFx.clear();
		m_nextFrameFx = 0;
		m_isFxSet = true;

		for (const FxParam& fx : fxList)
		{
			(fx.trigger == FxParam::Trigger::Frame ? m_frameFx : m_hitFx).push_back(fx);
		}

		// フレームの早い順に並べる(Updateで先頭から順に出していく)
		std::stable_sort(m_frameFx.begin(), m_frameFx.end(),
			[](const FxParam& a, const FxParam& b) { return a.frame < b.frame; });
	}

	// ヒット演出を技のデータで指定する(呼ばなければ、従来どおり種類と最終段で決める。ボスなど)
	void SetHitEffect(const HitEffectParam& param)
	{
		m_hitEffect = param;
		m_isHitEffectSet = true;
	}

	void SetAttackPath(const std::string& path) { m_attackPath = path; }

	void SetSEStartFrame(const std::string& attackSEName, float frame, int attackSENum)
	{
		m_attackSEName = attackSEName;
		m_SEStartFrame = frame;
		m_attackSENum = attackSENum;
	}

	// 指定した相手にだけ攻撃する(指定しなければ、敵のリスト全体が対象)
	void SetTarget(const std::shared_ptr<KdGameObject>& target)
	{
		m_wpSpecificTarget = target;
		m_isSpecificTarget = true;
	}

	//-------------------------------------------------------------------------
	// 状態
	//-------------------------------------------------------------------------

	bool IsExpired() const { return m_isExpired; }

	bool IsHitWindowOver() const
	{
		if (!m_hitWindows.empty())
		{
			// 複数ヒット区間モード：最後の区間が終わっていれば true
			const HitWindow& lastWindow = m_hitWindows.back();
			return m_elapsedFrame >= lastWindow.startFrame + lastWindow.hitFrame;
		}

		// 単発モード
		return m_elapsedFrame >= m_hitStartFrame + m_hitFrame;
	}

private:

	// 刀に追従しているエフェクト(Follow)。毎フレーム、刀の位置と向きに合わせる
	struct FollowFx
	{
		std::weak_ptr<KdEffekseerObject> wpEfk;
		FxParam fx;
	};

	// 1フレームに、ヒット時エフェクトを出す敵の数の上限(密集時の負荷対策)
	static constexpr int kMaxHitFxEnemies = 4;

	//-------------------------------------------------------------------------
	// Update の部品
	//-------------------------------------------------------------------------
	void UpdateRadius();
	void UpdateTimers();
	void UpdateSE();
	void UpdateWindowSE();		// 複数ヒット区間モード: 区間ごとにSEを1回ずつ
	void UpdateSingleSE();		// 単発モード: 回数方式
	void PlaySE(const std::string& seName);
	void UpdateFrameFx();
	void UpdateFollowFx();
	void StopFollowFx();
	void UpdateFlurryEffect();

	//-------------------------------------------------------------------------
	// PostUpdate の部品(当たり判定)
	//-------------------------------------------------------------------------
	// いまがヒット判定を出す時間か(複数区間モードでは、区間が切り替わるたびにヒット済み記録をリセットする)
	bool UpdateHitWindow();
	Math::Vector3 GetCurrentBoxSize() const;
	void SphereCheck();
	void BoxCheck();
	void UpdateHitStop();
	// 対象(指定された相手 or 敵のリスト)に当たり判定を行い、当たった相手に OnHit を呼ぶ。1体でも当たれば true
	template<class Info>
	bool HitTargets(Info& info);

	//-------------------------------------------------------------------------
	// ヒット時
	//-------------------------------------------------------------------------
	void OnHit(const std::shared_ptr<KdGameObject>& obj);
	void PlayHitFx(const std::shared_ptr<KdGameObject>& obj, const Math::Vector3& knockBackDir);
	void ApplyHitEffect();

	//-------------------------------------------------------------------------
	// エフェクト
	//-------------------------------------------------------------------------
	// 乱撃：プレイヤーの周りに斬撃を出す
	void PlaySlashEffects();
	// 技ごとのエフェクトを1つ出す(enemyPos … Enemy基準の位置 / dir … 向き)
	void PlayFx(const FxParam& fx, const Math::Vector3& enemyPos, const Math::Vector3& dir);
	void PlaySpriteFx(const FxParam& fx, const Math::Vector3& pos, const Math::Vector3& dir);
	void PlayEffekseerFx(const FxParam& fx, const Math::Vector3& pos);
	void PlayDecalFx(const FxParam& fx, const Math::Vector3& pos);
	// エフェクトの出す位置(基準 + プレイヤーの 右・上・前 へのずらし)
	Math::Vector3 ResolveFxPos(const FxParam& fx, const Math::Vector3& enemyPos) const;
	// 基準の位置から、プレイヤーの 右・上・前 へずらす
	Math::Vector3 OffsetByPlayer(const Math::Vector3& base, const Math::Vector3& offset) const;

	//-------------------------------------------------------------------------
	// メンバ
	//-------------------------------------------------------------------------

	// ヒット時に呼ぶ関数(設定されていなければ何もしない)
	std::function<void()> m_onHit = nullptr;

	// この攻撃インスタンスで既にヒットさせた相手を記録する
	// (同じ振りの間、同じ敵に何度も当たらないようにするため)
	std::unordered_set<KdGameObject*> m_hitObjects;

	// デバッグ情報クラス
	std::unique_ptr<KdDebugWireFrame> m_upDebugWire = nullptr;

	std::weak_ptr<Sword> m_wpSword;
	std::weak_ptr<TPSCamera> m_wpCamera;
	std::weak_ptr<KdSoundInstance> m_wpAttackSE = {};

	// 指定されていればそのターゲットにのみ攻撃する
	std::weak_ptr<KdGameObject> m_wpSpecificTarget;
	bool m_isSpecificTarget = false;

	// 攻撃の種類・当たり判定
	std::string m_attackPath = "";
	AttackType m_type = light;
	ColliderType m_colliderType = box;		// 通常はボックス
	KdCollider::Type m_hitType = KdCollider::TypeDamage;

	// 座標
	Math::Vector3 m_pos = {};				// 刀の先端(Updateで更新)
	Math::Vector3 m_offsetPos = {};
	Math::Vector3 m_playerPos = {};

	// ボックス当たり判定
	Math::Vector3 m_boxSize = {};
	Math::Vector3 m_earlyBoxSize = {};
	bool m_isEarlyBox = false;
	Math::Vector3 m_customBoxOffset = {};
	bool m_isCustomBoxOffset = false;
	Math::Matrix m_mBoxWorld = Math::Matrix::Identity;

	Math::Matrix m_mPlayerWorld = Math::Matrix::Identity;
	float m_angle = 0.0f;

	// 球の当たり判定の半径
	float m_radius = 1.0f;
	// 半径をカスタム設定したかどうか
	bool m_isCustomRadius = true;

	// 攻撃の回数（コンボ数）
	int m_attackCnt = 0;
	// 攻撃の回数（コンボ最大数）
	int m_attackCntMax = 0;
	// 吹き飛ばす攻撃か(SetKnockdownで指定されたときだけ使う)
	bool m_isKnockdown = false;
	bool m_isKnockdownSet = false;

	// ダメージ量
	int m_dmg = 0;

	// ヒット演出(SetHitEffectで指定されたときだけ使う)
	HitEffectParam m_hitEffect;
	bool m_isHitEffectSet = false;

	// 攻撃有効時間
	float m_enableCnt = 0;

	// 攻撃開始からの経過フレーム
	float m_elapsedFrame = 0.0f;
	// 攻撃判定が出現するフレーム
	float m_hitStartFrame = 0.0f;
	// 攻撃判定が出続けるフレーム数
	float m_hitFrame = 0.0f;

	// 複数ヒット区間(設定されていればこちらを優先して使う)
	std::vector<HitWindow> m_hitWindows;
	// 直前のPostUpdateでどの区間にいたか(-1は「区間外」)。区間が切り替わったらm_hitObjectsをリセットするために使う
	int m_lastWindowIndex = -1;
	int m_nextWindowSEIndex = 0;		// 次にSEを鳴らす区間のインデックス
	int m_nextWindowEffectIndex = 0;	// 次に斬撃を出す区間のインデックス

	// ヒットストップフラグ
	bool m_isHitStop = false;
	// ヒットカウントのキャッシュ
	int m_hitCntCache = -1;

	// 有効期限フラグ
	bool m_isExpired = false;

	// SE(単発モード)
	float m_SEStartFrame = 0.0f;
	bool m_isAttackSE = false;
	std::string m_attackSEName = "";
	int m_attackSENum = 0;
	float m_attackSEFrame = 0.0f;

	// 乱撃エフェクト
	SlashEffectParam m_slashEffect;

	// 技ごとのエフェクト
	std::vector<FxParam> m_frameFx;		// フレーム指定(早い順)
	std::vector<FxParam> m_hitFx;		// ヒット時
	std::vector<FollowFx> m_followFx;	// 刀に追従中のもの
	int m_nextFrameFx = 0;				// 次に出すフレーム指定のエフェクト
	int m_hitFxEnemyCount = 0;			// このフレームに、ヒット時エフェクトを出した敵の数
	bool m_isFxSet = false;				// SetFxで技のデータが渡されたか(プレイヤーの技だけ。ボスなどは渡さない)
};
