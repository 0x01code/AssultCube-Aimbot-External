#include <iostream>
#include <cstdio>
#include <Windows.h>

#include "memory.h"
#include "math.h"
#include "overlay.h"
#include "visualization.h"
#include "imgui/imgui.h"

static Vector3 ReadPos(Memory& mem, uintptr_t player)
{
	return {
		mem.Read<float>(player + 0x4),
		mem.Read<float>(player + 0x8),
		mem.Read<float>(player + 0xC),
	};
}

static int FindClosestTarget(Memory& mem, uintptr_t entity_list, uintptr_t local_player,
                             int count, float viewmx[16], int ww, int wh)
{
	float best = 1e9f;
	int bestIdx = -1;

	int localTeam = mem.Read<int>(local_player + 0x30C);

	for (int i = 0; i < count; ++i)
	{
		uintptr_t player = mem.Read<uintptr_t>((mem.Read<uintptr_t>(entity_list) + 0x4) + 0x4 * i);
		if (!player) continue;
		if (mem.Read<int>(player + 0xEC) <= 0) continue;
		if (mem.Read<int>(player + 0x30C) == localTeam) continue;

		Vector3 dst = ReadPos(mem, player);

		Vector2 s;
		if (!WorldToScreen(dst, s, viewmx, ww, wh)) continue;

		float dxp = ww / 2.0f - s.x;
		float dyp = wh / 2.0f - s.y;
		float d = std::sqrt(dxp * dxp + dyp * dyp);
		if (d < best) { best = d; bestIdx = i; }
	}
	return bestIdx;
}

int main()
{
	std::cout << "AssultCube Aimbot External (overlay mode)" << std::endl;
	std::cout << "  LBUTTON = aim snap   |   END = exit" << std::endl;

	Memory mem = Memory(L"ac_client.exe", L"ac_client.exe");
	if (mem.moduleBaseAddress == 0 || mem.hProcess == NULL)
	{
		std::cout << "Failed to attach to ac_client.exe" << std::endl;
		return 0;
	}

	SetProcessDPIAware();

	if (!Overlay_Init())
	{
		std::cout << "Overlay init failed" << std::endl;
		return 0;
	}

	HWND ac = FindWindowByProcessId((DWORD)mem.processID);
	std::cout << "AC HWND: " << ac << std::endl;

	while (true)
	{
		if (!Overlay_PumpMessages()) break;
		if (GetAsyncKeyState(VK_END) & 1) break;

		if (!IsWindow(ac))
			ac = FindWindowByProcessId((DWORD)mem.processID);
		Overlay_TrackGameWindow(ac);

		float view_matrix[16];
		ReadProcessMemory(mem.hProcess, (BYTE*)mem.moduleBaseAddress + 0x17DFD0,
		                  &view_matrix, sizeof(view_matrix), nullptr);

		uintptr_t entity_list  = mem.moduleBaseAddress + 0x18AC04;
		uintptr_t local_player = mem.Read<uintptr_t>(entity_list - 0x4);
		int num_of_player      = mem.Read<int>(entity_list + 0x8) - 1;

		int ww = mem.Read<int>(mem.moduleBaseAddress + 0x191ED8);
		int wh = mem.Read<int>(mem.moduleBaseAddress + 0x191EDC);

		bool haveTarget = false;
		Vector3 src{}, dst{};

		if (local_player && num_of_player > 0 && ww > 0 && wh > 0)
		{
			src = ReadPos(mem, local_player);

			int idx = FindClosestTarget(mem, entity_list, local_player,
			                            num_of_player, view_matrix, ww, wh);
			if (idx >= 0)
			{
				uintptr_t p = mem.Read<uintptr_t>((mem.Read<uintptr_t>(entity_list) + 0x4) + 0x4 * idx);
				if (p && mem.Read<int>(p + 0xEC) > 0)
				{
					dst = ReadPos(mem, p);
					haveTarget = true;
				}
			}

			if (haveTarget && (GetAsyncKeyState(VK_LBUTTON) & 0x8000))
			{
				Vector2 angle = CalcAngle(src, dst);
				mem.Write(local_player + 0x34, angle.x);
				mem.Write(local_player + 0x38, angle.y);
			}
		}

		if (Overlay_BeginFrame())
		{
			ImDrawList* dl = ImGui::GetBackgroundDrawList();
			char hud[256];
			std::snprintf(hud, sizeof(hud),
				"ACOverlay  hwnd=%p  res=%dx%d  players=%d  target=%s  END=exit",
				(void*)ac, ww, wh, num_of_player, haveTarget ? "YES" : "no");
			dl->AddText(ImVec2(11, 11), IM_COL32(1, 1, 1, 220), hud);
			dl->AddText(ImVec2(10, 10), IM_COL32(255, 255, 0, 255), hud);

			dl->AddRect(ImVec2(4, 4), ImVec2(420, 28),
				IM_COL32(255, 255, 0, 160), 2.0f, 0, 1.5f);

			if (haveTarget)
				DrawTriangleVisualization(src, dst, view_matrix, ww, wh);

			Overlay_EndFrame();
		}
	}

	Overlay_Shutdown();
	return 0;
}
