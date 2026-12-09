//======================================================================================================================
// NightWin.h - moldura COMPACTA das janelas flutuantes (Buffs, Troca do inimigo, Dano), no mesmo visual do
// menu principal (main.h): fundo escuro/claro arredondado, faixa de titulo em degrade, botao X redondo.
//
// Uso:   if (NightWin::Begin("##id", "TITULO", &showWindow, cor0, cor1, posPadrao, alfa)) { ...conteudo... }
//        NightWin::End();          <- SEMPRE, mesmo se Begin devolveu false (igual ImGui::Begin/End)
//
// O fundo e desenhado DEPOIS do conteudo, num canal de baixo (ChannelsSplit), porque com AlwaysAutoResize o
// tamanho final so e conhecido no fim. Arrastar em qualquer area vazia move a janela (padrao do ImGui).
// O tema (claro/escuro) segue o do menu principal: MainMenu::Draw copia StyleVars.menu_dark para NightWin::dark.
//======================================================================================================================
#pragma once
#include <imgui.h>
#include <imgui_internal.h>   // ShadeVertsLinearColorGradientKeepAlpha
#include <algorithm>
#include <cstdio>

namespace NightWin {

inline bool dark = true;

struct Pal {
    ImU32 bg, border, text, sub, row;
};
static inline Pal P() {
    if (dark) return {IM_COL32(22, 22, 44, 255), IM_COL32(78, 80, 140, 200), IM_COL32(255, 255, 255, 255),
                      IM_COL32(170, 175, 210, 255), IM_COL32(255, 255, 255, 14)};
    return {IM_COL32(240, 242, 252, 255), IM_COL32(170, 176, 220, 220), IM_COL32(30, 30, 62, 255),
            IM_COL32(92, 96, 132, 255), IM_COL32(40, 40, 90, 16)};
}
static inline ImU32 MulA(ImU32 c, float a) {
    const int al = (int) (((c >> IM_COL32_A_SHIFT) & 0xFF) * a);
    return (c & ~IM_COL32_A_MASK) | ((ImU32) std::clamp(al, 0, 255) << IM_COL32_A_SHIFT);
}

// Estilo dos paineis (Settings > Panel style; salvo em StyleVars.hud_style):
//   compact = "chips": sem titulo nem X, fonte menor, so icones/numeros (padrao: menos coisa cobrindo a luta)
//   detailed = janela com faixa de titulo, X e textos completos
inline bool compact = true;

// estado da janela aberta agora (Begin/End nao se aninham)
struct Frame {
    ImU32 c0 = 0, c1 = 0;
    float alpha = 1.f, headerH = 0.f;
    int styleVars = 0, styleCols = 0;
    bool split = false;
    bool *open = nullptr;
    const char *id = nullptr;
};
inline Frame cur;

static inline bool Begin(const char *id, const char *title, bool *open, ImU32 c0, ImU32 c1, ImVec2 defPos,
                         float alpha) {
    cur = Frame{};
    cur.c0 = c0;
    cur.c1 = c1;
    cur.alpha = std::clamp(alpha, .3f, 1.f);
    cur.open = open;
    cur.id = id;
    const Pal p = P();
    const float fs = ImGui::GetFontSize() * (compact ? .8f : 1.f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, compact ? ImVec2(fs * .45f, fs * .25f) : ImVec2(fs * .45f, fs * .35f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(fs * .3f, fs * .2f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(fs * .3f, fs * .12f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1, 1));
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(fs * .25f, fs * .1f));
    cur.styleVars = 6;
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(p.text));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImGui::ColorConvertU32ToFloat4(p.sub));
    ImGui::PushStyleColor(ImGuiCol_TableRowBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImGui::ColorConvertU32ToFloat4(p.row));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, dark ? ImVec4(.16f, .17f, .32f, 1) : ImVec4(.86f, .88f, .96f, 1));
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(.27f, .75f, .96f, 1));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
    cur.styleCols = 7;

    ImGui::SetNextWindowPos(defPos, ImGuiCond_FirstUseEver);
    const ImGuiWindowFlags fl = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoBackground |
                                ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse |
                                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoFocusOnAppearing;
    const bool vis = ImGui::Begin(id, nullptr, fl);
    if (!vis) return false;
    if (compact) ImGui::SetWindowFontScale(.8f);

    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->ChannelsSplit(2);
    dl->ChannelsSetCurrent(1);
    cur.split = true;
    if (compact) return true;   // chip: sem faixa de titulo; arrastar em qualquer ponto move

    // faixa de titulo (o X e desenhado no End, quando a largura final ja e conhecida)
    const ImVec2 wp = ImGui::GetWindowPos();
    const float h = fs * 1.55f;
    cur.headerH = h;
    const ImVec2 tsz = ImGui::CalcTextSize(title);
    const ImVec2 tp(wp.x + fs * .55f, wp.y + (h - tsz.y) * .5f);
    dl->AddText(ImVec2(tp.x + 1, tp.y), IM_COL32_WHITE, title);
    dl->AddText(tp, IM_COL32_WHITE, title);
    // reserva a largura do titulo + X e comeca o conteudo logo abaixo da faixa
    ImGui::SetCursorScreenPos(ImVec2(wp.x + ImGui::GetStyle().WindowPadding.x, wp.y));
    ImGui::Dummy(ImVec2(tsz.x + fs * .8f + h - ImGui::GetStyle().WindowPadding.x, h));
    return true;
}

