#pragma once

class CameraBase : public KdGameObject
{
public:
	CameraBase() {}
	virtual ~CameraBase()	override {}

	void Init()				override;
	void PreDraw()			override;

	void SetTarget(const std::shared_ptr<KdGameObject>& target);

	// 「絶対変更しません！見るだけ！」な書き方
	const std::shared_ptr<KdCamera>& GetCamera() const
	{
		return m_spCamera;
	}

	// 「中身弄るかもね」な書き方
	std::shared_ptr<KdCamera> WorkCamera() const
	{
		return m_spCamera;
	}

	const Math::Matrix GetRotationMatrix()const
	{
		return Math::Matrix::CreateFromYawPitchRoll(
			DirectX::XMConvertToRadians(m_DegAng.y),
			DirectX::XMConvertToRadians(m_DegAng.x),
			DirectX::XMConvertToRadians(m_DegAng.z));
	}

	const Math::Vector3& GetDegAng()const { return m_DegAng; }

	const Math::Matrix GetRotationYMatrix() const
	{
		return Math::Matrix::CreateRotationY(
			DirectX::XMConvertToRadians(m_DegAng.y));
	}

	void RegistHitObject(const std::shared_ptr<KdGameObject>& object)
	{
		m_wpHitObjectList.push_back(object);
	}

	void ClearHitObject()
	{
		m_wpHitObjectList.clear();
	}

protected:
	// カメラ回転用角度
	Math::Vector3								m_DegAng = Math::Vector3::Zero;

	void UpdateRotateByMouse();

	// ムービー中など、マウスを画面中央に固定し続ける
	void LockMouseToCenter();

	// このゲームのウィンドウが、いま一番手前(操作対象)か
	// 別のウィンドウを触っているときは、マウスを固定しないために使う
	static bool IsGameWindowActive();

	static constexpr float kPadCameraSpeed = 3.0f;	// 右スティックを全部倒したときの回転(度/フレーム。60fps基準)
	static constexpr float kPitchLimitDeg = 45.0f;	// 上下の回転の限界(度)

	void UpdateRotateByPad();

	std::shared_ptr<KdCamera>					m_spCamera = nullptr;
	std::weak_ptr<KdGameObject>					m_wpTarget;
	std::vector<std::weak_ptr<KdGameObject>>	m_wpHitObjectList{};

	Math::Matrix								m_mLocalPos = Math::Matrix::Identity;
	Math::Matrix								m_mRotation = Math::Matrix::Identity;

	// カメラ回転用マウス座標の差分
	POINT										m_FixMousePos{};

	// マウスを固定にする
	bool										m_isRoteByMouse = true;
};