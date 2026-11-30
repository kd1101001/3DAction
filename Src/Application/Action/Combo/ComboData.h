#pragma once

#include "../Attack/Attack.h"

// ===========================================================================
// コンボのデータ
//
//   Attacks … 技1つ分のデータ(アニメーション・判定・ダメージなど)
//   Nodes   … 技のつながり(「このノードで弱/強を押したら、次はこのノード」)
//
// 技のデータとつながりを分けているので、同じ技を別の経路から使える。
// (例: 乱撃は同じ技を3回、弱の1撃目は2つの分岐で共通)
// ===========================================================================

// 論理入力(キーやコントローラーの種類に依存しない)
enum class ComboInput
{
	Weak,		// 弱
	Strong,		// 強
	Special,	// 必殺
	Count
};

// 攻撃中の移動1区間(JSONの "Move"。配列で複数区間を指定できる)
struct MoveSegment
{
	float		distance = 0.0f;			// 総移動量(負なら後ろへ)
	std::string	ease = "Linear";
	float		startFrame = 0.0f;
	float		endFrame = 0.0f;
	// 技が始まった時点の正面から、左右へずらす角度(度)。0なら正面
	float		angle = 0.0f;
};

// 技の間だけカメラを固定する設定(JSONの "Camera")
//   技が始まると Pos へ GoTime 秒で移動して止まり、技が終わると通常の位置へ BackTime 秒で戻る
struct CameraFixData
{
	Math::Vector3	pos = Math::Vector3::Zero;
	// pos の意味
	//   World  … ワールド座標
	//   Player … 技が始まった時点のプレイヤーからの相対(右・上・前)
	//   Camera … 技が始まった時点のカメラ位置からの移動量(ワールドの軸。Yを1にすると1上がる)
	enum class Space { World, Player, Camera };
	Space			space = Space::World;

	// 注視点
	//   指定なし … プレイヤーを見続ける
	//   isKeepLook … 向きを変えず、そのまま平行に動く(プレイヤーを追わない)
	//   isLookAt   … ワールド座標の lookAt を見る
	bool			isKeepLook = false;
	// isKeepLook のとき、向きを下げる角度(度)。正で下向き、負で上向き
	float			pitch = 0.0f;
	bool			isLookAt = false;
	Math::Vector3	lookAt = Math::Vector3::Zero;
	float			lookHeight = 1.0f;		// プレイヤーを見るときの足元からの高さ

	float			goTime = 0.3f;			// 固定位置へ移る時間(秒)
	float			backTime = 0.5f;		// 元へ戻る時間(秒)

	// 周回(Orbit): 前の技のカメラ固定を引き継ぎ、プレイヤーの周りをまわりながら距離を変える
	bool  isOrbit = false;
	float orbitDegrees = 180.0f;	// 回る角度(度)。符号で回る向きが変わる
	float orbitRadius = 6.0f;		// 周回の終わりでの、プレイヤーからの水平距離
	float orbitHeight = 2.5f;		// 周回の終わりでの、足元からの高さ
	float orbitEndFrame = 0.0f;		// この経過フレームで周回を止める
	bool isFixedLook = false;   // 開始時のプレイヤー位置を見たまま、追わない
	bool isEnemyFade = true;	// 技の間、カメラの前の敵を透けさせるか
};

// 技1つ分のデータ(JSONの "Attacks" の1要素)
struct AttackData
{
	std::string					id = "";
	std::string					anim = "";					// アニメーション名
	Attack::AttackType			type = Attack::light;		// 敵の反応(浮かせる、など)を決める種類

	// 吹き飛ばす攻撃か(敵の OnHit の _isLastCombo に渡される)
	bool						isKnockdown = false;

	float						startFrame = 0.0f;			// アニメーションの開始フレーム
	float						blendTime = 5.0f;
	float						animSpeed = 1.0f;

