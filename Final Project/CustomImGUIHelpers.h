#pragma once
#include "Includes.h"

/*

// These are from past projects ive done with imgui
// Some of these functions have been taken/modified from offical forumns, and/or are functions ive made myself.
// Not all functions are used

*/


struct ToggleAnimData
{
	float t; 
	bool lastValue;
};

bool CustomInputText(const char* label, char* buffer, size_t buffer_size) {
	ImGui::PushStyleColor(ImGuiCol_FrameBg, (ImVec4)ImColor(35, 35, 42, 255));
	ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.20f, 0.20f, 0.24f, 1.0f));
	bool input_box = ImGui::InputText(label, buffer, buffer_size);
	ImGui::PopStyleColor(3);
	return input_box;
}

bool CustomButton(const char* label, const ImVec2& sizeWanted = ImVec2(0, 0)) {
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	if (window->SkipItems) return false;

	ImGuiContext& guiContext = *GImGui;
	const ImGuiStyle& style = guiContext.Style;
	const ImGuiID id = window->GetID(label);
	const ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);

	ImVec2 position = window->DC.CursorPos;
	ImVec2 size = ImGui::CalcItemSize(sizeWanted, label_size.x + style.FramePadding.x * 2.0f, label_size.y + style.FramePadding.y * 2.0f);

	const ImRect boundingBox(position, ImVec2(position.x + size.x, position.y + size.y));
	ImGui::ItemSize(size, style.FramePadding.y);
	if (!ImGui::ItemAdd(boundingBox, id)) return false;

	bool hovered;
	bool held;
	bool pressed = ImGui::ButtonBehavior(boundingBox, id, &hovered, &held);

	// Render
	ImU32 background_col = ImGui::GetColorU32(hovered ? (held ? ImVec4(0.25f, 0.25f, 0.30f, 1.0f) : ImVec4(0.20f, 0.20f, 0.25f, 1.0f)) : ImVec4(0.15f, 0.15f, 0.18f, 1.0f));
	window->DrawList->AddRectFilled(boundingBox.Min, boundingBox.Max, background_col, 4.0f);
	window->DrawList->AddRect(boundingBox.Min, boundingBox.Max, (ImU32)(ImColor(40, 40, 50, 255)), 4.0f);

	ImVec2 padding = style.FramePadding;
	ImVec2 text_min = ImVec2(boundingBox.Min.x + padding.x, boundingBox.Min.y + padding.y);
	ImVec2 text_max = ImVec2(boundingBox.Max.x - padding.x, boundingBox.Max.y - padding.y);

	ImGui::RenderTextClipped(text_min, text_max, label, NULL, &label_size, style.ButtonTextAlign, &boundingBox);
	return pressed;
}


bool CustomCheckbox(const char* label, bool* value, bool mem_write = false, bool critical = false) {
	ImGui::PushID(label);
	float height = ImGui::GetFrameHeight() - 2.5f;
	float width = height * 1.75f;
	ImVec2 position = ImGui::GetCursorScreenPos();
	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	ImGui::InvisibleButton(label, ImVec2(width, height));
	bool clicked = ImGui::IsItemClicked();
	if (clicked)
	{
		*value = !*value;
	}

	static std::unordered_map<const char*, ToggleAnimData> animStates;
	ToggleAnimData& anim = animStates[label];
	if (anim.lastValue != *value)
	{
		anim.lastValue = *value;
	}
	float targetT = (*value) ? 1.0f : 0.0f;
	float speed = 8.0f;
	float dt = ImGui::GetIO().DeltaTime;
	anim.t = ImLerp(anim.t, targetT, ImClamp(dt * speed, 0.0f, 1.0f));
	ImU32 bgColorOn = IM_COL32(199, 27, 199, 255);
	ImU32 bgColorOff = IM_COL32(128, 128, 128, 255);
	ImU32 knobColor = IM_COL32(255, 255, 255, 255);
	ImU32 bgColor = ImGui::ColorConvertFloat4ToU32(ImLerp(
		ImGui::ColorConvertU32ToFloat4(bgColorOff),
		ImGui::ColorConvertU32ToFloat4(bgColorOn),
		anim.t));
	float rounding = height * 0.5f;
	draw_list->AddRectFilled(position, ImVec2(position.x + width, position.y + height), bgColor, rounding);
	float knobRadius = (height - 3.5f) * 0.435f;
	float knobX = ImLerp(position.x + knobRadius + 2.0f, position.x + width - knobRadius - 2.0f, anim.t);
	ImVec2 knobCenter(knobX, position.y + height * 0.5f);
	draw_list->AddCircleFilled(knobCenter, knobRadius, knobColor);
	ImGui::SameLine();
	ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 1.0f); 
	ImGui::Text(label);
	ImGui::PopID();
	return clicked;
}

