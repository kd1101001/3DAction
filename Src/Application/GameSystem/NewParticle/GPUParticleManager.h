#pragma once

// パーティクルの構造体
struct GpuParticle
{
	Math::Vector3	Pos;			// 座標
	float			Life;			// 寿命
	Math::Vector3	Velocity;		// 速度
	float			Gravity;		// 重力
	Math::Vector3	Color;			// 色
	float			Size;			// サイズ（半径）
	UINT			TextureIndex;	// 画像インデックス
	float			_pad[3];		// 16byte合わせ用
};

class GPUParticleManager
{

};