	// Attack(判定)が消えるまでのフレーム数
	float						enableCnt = 0.0f;
	// 先行入力を受け付け始めるフレーム
	float						inputStart = 0.0f;
	// 先行入力の受付が終わるフレーム(負なら、アニメーションの終了まで)
	float						inputEnd = -1.0f;
	// 次の技へ移れるフレーム(負なら、アニメーションの終了まで待つ)
	float						cancelableFrame = -1.0f;
	// 次へ移る前に、判定が出終わるのを待つか(打ち上げ・乱撃は待たない)
	bool						isWaitHitEnd = true;

	// 判定。hitWindows が空なら hitStartFrame / hitFrame の1区間だけ
	float						hitStartFrame = 0.0f;
	float						hitFrame = 0.0f;
	std::vector<Attack::HitWindow> hitWindows;

	int							damage = 0;
	float						knockBackSpeed = 0.2f;
	Math::Vector3				boxSize = Math::Vector3::Zero;
	Math::Vector3				earlyBoxSize = {};
	bool						isEarlyBox = false;

	// 攻撃中の移動(複数区間を指定できる。空なら動かない)
	std::vector<MoveSegment>	moves;

	// 技の間だけカメラを固定する(isCamera が false なら、通常のカメラのまま)
	bool						isCamera = false;
	CameraFixData				camera;

	// ヒット演出(ヒットストップ・ブラー・色収差・揺れ)。
	// isHitEffect が false なら指定なし(Attack側の従来の既定値を使う)
	bool						isHitEffect = false;
	Attack::HitEffectParam		hit;

	// SE
	std::string					seName = "";
	float						seStartFrame = 0.0f;
	int							seNum = 0;

	// 斬撃エフェクト(乱撃用。任意)
	bool						isSlashEffect = false;
	Attack::SlashEffectParam	slash;

	// 剣の軌跡の色(JSONの "Trail")。a は不透明度。指定が無ければ既定(白→青)
	Math::Color					trailTip = Math::Color(1.0f, 1.0f, 1.0f, 1.0f);
	Math::Color					trailBase = Math::Color(0.25f, 0.6f, 1.0f, 0.35f);

	// 技ごとのエフェクト(JSONの "Fx"。配列で複数指定できる)
	std::vector<Attack::FxParam>	fx;

	bool  isFollowEase = false;	// この技の間、カメラが遅れて追従する
	float followMaxGap = 0.0f;	// 遅れてよい最大の距離(0以下なら既定値)
	bool isAimAssist = true;	// 攻撃の開始時に、近くの敵のほうへ向きを直すか
};

// 技のつながりの1か所(JSONの "Nodes" の1要素)
struct ComboNode
{
	ComboNode()
	{
		for (int _i = 0; _i < (int)ComboInput::Count; ++_i)
		{
			next[_i] = -1;
		}
	}

	std::string					id = "";
	const AttackData* pAttack = nullptr;			// このノードで出す技(Startはnullptr)
	int							next[(int)ComboInput::Count];	// 入力ごとの次のノード(-1=なし)
	int							autoNext = -1;				// 入力なしで進む次のノード(-1=なし)
};

class ComboData
{
public:
	ComboData() {}
	// ノードが技のアドレスを持つので、コピーは禁止
	ComboData(const ComboData&) = delete;
	ComboData& operator=(const ComboData&) = delete;

	// JSON全体(Attacks と Nodes)を読み込む。失敗したら false(理由は出力ウィンドウに出る)
	// 失敗したときは中身が壊れているので、新しいComboDataで読み込んで、成功したら差し替えること
	bool Load(const nlohmann::json& json);

	// 技のパラメータだけを読み直す。つながりは変えないので、コンボ中でも安全(調整ウィンドウ用)
	void ReloadAttacks(const nlohmann::json& json);

	const AttackData* FindAttack(const std::string& id) const;
	const ComboNode* GetNode(int index) const;

	// Start ノードの添字
	static constexpr int kStartNode = 0;

private:
	std::unordered_map<std::string, AttackData> m_attacks;
	std::vector<ComboNode> m_nodes;
};
