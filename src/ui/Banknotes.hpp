#pragma once
#include <cmath>
#include <imgui.h>
#include <string>

namespace ui {
struct NoteColors {
    ImU32 paper, print;
};
inline NoteColors palette(int value) {
    switch (value) {
    case 200:
    case 9:
        return {IM_COL32(223, 203, 255, 255), IM_COL32(81, 41, 137, 255)};
    case 100:
    case 6:
        return {IM_COL32(176, 222, 255, 255), IM_COL32(12, 66, 127, 255)};
    case 50:
    case 4:
        return {IM_COL32(255, 215, 157, 255), IM_COL32(133, 61, 9, 255)};
    case 20:
        return {IM_COL32(164, 237, 202, 255), IM_COL32(9, 88, 66, 255)};
    case 10:
        return {IM_COL32(255, 187, 192, 255), IM_COL32(136, 32, 54, 255)};
    case 5:
    case 1:
        return {IM_COL32(232, 207, 186, 255), IM_COL32(107, 62, 35, 255)};
    default:
        return {IM_COL32(208, 222, 236, 255), IM_COL32(36, 64, 97, 255)};
    }
}

// Vektör çizimi. Tekrarlanan kupürlerde sayı rozeti her ölçekte okunur kalır.
inline void drawNote(int value, int units, float width, float height, ImFont *face, ImFont *small) {
    namespace I = ImGui;
    const auto colors = palette(value);
    const auto origin = I::GetCursorScreenPos();
    auto draw = I::GetWindowDrawList();
    auto at = [&](float x, float y) {
        return ImVec2(std::round(origin.x + x), std::round(origin.y + y));
    };
    I::Dummy({width, height});
    float w = width - 6, h = height - 9;
    if (units > 1) {
        draw->AddRectFilled(at(4, 4), at(w + 4, h + 4), colors.print, 6);
        draw->AddRect(at(4, 4), at(w + 4, h + 4), colors.paper, 6);
    }
    draw->AddRectFilled(at(0, 0), at(w, h), colors.paper, 6);
    draw->AddRect(at(4, 4), at(w - 4, h - 4), colors.print & 0x55ffffffu, 4);
    draw->AddRectFilled(at(8, 0), at(12, h), colors.print & 0x44ffffffu);
    auto label = std::to_string(value);
    float fontSize = h * .62f;
    if (fontSize > 32)
        fontSize = 32;
    auto size = face->CalcTextSizeA(fontSize, 10000, 0, label.c_str());
    if (size.x > w - 34)
        fontSize *= (w - 34) / size.x;
    size = face->CalcTextSizeA(fontSize, 10000, 0, label.c_str());
    draw->AddText(face, fontSize, at((w - size.x) / 2 - 1, (h - size.y) / 2 - 2), colors.print,
                  label.c_str());
    if (width >= 98)
        draw->AddText(small, 13, at(w - 21, 4), colors.print, "TL");
    auto qty = "×" + std::to_string(units);
    float qSize = 17;
    auto q = small->CalcTextSizeA(qSize, 10000, 0, qty.c_str());
    draw->AddRectFilled(at(width - q.x - 12, height - 20), at(width, height), colors.print, 6);
    draw->AddText(small, qSize, at(width - q.x - 6, height - 19), IM_COL32_WHITE, qty.c_str());
}
} // namespace ui