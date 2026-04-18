#pragma once
#include <cmath>

struct Vector4 { float x, y, z, w; };
struct Vector3 { float x, y, z; };
struct Vector2 { float x, y; };

inline bool WorldToScreen(Vector3 position, Vector2& screen, float matrix[16], int windows_width, int windows_height)
{
	Vector4 clipCoords;
	clipCoords.x = position.x * matrix[0] + position.y * matrix[4] + position.z * matrix[8]  + matrix[12];
	clipCoords.y = position.x * matrix[1] + position.y * matrix[5] + position.z * matrix[9]  + matrix[13];
	clipCoords.z = position.x * matrix[2] + position.y * matrix[6] + position.z * matrix[10] + matrix[14];
	clipCoords.w = position.x * matrix[3] + position.y * matrix[7] + position.z * matrix[11] + matrix[15];

	if (clipCoords.w < 0.1f)
		return false;

	Vector3 NDC;
	NDC.x = clipCoords.x / clipCoords.w;
	NDC.y = clipCoords.y / clipCoords.w;
	NDC.z = clipCoords.z / clipCoords.w;

	screen.x = (windows_width  / 2 * NDC.x) + (NDC.x + windows_width  / 2);
	screen.y = -(windows_height / 2 * NDC.y) + (NDC.y + windows_height / 2);
	return true;
}

inline float GetDistance3D(Vector3 src, Vector3 dst)
{
	Vector3 d = { dst.x - src.x, dst.y - src.y, dst.z - src.z };
	return std::sqrt(d.x * d.x + d.y * d.y);
}

inline Vector2 CalcAngle(Vector3 src, Vector3 dst)
{
	Vector2 rotate{};
	Vector3 d = { dst.x - src.x, dst.y - src.y, dst.z - src.z };
	float distance = GetDistance3D(src, dst);

	float pitch = std::atan2(d.z, distance) * (180.0f / 3.14159f);
	float yaw   = std::atan2(d.y, d.x)      * (180.0f / 3.14159f);

	if (pitch >= -90.0f && pitch <= 90.0f)
	{
		rotate.x = yaw + 90.0f;
		rotate.y = pitch;
	}
	return rotate;
}