void applyStyle() {

	ImGuiStyle* style = &ImGui::GetStyle();

	style->WindowPadding = ImVec2(8, 8);
	style->WindowRounding = 8.0f;
	style->ChildRounding = 6.0f;
	style->FrameRounding = 4.0f;
	style->PopupRounding = 4.0f;
	style->ScrollbarSize = 6.0f;
	style->ScrollbarRounding = 4.0f;
	style->ItemSpacing = ImVec2(10, 10);
	style->FramePadding = ImVec2(3, 3);
	style->ItemInnerSpacing = ImVec2(1, 1);

	ImVec4 bg = ImVec4(0.06f, 0.05f, 0.07f, 0.95f);      // Dark purple background
	ImVec4 bgSidebar = ImVec4(0.08f, 0.07f, 0.09f, 0.95f); // Slightly lighter sidebar
	ImVec4 bgWidget = ImVec4(0.12f, 0.11f, 0.13f, 1.00f);   // Widget background (slider/toggle)
	ImVec4 accentPink = ImVec4(0.78f, 0.22f, 0.78f, 1.00f); // Bright pink (slider track/knob)
	ImVec4 accentRed = ImVec4(0.85f, 0.20f, 0.30f, 1.00f);  // Red/Orange (toggle color)
	ImVec4 text = ImVec4(1.0f, 1.0f, 1.0f, 1.00f);       // White text
	ImVec4 textDim = ImVec4(0.6f, 0.6f, 0.6f, 1.00f);      // Dim text (category headers)

	style->Colors[ImGuiCol_Text] = text;
	style->Colors[ImGuiCol_TextDisabled] = textDim;
	style->Colors[ImGuiCol_WindowBg] = bg;
	style->Colors[ImGuiCol_ChildBg] = bgSidebar;
	style->Colors[ImGuiCol_PopupBg] = bg;
	style->Colors[ImGuiCol_Border] = ImVec4(0.15f, 0.14f, 0.16f, 1.00f);
	style->Colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

	style->Colors[ImGuiCol_FrameBg] = bgWidget;
	style->Colors[ImGuiCol_FrameBgHovered] = bgWidget;
	style->Colors[ImGuiCol_FrameBgActive] = bgWidget;

	style->Colors[ImGuiCol_TitleBg] = accentPink;
	style->Colors[ImGuiCol_TitleBgActive] = accentPink;
	style->Colors[ImGuiCol_TitleBgCollapsed] = accentPink;
	style->Colors[ImGuiCol_MenuBarBg] = bgSidebar;

	style->Colors[ImGuiCol_CheckMark] = accentRed;

	style->Colors[ImGuiCol_SliderGrab] = accentPink;
	style->Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.9f, 0.3f, 0.9f, 1.0f);
	style->Colors[ImGuiCol_Header] = accentPink; // Active slider track
	style->Colors[ImGuiCol_HeaderHovered] = accentPink;
	style->Colors[ImGuiCol_HeaderActive] = accentPink;

	style->Colors[ImGuiCol_Button] = bgWidget;
	style->Colors[ImGuiCol_ButtonHovered] = ImVec4(0.15f, 0.14f, 0.16f, 1.00f);
	style->Colors[ImGuiCol_ButtonActive] = ImVec4(0.14f, 0.13f, 0.15f, 1.00f);
}
