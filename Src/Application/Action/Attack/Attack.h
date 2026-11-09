#pragma once

class Sword;
class TPSCamera;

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

		Kind			kind = Kind::Sprite;
		std::string		name = "";		// Sprite … SpriteEffectData.json の名前 / Effekseer … efkefcのパス / Decal … テクスチャ名
		Trigger			trigger = Trigger::Hit;
		float			frame = 0.0f;	// Frame のとき(実時間に変換済み)
		std::vector<int> hits;			// Hit のとき、何発目で出すか(1始まり。-1は最後の1発。空なら毎回)
		Anchor			anchor = Anchor::Enemy;
		Math::Vector3	offset = Math::Vector3::Zero;	// 基準からのずらし(プレイヤーの 右・上・前)
		float			scale = 1.0f;	// Effekseer と Decal の大きさ(Spriteはプリセット側で決まる)
		float yaw = 0.0f;
		enum class RotationMode { Preset, Fixed, Range };

		RotationMode rotationMode = RotationMode::Preset;	// Preset … 指定なし(プリセットの値)
		float rotation = 0.0f;			// Fixed … 角度 / Range … 最小
		float rotationMax = 0.0f;		// Range … 最大
		std::vector<std::string> names;	// 空でなければ、出すたびにランダムで1つ選ぶ(nameより優先)

		// Effekseer を刀に追従させる(Anchor が Tip / Root のとき。向きは常に根本→先端)
		bool  isFollow = false;
		float stopFrame = -1.0f;	// Follow のとき、この経過フレーム(実時間に変換済み)で止める。負なら攻撃が終わるまで
		Math::Vector3 axis = Math::Vector3::Up;	// Follow のとき、刃に沿わせたいエフェクト側の軸(ローカル)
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

	void SetType(const AttackType _type) { m_type = _type; }
	AttackType GetType()const { return m_type; }

	Attack() {}
	~Attack() { StopFollowFx(); }

	void Init();
	void Update();
	void PostUpdate();
	void DrawDebug();

	void SetPlayerPos(const Math::Vector3& _playerPos)
	{
		m_playerPos = _playerPos;
	}

	void SetMatrix(const Math::Matrix& mWorld, float angle)
	{
		m_mPlayerWorld = mWorld;
		m_angle = angle;
	}

	void SetSword(const std::shared_ptr<Sword>& _sword)
	{
		m_wpSword = _sword;
	}

	void SetCamera(const std::shared_ptr<TPSCamera>& _camera)
	{
		m_wpCamera = _camera;
	}

	void SetColliderType(ColliderType _type)
	{
		m_colliderType = _type;
	}

	// 攻撃回数（コンボ数）の設定
	void SetAttackCnt(int _attackCnt, int _attackCntMax, int dmg)
	{
		m_attackCnt = _attackCnt;
		m_attackCntMax = _attackCntMax;
		m_dmg = dmg;
		m_isHitStop = false;
	}

	// 吹き飛ばす攻撃(最終段)かを直接指定する(コンボデータ用)
	// 指定しない場合は従来どおり m_attackCnt >= m_attackCntMax で判断する(ボスなど)
	void SetKnockdown(bool _isKnockdown)
	{
		m_isKnockdown = _isKnockdown;
		m_isKnockdownSet = true;
	}

	bool IsKnockdown() const
	{
		return m_isKnockdownSet ? m_isKnockdown : (m_attackCnt >= m_attackCntMax);
	}

	void SetBoxSize(const Math::Vector3& boxSize)
	{
		m_boxSize = boxSize;
	}

	void SetSwordPos(const Math::Vector3& _swordPos)
	{
		m_pos = _swordPos;
	}

	void SetEnableCnt(const int _cnt)
	{
		m_enableCnt = _cnt;
	}

	// 攻撃判定が出現するフレーム（アタック開始からの経過フレーム）
	void SetHitStartFrame(const float _frame)
	{
		m_hitStartFrame = _frame;
	}

	// 攻撃判定が出続けるフレーム数
	void SetHitFrame(const float _frame)
	{
		m_hitFrame = _frame;
	}

	// 複数のヒット区間を設定する(乱撃など、1回の再生で何度もヒットさせたい攻撃用)
	// これを設定した場合、SetHitStartFrame/SetHitFrameより優先される
	void SetHitWindows(const std::vector<HitWindow>& windows)
	{
		m_hitWindows = windows;
	}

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

	void SetAttackPath(const std::string& path)
	{
		m_attackPath = path;
	}

	void SetSEStartFrame(const std::string& attackSEName, float frame, int attackSENum)
	{
		m_attackSEName = attackSEName;
		m_SEStartFrame = frame;
		m_attackSENum = attackSENum;
	}

	void SetRadius(float _radius)
	{
		m_radius = _radius;
		m_isCustomRadius = true;
	}

	// ボックスの中心位置のオフセットを直接指定する(指定すると、Forwardに基づく自動計算を使わない)
	// 中心は「SetMatrixの行列の位置 + オフセット」になる。行列の平行移動が0なら、ワールド座標の中心になる
	void SetBoxOffset(const Math::Vector3& _offset) { m_customBoxOffset = _offset; m_isCustomBoxOffset = true; }

	void SetEarlyBoxSize(const Math::Vector3& size) { m_earlyBoxSize = size; m_isEarlyBox = true; }

	void SetTarget(const std::shared_ptr<KdGameObject>& target)
	{
		m_wpSpecificTarget = target;
		m_isSpecificTarget = true;
	}

	void SetHitType(const KdCollider::Type hitType)
	{
		m_hitType = hitType;
	}

	bool IsExpired()const { return m_isExpired; }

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

	void SphereCheck();
	void BoxCheck();
	void OnHit(const std::shared_ptr<KdGameObject>& obj);
	// 乱撃：プレイヤーの周りに斬撃を出す
	void PlaySlashEffects();
	// 技ごとのエフェクトを1つ出す(enemyPos … Enemy基準の位置 / dir … 向き)
	void PlayFx(const FxParam& fx, const Math::Vector3& enemyPos, const Math::Vector3& dir);

	// ヒット時に呼ぶ関数(設定されていなければ何もしない)
	std::function<void()> m_onHit = nullptr;

	// この攻撃インスタンスで既にヒットさせた相手を記録する
	// (同じ振りの間、同じ敵に何度も当たらないようにするため)
	std::unordered_set<KdGameObject*> m_hitObjects;

	// 当たり判定クラス
	std::unique_ptr<KdCollider> m_pCollider = nullptr;

	// デバッグ情報クラス
	std::unique_ptr<KdDebugWireFrame> m_pDebugWire = nullptr;

	std::weak_ptr<Sword> m_wpSword;
	std::weak_ptr<TPSCamera> m_wpCamera;
	std::weak_ptr<KdSoundInstance> m_wpAttackSE = {};

	std::weak_ptr<KdEffekseerObject> m_wpSpecialEffect;
	std::weak_ptr<KdEffekseerObject> m_wpHeavyAttackGroundEffect;

	// 指定されていればそのターゲットにのみ攻撃する
	std::weak_ptr<KdGameObject> m_wpSpecificTarget;

	// エフェクトのパス
	std::string m_effectPath = "";
	std::string m_attackPath = "";

	// 座標
	Math::Vector3 m_pos = {};
	Math::Vector3 m_offsetPos = {};

	// プレイヤーの座標
	Math::Vector3 m_playerPos = {};

	// ボックス当たり判定のサイズ
	Math::Vector3 m_boxSize = {};
	Math::Vector3 m_earlyBoxSize = {};
	bool m_isEarlyBox = false;

	Math::Matrix m_mBoxWorld = Math::Matrix::Identity;
	Math::Matrix m_mPlayerWorld = Math::Matrix::Identity;
	float m_angle = 0.0f;

	// 攻撃タイプ
	AttackType m_type = light;

	// 通常はボックス
	ColliderType m_colliderType = box;

	KdCollider::Type m_hitType = KdCollider::TypeDamage;

	// 半径の設定
	float m_radius = 1.0f;

	// 攻撃の回数（コンボ数）
	int m_attackCnt = 0;
	// 攻撃の回数（コンボ最大数）
	int m_attackCntMax = 0;
	// 吹き飛ばす攻撃か(SetKnockdownで指定されたときだけ使う)
	bool m_isKnockdown = false;
	bool m_isKnockdownSet = false;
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
	int m_nextWindowSEIndex = 0;   // 次にSEを鳴らす区間のインデックス

	float m_effectAngleY = 0.0f;

	// ヒットストップフラグ
	bool m_isHitStop = false;
	// ヒットカウントのキャッシュ
	int m_hitCntCache = -1;

	// エフェクトが出ているか
	bool m_isEffect = false;

	// 有効期限フラグ
	bool m_isExpired = false;

	float m_SEStartFrame = 0.0f;
	bool m_isAttackSE = false;
	std::string m_attackSEName = "";

	int m_attackSENum = 0;
	float m_attackSEFrame = 0.0f;

	// 特定のターゲットにのみ攻撃するかどうか
	bool m_isSpecificTarget = false;

	// 半径をカスタム設定したかどうか
	bool m_isCustomRadius = true;

	Math::Vector3 m_customBoxOffset = {};
	bool m_isCustomBoxOffset = false;

	// ダメージ量
	int m_dmg = 0;

	// 乱撃エフェクト
	SlashEffectParam m_slashEffect;
	int m_nextWindowEffectIndex = 0;   // 次に斬撃を出す区間のインデックス

	// 技ごとのエフェクト
	std::vector<FxParam> m_frameFx;		// フレーム指定(早い順)

	// 刀に追従しているエフェクト(Follow)。毎フレーム、刀の位置と向きに合わせる
	struct FollowFx
	{
		std::weak_ptr<KdEffekseerObject> wpEfk;
		FxParam fx;
	};
	std::vector<FollowFx> m_followFx;
	void UpdateFollowFx();
	void StopFollowFx();
	std::vector<FxParam> m_hitFx;		// ヒット時
	int m_nextFrameFx = 0;				// 次に出すフレーム指定のエフェクト
	int m_hitFxEnemyCount = 0;			// このフレームに、ヒット時エフェクトを出した敵の数
	bool m_isFxSet = false;				// SetFxで技のデータが渡されたか(プレイヤーの技だけ。ボスなどは渡さない)
	// 1フレームに、ヒット時エフェクトを出す敵の数の上限(密集時の負荷対策)
	static constexpr int kMaxHitFxEnemies = 4;
};
