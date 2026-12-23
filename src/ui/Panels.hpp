#pragma once
#include "Banknotes.hpp"
#include "algorithms/SortSearch.hpp"
#include "engine/BenchmarkRunner.hpp"
#include <cmath>
#include <filesystem>
#include <future>
#include <imgui.h>
#include <implot.h>
#include <string>

namespace ui {
using namespace atm;
namespace I = ImGui;
inline AtmEngine atmBox;
inline ImFont *heading = nullptr, *bold = nullptr, *large = nullptr;
inline const ImVec4 ink{.07f, .13f, .21f, 1}, blue{.06f, .27f, .58f, 1}, mint{.02f, .43f, .34f, 1},
    amber{.72f, .26f, .08f, 1}, white{1, 1, 1, 1}, aqua{.25f, .92f, .73f, 1}, muted{.70f, .81f, .90f, 1},
    navy{.036f, .104f, .195f, 1}, key{.105f, .205f, .32f, 1};

inline int amount = 0;
enum class Screen { Entry, Results };
inline Screen screen = Screen::Entry;
inline int visited = 0;

inline Withdrawal receipt;
inline std::string error;

inline int activeProfile = 0;
inline const char *profiles =
    "Standart TL\0Yalnızca 50 ve 20 TL\0Sınırlı stok\0Son banknotlar\0Yalnızca 5, 10 ve 20 TL\0"
    "Deneme: 1, 4, 6 ve 9\0Deneme: 4, 6 ve 9\0Azalan kasa\0";
inline bool customized = false;
inline void inventory(float w, bool dark) {
    constexpr float gap = 6;
    const float item = std::floor((w - 5 * gap) / 6);
    const auto origin = I::GetCursorScreenPos();
    auto draw = I::GetWindowDrawList();
    for (size_t i = 0; i < atmBox.box.size(); ++i) {
        const auto d = atmBox.box[atmBox.box.size() - 1 - i];
        const auto c = palette(d.value);
        float x = origin.x + float(i) * (item + gap);
        auto bg = d.stock ? c.paper : IM_COL32(218, 224, 232, 255);
        auto fg = d.stock ? c.print : IM_COL32(88, 99, 112, 255);
        draw->AddRectFilled({x, origin.y}, {x + item, origin.y + 26}, bg, 6);
        auto label = std::to_string(d.value) + " TL";
        auto count = std::to_string(d.stock) + " adet";
        auto center = [&](const std::string &t, float offset, ImU32 color) {
            draw->AddText({x + (item - I::CalcTextSize(t.c_str()).x) * .5f, origin.y + offset}, color,
                          t.c_str());
        };
        center(label, 4, fg);
        center(count, 30, I::GetColorU32(d.stock ? (dark ? white : ink) : (dark ? muted : amber)));
    }
    I::Dummy({w, 50});
}
inline const char *profileLabel() {
    if (customized)
        return "Özel stok";
    const char *label = profiles;
    for (int i = 0; i < activeProfile; ++i) {
        while (*label)
            ++label;
        ++label;
    }
    return label;
}
inline void title(const char *s) {
    I::PushFont(heading);
    I::TextUnformatted(s);
    I::PopFont();
}
inline void field(const char *s, int &x) {
    I::SetNextItemWidth(152);
    I::InputInt(s, &x);
}
inline std::string money(long long x) {
    auto s = std::to_string(x);
    for (int i = int(s.size()) - 3; i > 0; i -= 3)
        s.insert(size_t(i), 1, '.');
    return s + " TL";
}
inline bool button(const char *name, ImVec2 size, ImVec4 bg, ImVec4 fg, ImFont *font = nullptr) {
    I::PushFont(font ? font : bold);
    I::PushStyleColor(ImGuiCol_Text, fg);
    I::PushStyleColor(ImGuiCol_Button, bg);
    I::PushStyleColor(ImGuiCol_ButtonHovered,
                      ImVec4(bg.x * .86f + .10f, bg.y * .86f + .10f, bg.z * .86f + .10f, 1));
    I::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(bg.x * .85f, bg.y * .85f, bg.z * .85f, 1));
    bool hit = I::Button(name, size);
    I::PopStyleColor(4);
    I::PopFont();
    return hit;
}
inline bool primary(const char *name) { return button(name, {0, 38}, blue, white); }
// İki ekranda da kupürler aynı sırada ve aynı renklerde gösterilir.
inline void banknotes(const CashBox &box, float maxHeight, int minColumns = 1) {
    CashBox shown;
    for (auto d : box)
        if (d.stock)
            shown.push_back(d);
    if (shown.empty())
        return;
    quickSort(shown, [](auto a, auto b) { return a.value > b.value; });
    float available = I::GetContentRegionAvail().x;
    constexpr float gap = 9;
    int columns = int((available + gap) / (64 + gap));
    if (columns < 1)
        columns = 1;
    const int slots = int(shown.size()) > minColumns ? int(shown.size()) : minColumns;
    if (columns > slots)
        columns = slots;
    float width = (available - gap * float(columns - 1)) / float(columns);
    if (width > 128)
        width = 128;
    float h = width * .62f;
    if (h > maxHeight)
        h = maxHeight;
    if (maxHeight > h)
        I::SetCursorPosY(I::GetCursorPosY() + (maxHeight - h) / 2);
    int j = 0;
    for (auto d : shown) {
        if (j++ % columns)
            I::SameLine(0, gap);
        drawNote(d.value, d.stock, width, h, heading, bold);
    }
}

