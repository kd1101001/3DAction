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