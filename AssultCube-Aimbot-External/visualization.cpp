#include "visualization.h"

#include <cmath>
#include <cstdio>

#include "imgui/imgui.h"

static inline void DrawTextShadowed(ImDrawList* dl, ImVec2 pos, ImU32 color, const char* text)
{
	dl->AddText(ImVec2(pos.x + 1.0f, pos.y + 1.0f), IM_COL32(1, 1, 1, 220), text);
	dl->AddText(pos, color, text);
}

void DrawTriangleVisualization(const Vector3& src, const Vector3& dst, float matrix[16], int w, int h)
{
	Vector3 ref = { dst.x, dst.y, src.z };

	Vector2 p2{}, p3{};
	bool v2 = WorldToScreen(dst, p2, matrix, w, h);
	bool v3 = WorldToScreen(ref, p3, matrix, w, h);

	ImVec2 disp = ImGui::GetIO().DisplaySize;
	float sx = disp.x / (float)w;
	float sy = disp.y / (float)h;
	p2.x *= sx; p2.y *= sy;
	p3.x *= sx; p3.y *= sy;

	Vector2 p1 = { disp.x * 0.5f, disp.y * 0.5f };
	bool v1 = true;

	float dx = dst.x - src.x;
	float dy = dst.y - src.y;
	float dz = dst.z - src.z;
	float horiz = std::sqrt(dx * dx + dy * dy);
	float hyp   = std::sqrt(horiz * horiz + dz * dz);
	float pitch = std::atan2(dz, horiz) * (180.0f / 3.14159f);
	float yaw   = std::atan2(dy, dx)    * (180.0f / 3.14159f);

	ImDrawList* dl = ImGui::GetBackgroundDrawList();

	const ImU32 colLeg = IM_COL32(80, 200, 255, 230);
	const ImU32 colDZ  = IM_COL32(120, 255, 120, 230);
	const ImU32 colHyp = IM_COL32(255, 90, 90, 240);
	const ImU32 colTxt = IM_COL32(255, 255, 255, 255);

	auto sp1 = ImVec2(p1.x, p1.y);
	auto sp2 = ImVec2(p2.x, p2.y);
	auto sp3 = ImVec2(p3.x, p3.y);

	if (v1 && v3) dl->AddLine(sp1, sp3, colLeg, 2.0f);
	if (v3 && v2) dl->AddLine(sp3, sp2, colDZ,  2.0f);
	if (v1 && v2) dl->AddLine(sp1, sp2, colHyp, 2.5f);

	char buf[160];

	float legPx = 0.0f;
	if (v1 && v3)
	{
		float lx = sp1.x - sp3.x, ly = sp1.y - sp3.y;
		legPx = std::sqrt(lx * lx + ly * ly);
	}
	if (v1 && v3 && legPx > 6.0f)
	{
		std::snprintf(buf, sizeof(buf), "horiz = sqrt(dX^2 + dY^2) = %.2f", horiz);
		DrawTextShadowed(dl, ImVec2((sp1.x + sp3.x) * 0.5f, (sp1.y + sp3.y) * 0.5f + 6.0f), colLeg, buf);
	}
	if (v3 && v2)
	{
		std::snprintf(buf, sizeof(buf), "dZ = dst.z - src.z = %.2f", dz);
		DrawTextShadowed(dl, ImVec2(sp3.x + 8.0f, (sp3.y + sp2.y) * 0.5f), colDZ, buf);
	}
	if (v1 && v2)
	{
		std::snprintf(buf, sizeof(buf), "hyp = sqrt(horiz^2 + dZ^2) = %.2f", hyp);
		DrawTextShadowed(dl, ImVec2((sp1.x + sp2.x) * 0.5f + 10.0f, (sp1.y + sp2.y) * 0.5f - 16.0f), colHyp, buf);
	}

	if (v1)
	{
		std::snprintf(buf, sizeof(buf), "pitch = atan2(dZ, horiz) = %.1f deg", pitch);
		DrawTextShadowed(dl, ImVec2(sp1.x + 12.0f, sp1.y - 34.0f), colTxt, buf);
		std::snprintf(buf, sizeof(buf), "yaw   = atan2(dY, dX)    = %.1f deg", yaw);
		DrawTextShadowed(dl, ImVec2(sp1.x + 12.0f, sp1.y - 18.0f), colTxt, buf);
	}

	if (v1) dl->AddCircle      (sp1, 6.0f, IM_COL32(255, 255, 255, 255), 0, 1.5f);
	if (v2) dl->AddCircleFilled(sp2, 4.0f, IM_COL32(255, 90, 90, 255));
	if (v3) dl->AddCircle      (sp3, 4.0f, IM_COL32(120, 255, 120, 255), 0, 1.5f);
}