inline unsigned revision = 0;
inline void clearEntry() {
    amount = 0;
    error.clear();
    screen = Screen::Entry;
}
inline void withdraw() {
    if (amount <= 0 || screen != Screen::Entry || !error.empty())
        return;

    ++revision;
    receipt = atmBox.withdraw(amount);
    screen = Screen::Results;
}

inline void chips(const std::vector<int> &values, int focus = 0, int left = 0, int right = 6,
                  bool final = false) {
    auto draw = I::GetWindowDrawList();
    float w = (I::GetContentRegionAvail().x - 25) / 6;
    if (w > 56)
        w = 56;
    for (int i = 0; i < int(values.size()); ++i) {
        if (i)
            I::SameLine(0, 5);
        auto p = I::GetCursorScreenPos();
        auto label = std::to_string(values[i]);
        bool hit = values[i] == focus, faded = i < left || i >= right;
        ImU32 bg = hit     ? I::GetColorU32(final ? mint : blue)
                   : faded ? IM_COL32(243, 245, 248, 255)
                           : IM_COL32(220, 233, 247, 255);
        draw->AddRectFilled(p, {p.x + w, p.y + 24}, bg, 5);
        draw->AddText({p.x + (w - I::CalcTextSize(label.c_str()).x) / 2, p.y + 3},
                      hit     ? I::GetColorU32(white)
                      : faded ? IM_COL32(159, 171, 187, 255)
                              : I::GetColorU32(ink),
                      label.c_str());
        I::Dummy({w, 24});
    }
    if (values.empty())
        I::TextDisabled("—");
}
inline void lookupView(const Lookup &l) {
    if (!I::BeginTable("paths", 2, ImGuiTableFlags_BordersInnerV))
        return;
    I::TableNextColumn();
    I::PushFont(bold);
    I::TextUnformatted("Quick Sort");
    I::PopFont();
    I::SameLine();
    I::TextDisabled("%zu comparison%s  ·  %zu swap%s", l.comparisons, l.comparisons == 1 ? "" : "s",
                    l.swaps, l.swaps == 1 ? "" : "s");
    auto line = [](const char *label) {
        I::TextDisabled("%s", label);
        I::SameLine(0, 64 - I::CalcTextSize(label).x);
    };
    line("Input");
    chips(l.input);
    line("Output");
    chips(l.sorted);
    I::TableNextColumn();
    I::PushFont(bold);
    I::TextUnformatted("Binary Search");
    I::PopFont();
    I::SameLine();
    I::TextDisabled("%zu probe%s", l.probes.size(), l.probes.size() == 1 ? "" : "s");
    I::SameLine();
    I::TextColored(mint, "→  %s", l.start ? money(l.start).c_str() : "Yok");
    int left = 0, right = int(l.sorted.size()), step = 0;
    for (int v : l.probes) {
        auto mid = left + (right - left) / 2;
        line(("Step " + std::to_string(++step)).c_str());
        chips(l.sorted, v, left, right, v == l.start);
        if (v > receipt.amount)
            left = mid + 1;
        else
            right = mid;
    }
    if (l.probes.empty())
        I::TextDisabled("Stok boş");
    I::EndTable();
}
inline void counters(int k, const Work &w) {
    if (k == Withdrawal::Greedy)
        I::TextDisabled("%lld denomination%s", w.operations, w.operations == 1 ? "" : "s");
    if (k == Withdrawal::Back)
        I::TextDisabled("%lld node%s · %lld backtrack%s", w.operations, w.operations == 1 ? "" : "s",
                        w.returns, w.returns == 1 ? "" : "s");
    if (k == Withdrawal::Branch)
        I::TextDisabled("%lld node%s · %lld pruned", w.operations, w.operations == 1 ? "" : "s",
                        w.pruned);
    if (k == Withdrawal::Minimum)
        I::TextDisabled("%lld check%s · %lld write%s", w.operations, w.operations == 1 ? "" : "s",
                        w.updates, w.updates == 1 ? "" : "s");
}
inline void comparison() {
    const auto &d = receipt.actual();
    if (!I::BeginTable("comparison", 5, ImGuiTableFlags_RowBg))
        return;
    auto fixed = [](const char *label, float width) {
        I::TableSetupColumn(label, ImGuiTableColumnFlags_WidthFixed, width);
    };
    const bool roomy = I::GetWindowHeight() > 630;
    fixed("Yöntem", roomy ? 235 : 208);
    I::TableSetupColumn("Banknotlar (TL)", ImGuiTableColumnFlags_WidthStretch);
    fixed("Sonuç", 158);
    fixed("Süre (µs)", 82);
    fixed("Bellek (B)", 86);
    I::TableHeadersRow();
    constexpr const char *labels[] = {"Greedy", "Dynamic Programming", "Backtracking",
                                      "Branch and Bound"};
    for (int k : {0, 2, 3, 1}) {
        const auto &r = receipt.results[k];
        I::TableNextRow(0, roomy ? 85 : 64);
        auto cell = [roomy]() {
            I::TableNextColumn();
            I::SetCursorPosY(I::GetCursorPosY() + (roomy ? 25 : 16));
        };
        I::TableNextColumn();
        if (roomy)
            I::SetCursorPosY(I::GetCursorPosY() + 11);
        I::PushFont(bold);
        I::TextUnformatted(labels[k]);
        I::PopFont();
        counters(k, r.work);
        I::TableNextColumn();
        if (r.ok)
            banknotes(r.notes, roomy ? 68 : 52);
        else if (k == 0 && !receipt.attempted.empty()) {
            I::TextColored(amber, "Kalan %s", money(receipt.remainder).c_str());
            banknotes(receipt.attempted, 44);
        } else
            I::TextDisabled("—");
        cell();
        if (r.ok)
            I::TextColored(r.count == d.count ? mint : ink, "%d adet", r.count);
        else
            I::TextColored(amber, "%s", r.limited ? "Sınır aşıldı" : "Çözüm bulunamadı");
        cell();
        I::Text("%.2f", r.us);
        cell();
        I::Text("%zu", r.bytes);
    }
    I::EndTable();
    I::Spacing();
    if (roomy)
        I::Dummy({0, 12});
    I::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, roomy ? 8.f : 4.f));
    lookupView(receipt.lookup);
    I::PopStyleVar();
}
inline void receiptPage(int) {
    static unsigned seen = 0;
    if (seen != revision) {
        seen = revision;
        I::SetScrollY(0);
    }
    I::PushFont(heading);
    I::TextUnformatted(money(receipt.amount).c_str());
    I::PopFont();
    I::SameLine();
    const bool ok = receipt.actual().ok;
    I::PushFont(bold);
    I::TextColored(ok ? mint : amber, "%s", ok ? "Ödendi" : "Para çekilemedi");
    I::PopFont();
    I::SameLine(I::GetWindowWidth() - 178);
    if (primary("Yeni çekim") ||
        (!I::GetIO().WantTextInput && I::IsKeyPressed(ImGuiKey_Escape, false))) {
        clearEntry();
        return;
    }
    visited |= ok ? 4 : 8;
    if (I::GetWindowHeight() > 630)
        I::Dummy({0, 8});
    I::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(6, 4));
    comparison();
    I::PopStyleVar();
}
inline void entry() {
    const bool keyboard = !I::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup);
    auto digit = [](int n) {
        if (amount * 10 + n > 100000) {
            error = "En fazla 100.000 TL girebilirsiniz.";
            return;
        }
        amount = amount * 10 + n;
        error.clear();
    };
    auto backspace = []() {
        amount /= 10;
        error.clear();
    };
    if (keyboard) {
        for (int i = 0; i < 10; ++i)
            if (I::IsKeyPressed(ImGuiKey(ImGuiKey_0 + i), false) ||
                I::IsKeyPressed(ImGuiKey(ImGuiKey_Keypad0 + i), false))
                digit(i);
        if (I::IsKeyPressed(ImGuiKey_Backspace))
            backspace();
        if (I::IsKeyPressed(ImGuiKey_Escape))
            clearEntry();
    }
    const auto avail = I::GetContentRegionAvail();
    const float width = avail.x > 1080 ? 1080 : avail.x;
    const float height = avail.y - 1;
    const float pad = height < 520 ? 22.f : 34.f;
    const float gap = 12;
    const float left = std::floor(width * .54f);
    const float x = I::GetCursorPosX() + (avail.x - width) / 2;
    const float y = I::GetCursorPosY();
    I::SetCursorPos({x, y});
    I::PushStyleVar(ImGuiStyleVar_WindowPadding, {pad, pad});
    I::PushStyleVar(ImGuiStyleVar_ItemSpacing, {gap, gap});
    I::PushStyleVar(ImGuiStyleVar_FrameRounding, 12);
    I::PushStyleVar(ImGuiStyleVar_ChildRounding, 20);
    I::PushStyleColor(ImGuiCol_ChildBg, navy);
    I::BeginChild("amount", {left, height}, ImGuiChildFlags_AlwaysUseWindowPadding);
    I::PopStyleColor();
    const float area = I::GetContentRegionAvail().x;
    I::PushFont(bold);
    I::TextColored(muted, "%s", "Çekilecek tutar");
    I::PopFont();
    I::PushFont(large);
    I::TextColored(white, "%s", money(amount).c_str());
    I::PopFont();
    const auto line = I::GetCursorScreenPos();
    I::GetWindowDrawList()->AddLine(line, {line.x + area, line.y}, IM_COL32(63, 90, 121, 255), 1.5f);
    I::Dummy({0, 2});
    I::PushFont(bold);
    I::TextColored(muted, "Hızlı seçim");
    I::PopFont();
    float rowHeight = (height - 2 * pad - 282) / 4;
    int i = 0;
    static constexpr int presets[][8] = {{50, 60, 100, 200, 385, 500, 1000, 2000},
                                         {60, 80, 110, 130, 150, 160, 180, 210},
                                         {30, 60, 65, 85, 160, 260, 560, 885},
                                         {20, 40, 50, 60, 70, 80, 90, 100},
                                         {15, 35, 60, 85, 100, 200, 385, 705},
                                         {8, 12, 17, 21, 26, 30, 50, 100},
                                         {8, 10, 12, 14, 16, 22, 50, 100},
                                         {1000, 1010, 800, 500, 300, 60, 40, 30}};
    const auto &choices = presets[activeProfile];
    for (int v : choices) {
        if (i++ % 2)
            I::SameLine();
        if (button(money(v).c_str(), {(area - gap) / 2, rowHeight}, amount == v ? aqua : key,
                   amount == v ? navy : white, heading)) {
            amount = v;
            error.clear();
        }
    }
    I::Spacing();
    if (!error.empty())
        I::TextColored(ImVec4(1, .74f, .49f, 1), "%s", error.c_str());
    else {
        inventory(area, true);
    }
    I::EndChild();
    I::SetCursorPos({x + left + 18, y});
    I::BeginChild("keypad", {width - left - 18, height}, ImGuiChildFlags_AlwaysUseWindowPadding);
    float kw = (I::GetContentRegionAvail().x - 2 * gap) / 3;
    float kh = std::floor((height - 2 * pad - 5 * gap) / 5);
    ImVec4 tile{.927f, .944f, .964f, 1};
    for (int k = 0; k < 12; ++k) {
        if (k % 3)
            I::SameLine();
        int v = (k + 1) % 11;
        if (k == 9) {
            if (button("Temizle", {kw, kh}, tile, blue))
                clearEntry();
        } else if (k == 11) {
            if (button("Sil", {kw, kh}, tile, blue))
                backspace();
        } else if (button(std::to_string(v).c_str(), {kw, kh}, tile, ink, heading))
            digit(v);
    }
    I::Dummy({0, 0});
    I::BeginDisabled(amount == 0 || !error.empty());
    if (button("Para çek   →", {-1, kh}, mint, white, heading) ||
        (keyboard &&
         (I::IsKeyPressed(ImGuiKey_Enter, false) || I::IsKeyPressed(ImGuiKey_KeypadEnter, false))))
        withdraw();
    I::EndDisabled();
    I::EndChild();
    I::PopStyleVar(4);
}
inline void admin(bool demo) {
    static CashBox draft, baseline;
    static int profileId = 0;
    static bool changed = false;
    if (I::IsWindowAppearing() || baseline != atmBox.box) {
        profileId = activeProfile;
        draft = baseline = atmBox.box;

        changed = false;
    }
    if (demo) {
        draft = baseline;
        changed = true;
    }
    long long total = 0;
    for (auto d : draft)
        if (d.value > 0 && d.value <= 100000 && d.stock >= 0 && d.stock <= 100)
            total += 1LL * d.stock * d.value;
    title("Toplam nakit");
    I::SameLine();
    I::TextColored(mint, "    %s", money(total).c_str());
    I::Spacing();
    I::SetNextItemWidth(300);
    if (I::Combo("Profil", &profileId, profiles)) {
        draft = profile(profileId);
        changed = true;
    }
    I::SameLine();
    if (I::Button("Profili geri yükle")) {
        draft = profile(profileId);
        changed = true;
    }
    I::Spacing();
    if (I::BeginTable("stock", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        I::TableSetupColumn("Kupür", ImGuiTableColumnFlags_WidthFixed, 110);
        I::TableSetupColumn("Stok", ImGuiTableColumnFlags_WidthFixed, 160);
        I::TableSetupColumn("Doluluk", ImGuiTableColumnFlags_WidthStretch);
        I::TableSetupColumn("Tutar", ImGuiTableColumnFlags_WidthFixed, 160);
        I::TableSetupColumn("İşlem", ImGuiTableColumnFlags_WidthFixed, 174);
        I::TableHeadersRow();
        for (int i = 0; i < int(draft.size()); ++i) {
            I::PushID(i);
            auto &d = draft[i];
            I::TableNextColumn();
            auto pos = I::GetCursorScreenPos();
            auto colors = palette(d.value);
            I::GetWindowDrawList()->AddRectFilled(pos, {pos.x + 8, pos.y + 30}, colors.paper, 3);
            I::SetCursorPosX(I::GetCursorPosX() + 17);
            I::AlignTextToFramePadding();
            I::Text("%d TL", d.value);
            I::TableNextColumn();
            I::SetNextItemWidth(150);
            changed |= I::InputInt("##stock", &d.stock);
            I::TableNextColumn();
            I::PushStyleColor(ImGuiCol_PlotHistogram, d.stock < 10 ? amber : mint);
            I::ProgressBar(float(d.stock) / 100.f, {-1, 25}, "");
            I::PopStyleColor();
            I::TableNextColumn();
            I::TextUnformatted(money(1LL * d.value * d.stock).c_str());
            I::TableNextColumn();
            if (I::Button("Doldur")) {
                d.stock = 100;
                changed = true;
            }
            I::SameLine();
            if (I::Button("Sıfırla")) {
                d.stock = 0;
                changed = true;
            }
            I::PopID();
        }
        I::EndTable();
    }
    I::TextDisabled("%s", "En fazla 100 adet");
    bool ok = valid(draft, 1);
    for (auto d : draft)
        if (d.stock > 100 || d.value > 100000)
            ok = false;
    if (!ok)
        I::TextColored(amber, "Stok 0–100 arasında olmalı.");

    I::Spacing();
    I::BeginDisabled(!ok || !changed);
    if (primary("Kaydet") || demo) {
        customized = draft != profile(profileId);
        activeProfile = profileId;
        atmBox.box = baseline = draft;

        changed = false;
        I::CloseCurrentPopup();
    }
    I::EndDisabled();
    I::SameLine();
    if (I::Button("Vazgeç"))
        I::CloseCurrentPopup();
}
inline std::string saved(bool ok, const char *file) {
    return ok ? "Kaydedildi • " + std::filesystem::absolute(file).string() : "CSV yazılamadı";
}
} // namespace ui
