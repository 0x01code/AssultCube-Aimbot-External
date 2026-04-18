#include <iostream>
#include "memory.h"

struct Vector4
{
	float x, y, z, w;
};

struct Vector3
{
	float x, y, z;
};

struct Vector2
{
	float x, y;
};

bool WorldToScreen(Vector3 position, Vector2& screen, float matrix[16], int windows_width, int windows_height)
{
	//Matrix-vector Product, multiplying world(eye) coordinates by projection matrix = clipCoords
	Vector4 clipCoords;
	clipCoords.x = position.x * matrix[0] + position.y * matrix[4] + position.z * matrix[8] + matrix[12];
	clipCoords.y = position.x * matrix[1] + position.y * matrix[5] + position.z * matrix[9] + matrix[13];
	clipCoords.z = position.x * matrix[2] + position.y * matrix[6] + position.z * matrix[10] + matrix[14];
	clipCoords.w = position.x * matrix[3] + position.y * matrix[7] + position.z * matrix[11] + matrix[15];

	if (clipCoords.w < 0.1f)
		return false;

	//perspective division, dividing by clip.W = Normalized Device Coordinates
	Vector3 NDC;
	NDC.x = clipCoords.x / clipCoords.w;
	NDC.y = clipCoords.y / clipCoords.w;
	NDC.z = clipCoords.z / clipCoords.w;

	//Transform to window coordinates
	screen.x = (windows_width / 2 * NDC.x) + (NDC.x + windows_width / 2);
	screen.y = -(windows_height / 2 * NDC.y) + (NDC.y + windows_height / 2);
	return true;
}

float GetDistance3D(Vector3 src, Vector3 dst)
{
	Vector3 deltaVec = {
		dst.x - src.x,
		dst.y - src.y,
		dst.z - src.z,
	};

	return sqrt(
		deltaVec.x * deltaVec.x + deltaVec.y * deltaVec.y
	);
}

Vector2 CalcAngle(Vector3 src, Vector3 dst)
{
	Vector2 rotate;

	Vector3 deltaVec = {
		dst.x - src.x,
		dst.y - src.y,
		dst.z - src.z,
	};
	float distance = GetDistance3D(src, dst);

	float pitch = atan2(deltaVec.z, distance) * (180 / 3.14159);
	float yaw = atan2(deltaVec.y, deltaVec.x) * (180 / 3.14159);

	if (pitch >= -90 && pitch <= 90)
	{
		rotate.x = yaw + 90;
		rotate.y = pitch;
	}

	return rotate;
}

int main()
{
	std::cout << "AssultCube Aimbot External" << std::endl;

	Memory mem = Memory(L"ac_client.exe", L"ac_client.exe");

	if (mem.moduleBaseAddress == 0 || mem.hProcess == NULL)
		return 0;

	while (true)
	{
		float view_matrix[16];
		ReadProcessMemory(mem.hProcess, (BYTE*)mem.moduleBaseAddress + 0x17DFD0, &view_matrix, sizeof(view_matrix), nullptr);

		uintptr_t entity_list = mem.moduleBaseAddress + 0x18AC04;
		uintptr_t local_player = mem.Read<uintptr_t>(entity_list - 0x4);
		int num_of_player = mem.Read<int>(entity_list + 0x8) - 1;

		float windows_width = mem.Read<int>(mem.moduleBaseAddress + 0x191ED8);
		float windows_height = mem.Read<int>(mem.moduleBaseAddress + 0x191EDC);

		if (GetAsyncKeyState(VK_LBUTTON))
		{
			float closestDitance = 1000000;
			int closesDistanceIndex = -1;

			for (unsigned int i = 0; i < num_of_player; i++)
			{
				uintptr_t player = mem.Read<uintptr_t>((mem.Read<uintptr_t>(entity_list) + 0x4) + 0x4 * i);

				if (player == 0)
				{
					continue;
				}

				if (mem.Read<int>(player + 0xEC) <= 0)
				{
					continue;
				}

				if (mem.Read<int>(player + 0x30C) == mem.Read<int>(local_player + 0x30C))
				{
					continue;
				}

				Vector3 src = {
					mem.Read<float>(local_player + 0x4),
					mem.Read<float>(local_player + 0x8),
					mem.Read<float>(local_player + 0xC)
				};

				Vector3 dst = {
					mem.Read<float>(player + 0x4),
					mem.Read<float>(player + 0x8),
					mem.Read<float>(player + 0xC)
				};

				/* Distance Aimbot */
				/*
				float current_distance = GetDistance3D(src, dst);

				if (current_distance < closestDitance) {
					closestDitance = current_distance;
					closesDistanceIndex = i;
				}
				*/

				/* FOV Aimbot */
				Vector2 top;
				if (!WorldToScreen(dst, top, view_matrix, windows_width, windows_height))
				{
					continue;
				}

				float current_distance = sqrt(pow((windows_width / 2) - top.x, 2) + pow((windows_height / 2) - top.y, 2));

				if (current_distance < closestDitance) {
					closestDitance = current_distance;
					closesDistanceIndex = i;
				}
			}

			if (closesDistanceIndex == -1)
			{
				continue;
			}

			uintptr_t player = mem.Read<uintptr_t>((mem.Read<uintptr_t>(entity_list) + 0x4) + 0x4 * closesDistanceIndex);

			if (player == 0)
			{
				continue;
			}

			if (mem.Read<int>(player + 0xEC) <= 0)
			{
				continue;
			}

			if (mem.Read<int>(player + 0x30C) == mem.Read<int>(local_player + 0x30C))
			{
				continue;
			}

			Vector3 src = {
				mem.Read<float>(local_player + 0x4),
				mem.Read<float>(local_player + 0x8),
				mem.Read<float>(local_player + 0xC)
			};

			Vector3 dst = {
				mem.Read<float>(player + 0x4),
				mem.Read<float>(player + 0x8),
				mem.Read<float>(player + 0xC)
			};

			float fov = 100.0f; // FOV Aimbot

			if (closestDitance < fov)
			{
				Vector2 angle = CalcAngle(src, dst);
				mem.Write(local_player + 0x34, angle.x); // yaw <>

				// target lock
				mem.Write(local_player + 0x38, angle.y);
			}
		}

	}

	return 0;
}