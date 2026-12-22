#include "Panels.hpp"
#include <GLFW/glfw3.h>

#include <cstdio>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <iostream>
namespace ui {
using Results = std::vector<BenchmarkMetrics>;
void bench(int test) {
    const bool demo = test >= 0;
    static constexpr int seed = 42;
    static int index = 4;
    static Results data;
    static std::future<BenchmarkMetrics> job;
    static std::string status;
    static CashBox snapshot;
    static int view = 0;
    static int end = 0;
    auto next = []() {
        return std::async(std::launch::async, benchmark, sizes[data.size()], seed, snapshot, true);
    };
    const bool changed = snapshot != atmBox.box || end != index;
    if (job.valid() && job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        auto m = job.get();
        if (!changed) {
            data.push_back(m);
            if (int(data.size()) <= end)
                job = next();
        }
    }
    if (changed) {
        data.clear();
        status.clear();
    }
    inventory(I::GetContentRegionAvail().x, false);
    I::Spacing();
    I::Separator();
    I::Spacing();
    I::BeginDisabled(job.valid());
    I::AlignTextToFramePadding();
    I::TextUnformatted("Çekim sayısı");
    I::SameLine();
    I::SetNextItemWidth(120);
    if (I::Combo("##size", &index,
                 "100\0"
                 "1.000\0"
                 "5.000\0"
                 "10.000\0"
                 "50.000\0")) {
        data.clear();
        status.clear();
    }
    I::SameLine();
    if (primary("Testi başlat") || (test == 5 && data.empty())) {
        status.clear();
        data.clear();
        snapshot = atmBox.box;
        view = 0;
        end = index;
        if (demo) {
            for (int i = 0; i <= end; ++i)
                data.push_back(benchmark(sizes[i], seed, snapshot, true));
        } else
            job = next();
    }
    if (!data.empty() && !job.valid()) {
        I::SameLine();
        if (I::Button("CSV Dışa Aktar"))
            status = saved(exportCsv("benchmark.csv", data), "benchmark.csv");
    }
    I::EndDisabled();
    if (!status.empty())
        I::TextWrapped("%s", status.c_str());
    if (job.valid()) {
        I::ProgressBar(float(data.size()) / float(end + 1), {-1, 22}, "Hesaplanıyor...");
        return;
    }
    if (data.empty()) {
        I::TextDisabled("Tutarlar otomatik üretilir (5–1.000 TL). Her denemede aynı stok kullanılır.");
        return;
    }
    auto &last = data.back();
    I::Spacing();
    I::Separator();
    I::Spacing();
    I::SetNextItemWidth(235);
    I::Combo(
        "##view", &view,
        "Sonuç özeti\0Bellek kullanımı\0İşlem sayıları\0Süre grafiği\0Ortalama adet grafiği\0Bellek "
        "grafiği\0Kaçırılan ödemeler\0");
    const int page = demo ? (test <= 6 ? test - 5 : test - 9) : view;
    I::SameLine();
    I::Text("%d / %d çekim ödenebilir", last.dpOK, last.n);
    I::Spacing();
    if (page == 0) {
        I::PushStyleVar(ImGuiStyleVar_CellPadding, {6, I::GetWindowHeight() > 575 ? 10.f : 6.f});
        if (I::BeginTable("summary", 6, ImGuiTableFlags_RowBg)) {
            I::TableSetupColumn("Yöntem", ImGuiTableColumnFlags_WidthFixed, 198);
            for (auto h : {"Ödenebilir", "Ret", "Başarı", "Ort. adet", "Süre (ms)"})
                I::TableSetupColumn(h);
            I::TableHeadersRow();
            auto row = [&](const char *name, SearchMetrics m) {
                I::TableNextColumn();
                I::TextUnformatted(name);
                I::TableNextColumn();
                I::Text("%d", m.ok);
                I::TableNextColumn();
                I::Text("%d", last.n - m.ok - m.limited);
                I::TableNextColumn();
                float ratio = float(m.ok) / float(last.n);
                auto pos = I::GetCursorScreenPos();
                float bar = I::GetContentRegionAvail().x;
                auto draw = I::GetWindowDrawList();
                draw->AddRectFilled(pos, {pos.x + bar, pos.y + 24}, IM_COL32(234, 239, 245, 255), 4);
                if (ratio > 0)
                    draw->AddRectFilled(pos, {pos.x + bar * ratio, pos.y + 24},
                                        m.ok == last.dpOK ? IM_COL32(177, 237, 216, 255)
                                                          : IM_COL32(255, 222, 175, 255),
                                        4);
                char label[20];
                std::snprintf(label, sizeof label, "%%%.2f", 100. * m.ok / last.n);
                draw->AddText({pos.x + 7, pos.y + 3}, I::GetColorU32(ink), label);
                I::Dummy({bar, 24});
                I::TableNextColumn();
                if (m.ok)
                    I::Text("%.2f", m.avg);
                else
                    I::TextDisabled("—");
                I::TableNextColumn();
                I::Text("%.2f", m.us / 1000);
            };
            row("Greedy",
                {last.greedyUs, last.greedyBytes, last.greedyOK, last.optimal, 0, last.avgG, last.gap});
            row("Backtracking", last.back);
            row("Branch and Bound", last.branch);
            row("Dynamic Programming", {last.dpUs, last.dpBytes, last.dpOK, last.dpOK, 0, last.avgD, 0});
            I::EndTable();
        }
        I::PopStyleVar();
        if (last.back.limited || last.branch.limited)
            I::TextColored(amber, "Arama sınırına ulaşanlar   Backtracking %d   Branch and Bound %d",
                           last.back.limited, last.branch.limited);
        if (last.falseReject)
            I::TextColored(amber, "Greedy %d ödenebilir tutar için çözüm bulamadı (%%%.2f).",
                           last.falseReject, last.rejectRate);
    }
    if (page == 1) {
        if (I::BeginTable("quality", 3, ImGuiTableFlags_RowBg)) {
            for (auto h : {"Yöntem", "En az adetle ödeme", "Tepe bellek (B)"})
                I::TableSetupColumn(h);
            I::TableHeadersRow();
            auto row = [](const char *name, int optimal, size_t bytes) {
                I::TableNextColumn();
                I::TextUnformatted(name);
                I::TableNextColumn();
                I::Text("%d", optimal);
                I::TableNextColumn();
                I::Text("%zu", bytes);
            };
            row("Greedy", last.optimal, last.greedyBytes);
            row("Backtracking", last.back.optimal, last.back.bytes);
            row("Branch and Bound", last.branch.optimal, last.branch.bytes);
            row("Dynamic Programming", last.dpOK, last.dpBytes);
            I::EndTable();
        }
        I::Text("Quick Sort   %.2f ms    |    Binary Search   %.2f ms", last.sortUs / 1000,
                last.searchUs / 1000);
    }
    if (page == 2) {
        if (I::BeginTable("work", 4, ImGuiTableFlags_RowBg)) {
            for (auto h : {"Greedy", "Backtracking", "Branch and Bound", "Dynamic Programming"})
                I::TableSetupColumn(h);
            I::TableHeadersRow();
            for (int k : {0, 2, 3, 1}) {
                I::TableNextColumn();
                const auto &w = last.work[k];
                I::Text("%lld %s", w.operations,
                        k == 0   ? (w.operations == 1 ? "denomination" : "denominations")
                        : k == 1 ? (w.operations == 1 ? "check" : "checks")
                                 : (w.operations == 1 ? "node" : "nodes"));
                if (k == 1)
                    I::Text("%lld write%s", w.updates, w.updates == 1 ? "" : "s");
                if (k == 2)
                    I::Text("%lld backtrack%s", w.returns, w.returns == 1 ? "" : "s");
                if (k == 3)
                    I::Text("%lld pruned", w.pruned);
            }
            I::EndTable();
        }
    }
    if (page < 3)
        return;
    auto line = [](const char *name, auto get) {
        double x[5]{}, y[5]{};
        int n = 0;
        for (auto m : data) {
            x[n] = m.n;
            y[n] = double(get(m));
            ++n;
        }
        ImPlot::SetNextMarkerStyle(ImPlotMarker_Circle);
        ImPlot::PlotLine(name, x, y, n);
    };
    auto plot = [](const char *title) {
        if (!ImPlot::BeginPlot(
                title,
                {-1, I::GetContentRegionAvail().y > 260 ? I::GetContentRegionAvail().y - 4 : 260}))
            return false;
        ImPlot::SetupAxes("Kayıt", nullptr, ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
        return true;
    };
    if (page == 3 && plot("Toplam süre (ms)")) {
        line("Greedy", [](auto m) { return m.greedyUs / 1000; });
        line("Backtracking", [](auto m) { return m.back.us / 1000; });
        line("Branch and Bound", [](auto m) { return m.branch.us / 1000; });
        line("Dynamic Programming", [](auto m) { return m.dpUs / 1000; });
        line("Quick Sort", [](auto m) { return m.sortUs / 1000; });
        line("Binary Search", [](auto m) { return m.searchUs / 1000; });
        ImPlot::EndPlot();
    }
    if (page == 4 && plot("Ortak ödemelerde ortalama adet")) {
        line("Greedy", [](auto m) { return m.commonG; });
        line("Dynamic Programming", [](auto m) { return m.commonD; });
        ImPlot::EndPlot();
    }
    if (page == 5 && plot("Tepe bellek (B)")) {
        line("Greedy", [](auto m) { return m.greedyBytes; });
        line("Backtracking", [](auto m) { return m.back.bytes; });
        line("Branch and Bound", [](auto m) { return m.branch.bytes; });
        line("Dynamic Programming", [](auto m) { return m.dpBytes; });
        ImPlot::EndPlot();
    }
    if (page == 6 && plot("Greedy • Kaçırılan ödemeler (%)")) {

        line("Kaçırılan ödemeler", [](auto m) { return m.rejectRate; });
        ImPlot::EndPlot();
    }
}

bool returnVerified = false;
void frame(int test) {
    static bool performance = false;
    if (test >= 0) {
        performance = test == 5 || test == 6 || test >= 11;

        if (test == 0)
            amount = 500;
        if (test == 1 && screen == Screen::Entry)
            withdraw();
        if (test == 2)
            screen = Screen::Entry;
        if (test >= 3)
            screen = performance ? Screen::Entry : Screen::Results;
        if (test == 7) {
            ++revision;
            receipt = atmBox.withdraw(3);
        }
        if (test == 8) {
            AtmEngine sample;
            sample.box = profile(1);
            ++revision;
            receipt = sample.withdraw(60);
        }
    }
    I::SetNextWindowPos({0, 0});
    I::SetNextWindowSize(I::GetIO().DisplaySize);
    I::Begin("##atm", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoResize);
    const bool results = screen == Screen::Results;
    const auto avail = I::GetContentRegionAvail();
    float maxWidth = results ? 1320.f : 1080.f;
    float maxHeight = results ? 706.f : 738.f;
    float width = avail.x > maxWidth ? maxWidth : avail.x;
    float height = avail.y > maxHeight ? maxHeight : avail.y;
    float left = I::GetCursorPosX() + (avail.x - width) * .5f;
    float top = I::GetCursorPosY() + (avail.y - height) * .44f;
    I::SetCursorPos({left, top});
    I::BeginChild("workspace", {width, height}, ImGuiChildFlags_None,
                  ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar);
    if (!results) {
        if (button("Stok ayarları", {150, 40}, white, blue) || test == 2)
            I::OpenPopup("Stok ayarları");
        I::SameLine(0, 16);
        I::AlignTextToFramePadding();
        I::TextUnformatted(profileLabel());
        I::SameLine(width - 212);
        if (button(performance ? "Para çekmeye dön" : "Otomatik çekim testi", {212, 40}, navy, white))
            performance = !performance;
        I::Dummy({0, 2});
    }
    if (performance) {
        visited |= 16;
        I::BeginChild("performance", {-1, -1}, ImGuiChildFlags_AlwaysUseWindowPadding);
        bench(test);
        I::EndChild();
    } else if (!results) {
        visited |= 1;
        entry();
    } else {
        I::BeginChild("receipt", {-1, -1}, ImGuiChildFlags_AlwaysUseWindowPadding);
        receiptPage(test);
        I::EndChild();
    }
    I::SetNextWindowSize({I::GetWindowWidth() > 1060 ? 980.f : I::GetWindowWidth() - 80,
                          I::GetWindowHeight() > 705 ? 610.f : I::GetWindowHeight() - 95});
    I::SetNextWindowPos({I::GetWindowWidth() / 2, I::GetWindowHeight() / 2}, ImGuiCond_Always,
                        {.5f, .5f});
    bool open = true;
    if (I::BeginPopupModal("Stok ayarları", &open, ImGuiWindowFlags_NoResize)) {
        visited |= 2;
        admin(test == 2);
        if (I::IsKeyPressed(ImGuiKey_Escape))
            I::CloseCurrentPopup();
        I::EndPopup();
    }
    I::EndChild();
    if (test == 10)
        returnVerified = !performance && screen == Screen::Results && receipt.amount == 60 &&
                         receipt.actual().count == 3 && receipt.lookup.start == 50;
    I::End();
}
} // namespace ui
int main(int argc, char **argv) {
    bool smoke = argc > 1 && std::string(argv[1]) == "--smoke";
    glfwSetErrorCallback([](int code, const char *msg) { std::cerr << code << " " << msg << '\n'; });
    if (!glfwInit())
        return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    if (smoke)
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    else
        glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);
    auto w = glfwCreateWindow(smoke ? 960 : 1120, smoke ? 600 : 760, "ATM Banknot Optimizasyonu",
                              nullptr, nullptr);
    if (!w) {
        glfwTerminate();
        return 2;
    }
    glfwSetWindowSizeLimits(w, 960, 600, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(w);
    glfwSwapInterval(1);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    static const ImWchar ranges[] = {32, 0x17f, 0x2000, 0x206f, 0x2192, 0x2192, 0};
    for (auto file : {"C:/Windows/Fonts/segoeui.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                      "/System/Library/Fonts/Supplemental/Arial.ttf"})
        if (std::filesystem::exists(file)) {
            io.Fonts->AddFontFromFileTTF(file, 18, nullptr, ranges);
            const char *face = std::filesystem::exists("C:/Windows/Fonts/seguisb.ttf")
                                   ? "C:/Windows/Fonts/seguisb.ttf"
                                   : file;
            ui::large = io.Fonts->AddFontFromFileTTF(face, 56, nullptr, ranges);
            ui::heading = io.Fonts->AddFontFromFileTTF(face, 27, nullptr, ranges);
            ui::bold = io.Fonts->AddFontFromFileTTF(face, 19, nullptr, ranges);
            break;
        }
    ImGui::StyleColorsLight();
    ImPlot::StyleColorsLight();
    auto &st = ImGui::GetStyle();
    st.WindowPadding = {26, 18};
    st.FramePadding = {13, 7};
    st.ItemSpacing = {10, 8};
    st.CellPadding = {6, 4};
    st.ChildRounding = 18;
    st.FrameRounding = 7;
    st.PopupRounding = 8;
    auto c = st.Colors;
    c[ImGuiCol_Text] = ui::ink;
    c[ImGuiCol_TextDisabled] = {.33f, .39f, .49f, 1};
    c[ImGuiCol_WindowBg] = {.957f, .968f, .986f, 1};
    c[ImGuiCol_ChildBg] = {1, 1, 1, 1};
    c[ImGuiCol_FrameBg] = {.89f, .92f, .97f, 1};
    c[ImGuiCol_Button] = {.87f, .91f, .98f, 1};
    c[ImGuiCol_Border] = {.82f, .86f, .92f, 1};
    c[ImGuiCol_TableRowBgAlt] = {.957f, .971f, .989f, 1};
    c[ImGuiCol_TableHeaderBg] = {.95f, .96f, .98f, 1};
    c[ImGuiCol_Header] = {.90f, .93f, .97f, 1};
    bool platform = ImGui_ImplGlfw_InitForOpenGL(w, true);
    bool renderer = platform && ImGui_ImplOpenGL3_Init("#version 130");
    int code = renderer ? 0 : 3;
    for (int f = 0; renderer && !glfwWindowShouldClose(w) && (!smoke || f < 48); ++f) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ui::frame(smoke ? f / 3 : -1);
        ImGui::Render();
        int x, y;
        glfwGetFramebufferSize(w, &x, &y);
        glViewport(0, 0, x, y);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        if (smoke && (glGetError() != GL_NO_ERROR || !ImGui::GetDrawData()->TotalVtxCount))
            code = 4;
        glfwSwapBuffers(w);
    }
    if (smoke) {
        if (!ui::returnVerified || ui::visited != 31 || ui::receipt.remainder != 10 ||
            ui::atmBox.box[5].stock != 48 || ui::atmBox.box[4].stock != 59)
            code = 5;
        std::cout << "Panels mask " << ui::visited << " status " << code << std::endl;
    }

    if (renderer)
        ImGui_ImplOpenGL3_Shutdown();
    if (platform)
        ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    glfwDestroyWindow(w);
    glfwTerminate();
    return code;
}
