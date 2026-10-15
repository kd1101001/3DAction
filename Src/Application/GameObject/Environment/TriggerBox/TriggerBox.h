#pragma once

// 回転しないボックス(AABB)の範囲に、対象が入ったかを調べる範囲オブジェクト
class TriggerBox : public KdGameObject
{
public:
	void Init() override {}
	void DrawDebug() override;

	// center: 中心(ワールド座標)  extents: 各軸の「半分」の大きさ
	void SetBox(const Math::Vector3& center, const Math::Vector3& extents);

	// 対象のコライダーがボックスに触れているか
	bool IsHit(const std::shared_ptr<KdGameObject>& spTarget) const;

private:
	DirectX::BoundingBox m_box = {};
};