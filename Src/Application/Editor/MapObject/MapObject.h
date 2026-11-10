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
		if (!m_spModel) return nullptr;

		return m_spModel;
	}

	// ImGuizmoでの操作結果をそのまま反映するため、行列を直接書き込む関数
	void SetWorldMatrix(const Math::Matrix& mat) { m_mWorld = mat; }

	// 識別四用の名前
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

	void LoadLodModels();

	bool m_isSelected = false; // エディタ上での選択状態

	// どこまで回転するか？（Y軸）
	float m_finishRotY = 0.0f;
	// 開始時の角度
	float m_startRotY = 0.0f;
	// 回転の割合
	float m_progress = 0.0f;
	// 回転まで何フレームか？
	float m_RotFrame = 0.0f;

	float m_baseTrans[3] = {};
	float m_baseRot[3] = {};
	float m_baseScale[3] = { 1.0f, 1.0f, 1.0f };
	bool  m_isRotating = false;   // 回転を開始済みか

	float        m_moveRotY = 0.0f;
	Math::Matrix m_eventStartWorld = Math::Matrix::Identity;	// 回転を始める前の行列

	int m_eventId = 0;
};