static inline void End() {
    if (cur.split) {
        ImDrawList *dl = ImGui::GetWindowDrawList();
        dl->ChannelsSetCurrent(0);
        const Pal p = P();
        const ImVec2 a = ImGui::GetWindowPos(), sz = ImGui::GetWindowSize();
        const ImVec2 b(a.x + sz.x, a.y + sz.y);
        const float fs = ImGui::GetFontSize(), rr = compact ? std::min(fs * .55f, sz.y * .5f) : fs * .6f;
        dl->AddRectFilled(ImVec2(a.x, a.y + 2), ImVec2(b.x, b.y + 2), IM_COL32(0, 0, 0, (int) (60 * cur.alpha)), rr);
        dl->AddRectFilled(a, b, MulA(p.bg, cur.alpha), rr);
        if (compact) {
            // fio colorido em baixo: identifica o painel sem ocupar espaco
            const float t = std::max(2.f, fs * .14f);
            const int v0 = dl->VtxBuffer.Size;
            dl->AddRectFilled(ImVec2(a.x + rr * .6f, b.y - t), ImVec2(b.x - rr * .6f, b.y), IM_COL32_WHITE, t * .5f);
            ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, dl->VtxBuffer.Size, a, ImVec2(b.x, a.y),
                                                          MulA(cur.c0, cur.alpha), MulA(cur.c1, cur.alpha));
        } else {
            // faixa de titulo em degrade (so os cantos de cima arredondados) + X redondo na direita
            const ImVec2 hb(b.x, a.y + cur.headerH);
            const int v0 = dl->VtxBuffer.Size;
            dl->AddRectFilled(a, hb, IM_COL32_WHITE, rr, ImDrawFlags_RoundCornersTop);
            ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, dl->VtxBuffer.Size, a, ImVec2(hb.x, a.y), cur.c0, cur.c1);
            const float h = cur.headerH, pad = ImGui::GetStyle().WindowPadding.x;
            const ImVec2 cc(b.x - pad - h * .5f, a.y + h * .5f);
            const float r = h * .34f, k = r * .42f, th = std::max(1.5f, fs * .09f);
            dl->AddCircleFilled(cc, r, IM_COL32(0, 0, 0, 70), 20);
            dl->AddLine(ImVec2(cc.x - k, cc.y - k), ImVec2(cc.x + k, cc.y + k), IM_COL32_WHITE, th);
            dl->AddLine(ImVec2(cc.x - k, cc.y + k), ImVec2(cc.x + k, cc.y - k), IM_COL32_WHITE, th);
            // botao DENTRO da largura atual (borda direita = conteudo maximo): a janela nao cresce sozinha
            ImGui::SetCursorScreenPos(ImVec2(cc.x - h * .5f, a.y));
            if (ImGui::InvisibleButton("##x", ImVec2(h, h)) && cur.open) *cur.open = false;
        }
        dl->AddRect(a, b, MulA(p.border, cur.alpha), rr, 0, 1.f);
        dl->ChannelsMerge();
    }
    ImGui::End();
    ImGui::PopStyleColor(cur.styleCols);
    ImGui::PopStyleVar(cur.styleVars);
    cur = Frame{};
}

// numero curto para os chips: 2785363 -> "2.79M", 165511 -> "166K"
static inline void Short(char *buf, size_t n, long long v) {
    const double d = (double) (v < 0 ? -v : v);
    const char *sg = v < 0 ? "-" : "";
    if (d >= 1e6) snprintf(buf, n, "%s%.2fM", sg, d / 1e6);
    else if (d >= 1e4) snprintf(buf, n, "%s%.0fK", sg, d / 1e3);
    else if (d >= 1e3) snprintf(buf, n, "%s%.1fK", sg, d / 1e3);
    else snprintf(buf, n, "%s%lld", sg, (long long) d);
}

} // namespace NightWin
