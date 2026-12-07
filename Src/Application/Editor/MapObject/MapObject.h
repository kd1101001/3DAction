#pragma once

class MapObject : public KdGameObject
{
public:
	void Init() override;

	// どこまで回転するかを引数で渡す
	// 指定の角度まで回転したらtrueフラグを返す
	bool IsEvent(float rotY, float frame);

	// ファイルパスから読み込む版、仮想関数のオーバーライド
	void SetAsset(const std::string& fileName) override;

	// 既に読み込み済みのモデルデータを直接受け取る版(再ロードなし)
	void SetAsset(const std::shared_ptr<KdModelData>& modelData, const std::string& fileName);

	const std::string& GetFileName() const { return m_fileName; }

	// ---- LOD(遠くで使う軽いモデル) ----
	// 「Xxx.gltf」に対して「Xxx_LOD1.gltf」「Xxx_LOD2.gltf」が同じ場所にあれば自動で読み込む
	// 描画に使うモデルを、カメラとの距離から選ぶ(切り替わりの境目は少し余裕を持たせる)
	std::shared_ptr<KdModelData> GetDrawModel(const Math::Vector3& camPos);
	// 影を描くときに使うモデル(あれば一番軽いもの)
	std::shared_ptr<KdModelData> GetShadowModel() const;

	// モデルを取得
	std::shared_ptr<KdModelData> GetModel() const
	{
		return m_spModel;
	}

	// ImGuizmoでの操作結果をそのまま反映するため、行列を直接書き込む関数
	void SetWorldMatrix(const Math::Matrix& mat) { m_mWorld = mat; }

	// 識別用の名前
	const std::string& GetObjectName() const { return m_objectName; }
	void SetObjectName(const std::string& name) { m_objectName = name; }

	// イベントで回す角度(Y軸・度)。0ならイベントの対象ではない
	float GetMoveRotY() const { return m_moveRotY; }
	void SetMoveRotY(float rotY) { m_moveRotY = rotY; }
	bool IsEventObject() const { return m_moveRotY != 0.0f; }

	// イベントの回転を始める前の状態に戻す(リトライ用)
	void ResetEvent();

	// 何回目のイベントで動くか(0始まり)
	int GetEventId() const { return m_eventId; }
	void SetEventId(int eventId) { m_eventId = eventId; }

	// 当たり判定をするか
	void SetHit(bool isHit);
	bool IsHit()const { return m_isHit; }

	// ---- 壊せるオブジェクト(樽など) ----
	// プレイヤーの攻撃が当たると、煙を出して消える(マップのデータからは消さず、描画と判定だけ止める)
	void OnHit(const Math::Vector3& hitDir, bool isLastCombo, int attackType, int dmg) override;

	bool IsBreakable() const { return m_isBreakable; }
	void SetBreakable(bool isBreakable);

	bool IsBroken() const { return m_isBroken; }
	// 壊れる前の状態に戻す(リトライ用)
	void Restore();

private:
	std::string  m_fileName;
	std::string  m_objectName; // 識別用の名前
	std::shared_ptr<KdModelData> m_spModel = nullptr;

	// LODのモデル(0=LOD1 1=LOD2)。無ければ nullptr
	static constexpr int kLodNum = 2;
	std::shared_ptr<KdModelData> m_spLodModels[kLodNum] = {};
	// この距離(m)より遠ざかると、そのLODに切り替える
	static constexpr float kLodDistance[kLodNum] = { 60.0f, 140.0f };
	// 切り替わりの境目で行き来しないよう、戻るときだけ距離に掛ける余裕
	static constexpr float kLodHysteresis = 0.9f;
	int m_lodLevel = 0;	// 今のLOD(0=元のモデル 1=LOD1 2=LOD2)

	// 当たり判定の登録(SetAsset の共通部分)
	void SetupCollision();

	// 壊せる設定を、当たり判定に反映する(攻撃を受ける形を登録する)
	void ApplyBreakable();
	void Break();

	void LoadLodModels();

	// 回転を始めてからの経過フレーム
	float m_RotFrame = 0.0f;

	bool	m_isRotating = false;	// 回転を開始済みか
	bool	m_isHit = true;		// 当たり判定をするか？

	float        m_moveRotY = 0.0f;
	Math::Matrix m_eventStartWorld = Math::Matrix::Identity;	// 回転を始める前の行列

	int m_eventId = 0;

	bool m_isBreakable = false;	// 攻撃で壊せるか
	bool m_isBroken = false;	// もう壊れているか
	Math::Vector3 m_breakCenterLocal = Math::Vector3::Zero;	// 煙を出す位置(モデルの中心)
};