#pragma once
#include <Windows.h>

bool Overlay_Init();
void Overlay_Shutdown();
void Overlay_TrackGameWindow(HWND game);
bool Overlay_BeginFrame();
void Overlay_EndFrame();
bool Overlay_PumpMessages();

HWND FindWindowByProcessId(DWORD pid);
