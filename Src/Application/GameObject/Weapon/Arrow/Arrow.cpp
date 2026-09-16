#include "Arrow.h"

#include "../../../main.h"

Arrow::Arrow()
{

}

Arrow::~Arrow()
{

}

void Arrow::Init()
{
	m_isExpired = false;
}

void Arrow::Update()
{
	float dt = Application::Instance().GetDeltaTime() * 60;
	
	m_pos += m_move * dt;
	m_move.y -= kGravity * dt;

	if (m_pos.y < 0)
	{
		m_isExpired = true;

		if (!m_wpEffect.expired())
		{
			m_wpEffect.lock()->StopEffect();
		}
	}

	Math::Vector3 dir = m_move;
	dir.Normalize();

	float horizontalLen = sqrt(dir.x * dir.x + dir.z * dir.z);

	float yaw = atan2f(dir.x, dir.z);
	float pitch = -atan2f(dir.y, horizontalLen);

	Math::Matrix mRot = Math::Matrix::CreateFromYawPitchRoll(yaw, pitch, 0.0f);

	m_mWorld = Math::Matrix::CreateScale(1.5f) * mRot * Math::Matrix::CreateTranslation(m_pos);

	// エフェクトの行列
	if (!m_wpEffect.expired())
	{
		Math::Matrix mRotate = Math::Matrix::CreateRotationX(DirectX::XMConvertToRadians(270)) * mRot;
		Math::Matrix mTrans = Math::Matrix::CreateTranslation(m_pos);
		Math::Matrix mWorld = mRotate * mTrans;

		m_wpEffect.lock()->SetWorldMatrix(mWorld);
	}
}

void Arrow::Shot(const Math::Vector3& startPos, const Math::Vector3& targetPos)
{
	m_pos = startPos;

	Math::Vector3 diff = targetPos - startPos;

	// 水平距離
	float distXZ = sqrtf(diff.x * diff.x + diff.z * diff.z);

	// 水平方向の単位ベクトル(ゼロ距離対策込み)
	Math::Vector3 dirXZ = (distXZ > 0.0001f)
		? Math::Vector3(diff.x / distXZ, 0.0f, diff.z / distXZ)
		: Math::Vector3(0.0f, 0.0f, 1.0f);

	const float g = kGravity;
	const float s = kSpeed;
	const float h = diff.y;
	const float s2 = s * s;

	// 初速sで、水平距離distXZ・高低差hの目標に命中する打ち上げ角度を逆算
	// tanθ = (s^2 ± √(s^4 - g(g*distXZ^2 + 2*h*s^2))) / (g*distXZ)
	float discriminant = s2 * s2 - g * (g * distXZ * distXZ + 2.0f * h * s2);

	float tanTheta;
	if (distXZ < 0.0001f)
	{
		// ほぼ真上/真下 → ほぼ垂直に近い角度で妥協
		tanTheta = 10.0f;
	}
	else if (discriminant < 0.0f)
	{
		// この初速では届かない距離 → 最大到達角(判別式=0のとき)で妥協
		tanTheta = s2 / (g * distXZ);
	}
	else
	{
		// +側(高い方の弧)を採用。遠いほど滞空時間が伸びて弧が大きく見える
		tanTheta = (s2 + sqrtf(discriminant)) / (g * distXZ);
	}

	float theta = atanf(tanTheta);

	float speedXZ = s * cosf(theta);
	float speedY = s * sinf(theta);

	m_move.x = dirXZ.x * speedXZ;
	m_move.z = dirXZ.z * speedXZ;
	m_move.y = speedY;
}

void Arrow::SetEffect(bool isEffect)
{
	if (!isEffect) return;

	m_wpEffect = KdEffekseerManager::GetInstance().Play
	(
		"Attack/Arrow/Fire.efkefc",
		m_pos,
		1.0f,
		1.0f,
		true
	);
}