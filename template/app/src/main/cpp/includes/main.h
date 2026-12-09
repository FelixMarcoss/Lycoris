//======================================================================================================================
// main.h - o MENU PRINCIPAL (namespace MainMenu) (marca: Lycoris) desenhado a mao (cards, degrades, icones vetoriais), no layout de "app":
//   cabecalho (avatar, titulo, pilula de status, tema claro/escuro, minimizar, fechar)
//   abas MODS / INFO, barra de categoria com paginas, area de conteudo, barra de navegacao VOLTAR / AVANCAR.
//
// Tudo e ImGui comum: o visual e ImDrawList (formas) e cada coisa tocavel e um InvisibleButton por cima.
// As medidas estao em "unidades de referencia" (um painel de 480 x 778); u = escala para a tela real.
//
// Onde mexer:
//   - textos e o que cada card liga:      DrawPageBattle() / DrawPageSettings() / DrawInfo()
//   - cores:                               Pal()
//   - nome e sigla do avatar:              kTitle / kInitials
// Chamado por Natives.h (native_Tick). Paginas: MY FEATURES (cards do Mods.h -> ModsBattleCards) e SETTINGS
// (idioma, estilo dos paineis, opacidade, Other = DrawMods() do MenuUI.h); aba INFO = diagnostico do BNM e hooks.
//======================================================================================================================
#pragma once
#include <NightWin.h>   // moldura compacta/detalhada dos paineis (NightWin::compact / dark)
#include <Globals.h>
#include <imgui_internal.h>   // ShadeVertsLinearColorGradientKeepAlpha (degrade em qualquer forma)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <LycorisIcon.h>
#include <GLES3/gl3.h>
#include <vector>

namespace MainMenu {

static constexpr const char *kTitle = "Lycoris";
static constexpr const char *kInitials = "LY";   // so aparece se o icone nao carregar

inline ImFont *titleFont = nullptr;   // fonte grande (criada em native_Init); sem ela usa a normal
inline bool dark = true;              // copia de StyleVars.menu_dark (salvo no aparelho)
inline float knob = 1.f;              // animacao do botao de tema: 0 = claro, 1 = escuro
enum class View { Full, Header, Bubble };
inline View view = View::Bubble;      // comeca como bolinha para nao cobrir o jogo
inline int tab = 0;                   // 0 = MODS, 1 = INFO
inline int page = 0;                  // pagina da aba MODS
static constexpr int kPages = 2;   // 0 = MY FEATURES (Mods.h -> ModsBattleCards), 1 = Settings
inline ImVec2 lastPos, lastSize;      // onde o menu esta (Natives.h usa para o toque)
inline bool bubbleMoved = false;

//----------------------------------------------------------------------------------------------------------------------
// cores
//----------------------------------------------------------------------------------------------------------------------
struct Palette {
    ImU32 bg, bgBorder, hdr0, hdr1, hdrBorder, panel0, panel1, panelBorder, text, sub, bar, bottom, btnDark, shadow;
};
static Palette Pal() {
    if (dark)
        return {IM_COL32(22, 22, 44, 248), IM_COL32(78, 80, 140, 200), IM_COL32(44, 58, 122, 255),
                IM_COL32(60, 42, 104, 255), IM_COL32(100, 110, 200, 170), IM_COL32(50, 46, 84, 255),
                IM_COL32(32, 32, 62, 255), IM_COL32(86, 84, 140, 150), IM_COL32(255, 255, 255, 255),
                IM_COL32(170, 175, 210, 255), IM_COL32(30, 36, 74, 255), IM_COL32(30, 30, 60, 255),
                IM_COL32(26, 30, 56, 255), IM_COL32(0, 0, 0, 90)};
    return {IM_COL32(234, 236, 248, 250), IM_COL32(170, 176, 220, 220), IM_COL32(206, 218, 252, 255),
            IM_COL32(228, 212, 248, 255), IM_COL32(160, 170, 230, 200), IM_COL32(250, 250, 255, 255),
            IM_COL32(236, 238, 250, 255), IM_COL32(190, 194, 230, 200), IM_COL32(30, 30, 62, 255),
            IM_COL32(92, 96, 132, 255), IM_COL32(214, 220, 242, 255), IM_COL32(222, 226, 244, 255),
            IM_COL32(205, 210, 235, 255), IM_COL32(40, 40, 90, 40)};
}
static ImU32 Alpha(ImU32 c, float a) {
    const int al = (int) (((c >> IM_COL32_A_SHIFT) & 0xFF) * a);
    return (c & ~IM_COL32_A_MASK) | ((ImU32) std::clamp(al, 0, 255) << IM_COL32_A_SHIFT);
}

//----------------------------------------------------------------------------------------------------------------------
// contexto de desenho: converte unidades de referencia (x 36..516, y 122..900) para pixels
//----------------------------------------------------------------------------------------------------------------------
struct D {
    ImDrawList *dl;
    ImVec2 o;     // canto do painel na tela
    float u;      // escala
    ImVec2 p(float x, float y) const { return ImVec2(o.x + (x - 36.f) * u, o.y + (y - 122.f) * u); }
    float s(float v) const { return v * u; }
};

static ImFont *Big() { return titleFont ? titleFont : ImGui::GetFont(); }
static ImFont *Small() { return ImGui::GetFont(); }

// degrade em qualquer retangulo arredondado. a = alfa (o degrade so troca o RGB)
static void Grad(ImDrawList *dl, ImVec2 a, ImVec2 b, ImU32 c0, ImU32 c1, float r, bool vertical,
                 ImDrawFlags f = 0, int alpha = 255, bool diagonal = false) {
    const int v0 = dl->VtxBuffer.Size;
    dl->AddRectFilled(a, b, IM_COL32(255, 255, 255, alpha), r, f);
    const ImVec2 g1 = diagonal ? b : (vertical ? ImVec2(a.x, b.y) : ImVec2(b.x, a.y));
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, dl->VtxBuffer.Size, a, g1, c0, c1);
}
static void GradCircle(ImDrawList *dl, ImVec2 c, float r, ImU32 c0, ImU32 c1) {
    const int v0 = dl->VtxBuffer.Size;
    dl->AddCircleFilled(c, r, IM_COL32_WHITE, 48);
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, dl->VtxBuffer.Size, ImVec2(c.x - r, c.y - r),
                                                  ImVec2(c.x + r, c.y + r), c0, c1);
}

static float Px(const D &d, float refSize, float minPx) { return std::max(refSize * d.u, minPx); }

// texto; bold = desenha 2x deslocado (a fonte e uma so)
static void Text(const D &d, ImFont *f, float sz, ImVec2 pos, ImU32 col, const char *t, bool bold = false) {
    if (bold) d.dl->AddText(f, sz, ImVec2(pos.x + std::max(1.f, sz / 30.f), pos.y), col, t);
    d.dl->AddText(f, sz, pos, col, t);
}
static ImVec2 Measure(ImFont *f, float sz, const char *t) { return f->CalcTextSizeA(sz, FLT_MAX, 0.f, t); }
static void TextCenter(const D &d, ImFont *f, float sz, ImVec2 center, ImU32 col, const char *t, bool bold = false) {
    const ImVec2 m = Measure(f, sz, t);
    Text(d, f, sz, ImVec2(center.x - m.x * .5f, center.y - m.y * .5f), col, t, bold);
}

// area tocavel por cima do desenho
static bool Hit(const char *id, ImVec2 a, ImVec2 b) {
    ImGui::SetCursorScreenPos(a);
    return ImGui::InvisibleButton(id, ImVec2(std::max(1.f, b.x - a.x), std::max(1.f, b.y - a.y)));
}
static void PressShade(const D &d, ImVec2 a, ImVec2 b, float r) {
    if (ImGui::IsItemActive()) d.dl->AddRectFilled(a, b, IM_COL32(0, 0, 0, 55), r);
}

//----------------------------------------------------------------------------------------------------------------------
// icones vetoriais (c = centro, r = "raio" do icone)
//----------------------------------------------------------------------------------------------------------------------
static void IcoPlay(ImDrawList *dl, ImVec2 c, float r, ImU32 col) {
    dl->AddTriangleFilled(ImVec2(c.x - r * .55f, c.y - r * .8f), ImVec2(c.x - r * .55f, c.y + r * .8f),
                          ImVec2(c.x + r * .8f, c.y), col);
}
static void IcoBolt(ImDrawList *dl, ImVec2 c, float r, ImU32 col, bool speedLines = true) {
    const ImVec2 k(c.x + r * .15f, c.y);
    dl->AddTriangleFilled(ImVec2(k.x + r * .35f, k.y - r), ImVec2(k.x - r * .5f, k.y + r * .15f),
                          ImVec2(k.x + r * .12f, k.y + r * .15f), col);
    dl->AddTriangleFilled(ImVec2(k.x - r * .2f, k.y + r), ImVec2(k.x + r * .5f, k.y - r * .15f),
                          ImVec2(k.x - r * .12f, k.y - r * .15f), col);
    if (speedLines) {
        const float t = std::max(2.f, r * .16f);
        dl->AddLine(ImVec2(c.x - r * 1.05f, c.y - r * .45f), ImVec2(c.x - r * .45f, c.y - r * .45f), col, t);
        dl->AddLine(ImVec2(c.x - r * 1.15f, c.y), ImVec2(c.x - r * .55f, c.y), col, t);
        dl->AddLine(ImVec2(c.x - r * 1.05f, c.y + r * .45f), ImVec2(c.x - r * .6f, c.y + r * .45f), col, t);
    }
}
static void IcoGrid(ImDrawList *dl, ImVec2 c, float r, ImU32 col) {
    const float g = r * .18f, s = r * .82f, rr = r * .22f;
    for (int i = 0; i < 4; ++i) {
        const float x = c.x + ((i & 1) ? g : -g - s), y = c.y + ((i & 2) ? g : -g - s);
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + s, y + s), col, rr);
    }
}
static void IcoSun(ImDrawList *dl, ImVec2 c, float r, ImU32 col) {
    dl->AddCircleFilled(c, r * .42f, col, 20);
    const float t = std::max(1.5f, r * .14f);
    for (int i = 0; i < 8; ++i) {
        const float a = i * IM_PI / 4.f, ca = cosf(a), sa = sinf(a);
        dl->AddLine(ImVec2(c.x + ca * r * .62f, c.y + sa * r * .62f), ImVec2(c.x + ca * r * .95f, c.y + sa * r * .95f),
                    col, t);
    }
}
static void IcoMoon(ImDrawList *dl, ImVec2 c, float r, ImU32 col, ImU32 bgCol) {
    dl->AddCircleFilled(c, r * .7f, col, 24);
    dl->AddCircleFilled(ImVec2(c.x + r * .38f, c.y - r * .3f), r * .58f, bgCol, 24);
}
static void IcoCheck(ImDrawList *dl, ImVec2 c, float r, ImU32 col, float th) {
    dl->AddLine(ImVec2(c.x - r * .5f, c.y), ImVec2(c.x - r * .12f, c.y + r * .4f), col, th);
    dl->AddLine(ImVec2(c.x - r * .12f, c.y + r * .4f), ImVec2(c.x + r * .55f, c.y - r * .38f), col, th);
}
static void IcoChevron(ImDrawList *dl, ImVec2 c, float r, ImU32 col, bool right, float th) {
    const float k = right ? 1.f : -1.f;
    dl->AddLine(ImVec2(c.x - k * r * .3f, c.y - r * .55f), ImVec2(c.x + k * r * .3f, c.y), col, th);
    dl->AddLine(ImVec2(c.x + k * r * .3f, c.y), ImVec2(c.x - k * r * .3f, c.y + r * .55f), col, th);
}
static void IcoGear(ImDrawList *dl, ImVec2 c, float r, ImU32 col) {
    const float t = std::max(2.f, r * .3f);
    for (int i = 0; i < 8; ++i) {
        const float a = i * IM_PI / 4.f;
        dl->AddLine(ImVec2(c.x + cosf(a) * r * .55f, c.y + sinf(a) * r * .55f),
                    ImVec2(c.x + cosf(a) * r * .98f, c.y + sinf(a) * r * .98f), col, t);
    }
    dl->AddCircle(c, r * .6f, col, 24, std::max(2.f, r * .25f));
}
static void IcoInfo(ImDrawList *dl, ImVec2 c, float r, ImU32 col, float th) {
    dl->AddCircle(c, r, col, 24, th);
    dl->AddCircleFilled(ImVec2(c.x, c.y - r * .45f), th * .75f, col);
    dl->AddLine(ImVec2(c.x, c.y - r * .1f), ImVec2(c.x, c.y + r * .55f), col, th);
}
static void IcoBadge(ImDrawList *dl, ImVec2 c, float r, ImU32 col, ImU32 checkCol) {   // selo com check
    dl->PathClear();
    for (int i = 0; i < 16; ++i) {
        const float a = i * IM_PI / 8.f, rr = (i & 1) ? r * .82f : r;
        dl->PathLineTo(ImVec2(c.x + cosf(a) * rr, c.y + sinf(a) * rr));
    }
    dl->PathFillConvex(col);
    IcoCheck(dl, c, r * .75f, checkCol, std::max(2.f, r * .22f));
}

//----------------------------------------------------------------------------------------------------------------------
// pedacos reutilizaveis
//----------------------------------------------------------------------------------------------------------------------
static bool AnyBad() {   // ponto vermelho no avatar: algo nao resolveu / nao hookou
    auto &e = Engine();
    if (e.phase == 3) return true;
    std::lock_guard<std::mutex> lk(e.mu);
    for (auto &h: e.adhoc)
        if (h.state != HookState::Hooked && h.state != HookState::Waiting && h.state != HookState::Resolved) return true;
    return false;
}
static void HookCount(int &ok, int &total) {
    auto &e = Engine();
    std::lock_guard<std::mutex> lk(e.mu);
    ok = 0;
    total = (int) e.adhoc.size();
    for (auto &h: e.adhoc) if (h.state == HookState::Hooked) ++ok;
}

// icone Lycoris (LycorisIcon.h: alfa 128x128 da imagem do usuario) -> textura RGBA branca. Thread do GL, 1 vez.
inline GLuint iconTex = 0;
inline bool iconTried = false;
static GLuint IconTex() {
    if (iconTried) return iconTex;
    iconTried = true;
    const int n = kLycorisIconSize;
    std::vector<unsigned char> rgba((size_t) n * n * 4);
    for (int i = 0; i < n * n; ++i) {
        rgba[i * 4 + 0] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255;
        rgba[i * 4 + 3] = kLycorisIconAlpha[i];
    }
    GLint prevTex = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
    glGenTextures(1, &iconTex);
    glBindTexture(GL_TEXTURE_2D, iconTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, n, n, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindTexture(GL_TEXTURE_2D, (GLuint) prevTex);
    if (glGetError() != GL_NO_ERROR) iconTex = 0;
    return iconTex;
}

static void Avatar(const D &d, ImVec2 c, float r, bool dot) {
    d.dl->AddCircleFilled(ImVec2(c.x, c.y + r * .08f), r * 1.04f, IM_COL32(0, 0, 0, 70), 40);
    // fundo preto como o da imagem, com um leve brilho roxo nas bordas
    GradCircle(d.dl, c, r, IM_COL32(28, 20, 48, 255), IM_COL32(4, 4, 10, 255));
    if (GLuint tex = IconTex()) {
        const float k = r * 1.2f;   // a silhueta ocupa ~70% da imagem: 1.2x o raio a deixa inteira dentro do circulo
        d.dl->AddImage((ImTextureID) (intptr_t) tex, ImVec2(c.x - k, c.y - k), ImVec2(c.x + k, c.y + k));
    } else {
        TextCenter(d, Big(), r * .95f, c, IM_COL32_WHITE, kInitials, true);
    }
    d.dl->AddCircle(c, r, IM_COL32(255, 255, 255, 120), 40, std::max(1.5f, r * .07f));
    if (dot) {
        const ImVec2 dc(c.x + r * .78f, c.y - r * .78f);
        const bool bad = AnyBad();
        d.dl->AddCircleFilled(dc, r * .26f, IM_COL32(20, 20, 40, 255), 20);
        d.dl->AddCircleFilled(dc, r * .19f, bad ? IM_COL32(240, 60, 70, 255) : IM_COL32(70, 220, 110, 255), 20);
    }
}

// pilula branca de card ("LIGAR" / "LIGADO")
static void CardPill(const D &d, ImVec2 a, ImVec2 b, bool on, const char *offText, const char *onText) {
    const float h = b.y - a.y;
    d.dl->AddRectFilled(ImVec2(a.x, a.y + h * .08f), ImVec2(b.x, b.y + h * .08f), IM_COL32(0, 0, 0, 60), h * .5f);
    d.dl->AddRectFilled(a, b, on ? IM_COL32(230, 255, 236, 255) : IM_COL32_WHITE, h * .5f);
    const ImU32 ink = on ? IM_COL32(25, 140, 60, 255) : IM_COL32(28, 28, 40, 255);
    const ImVec2 ic(a.x + h * .55f, (a.y + b.y) * .5f);
    if (on) IcoCheck(d.dl, ic, h * .32f, ink, std::max(2.f, h * .09f));
    else IcoPlay(d.dl, ic, h * .22f, ink);
    const float sz = std::max(h * .42f, 13.f);
    const ImVec2 m = Measure(Small(), sz, on ? onText : offText);
    Text(d, Small(), sz, ImVec2(a.x + h * .95f, (a.y + b.y - m.y) * .5f), ink, on ? onText : offText, true);
}

// card pequeno colorido (3 por linha)
[[maybe_unused]] static bool SmallCard(const D &d, const char *id, float x0, float y0, float x1, float y1, ImU32 c0, ImU32 c1,
                      const char *title, const char *sub, bool on, int icon) {
    const ImVec2 a = d.p(x0, y0), b = d.p(x1, y1);
    const float r = d.s(14);
    d.dl->AddRectFilled(ImVec2(a.x, a.y + d.s(3)), ImVec2(b.x, b.y + d.s(3)), Pal().shadow, r);
    Grad(d.dl, a, b, c0, c1, r, false, 0, 255, true);
    // brilho suave no topo
    Grad(d.dl, a, ImVec2(b.x, a.y + (b.y - a.y) * .45f), IM_COL32_WHITE, IM_COL32_WHITE, r,
         true, ImDrawFlags_RoundCornersTop, 22);
    // icone redondo
    const ImVec2 ic = d.p(x0 + 48, y0 + 40);
    d.dl->AddCircleFilled(ic, d.s(30), IM_COL32(255, 255, 255, 55), 40);
    d.dl->AddCircle(ic, d.s(30), IM_COL32(255, 255, 255, 90), 40, d.s(1.2f));
    if (icon == 0) IcoBolt(d.dl, ic, d.s(15), IM_COL32_WHITE);
    else if (icon == 1) IcoGear(d.dl, ic, d.s(15), IM_COL32_WHITE);
    else IcoInfo(d.dl, ic, d.s(14), IM_COL32_WHITE, d.s(2.6f));
    if (on) IcoBadge(d.dl, d.p(x1 - 16, y0 + 16), d.s(10), IM_COL32_WHITE, IM_COL32(40, 160, 70, 255));

    Text(d, Big(), Px(d, 12.5f, 18.f), d.p(x0 + 8, y0 + 108), IM_COL32_WHITE, title, true);
    Text(d, Small(), Px(d, 6.6f, 12.f), d.p(x0 + 8, y0 + 128), IM_COL32(255, 255, 255, 215), sub, true);
    CardPill(d, d.p(x0 + 8, y0 + 141), d.p(x0 + 8 + 62, y0 + 165), on, TR("TURN ON", "LIGAR"), TR("ON", "LIGADO"));

    const bool hit = Hit(id, a, b);
    PressShade(d, a, b, r);
    return hit;
}

// faixa de ondas (fundo do card grande)
[[maybe_unused]] static void Waves(const D &d, ImVec2 a, ImVec2 b, float baseY, float amp, float freq, float phase, ImU32 col,
                  float rounding) {
    const int n = 48;
    const float bottom = b.y - rounding;
    for (int i = 0; i < n; ++i) {
        const float x0 = a.x + (b.x - a.x) * i / n, x1 = a.x + (b.x - a.x) * (i + 1) / n;
        const float y0 = baseY + sinf(phase + freq * (x0 - a.x)) * amp;
        const float y1 = baseY + sinf(phase + freq * (x1 - a.x)) * amp;
        d.dl->AddQuadFilled(ImVec2(x0, y0), ImVec2(x1, y1), ImVec2(x1, bottom + 1), ImVec2(x0, bottom + 1), col);
    }
    d.dl->AddRectFilled(ImVec2(a.x, bottom), b, col, rounding, ImDrawFlags_RoundCornersBottom);
}

//----------------------------------------------------------------------------------------------------------------------
// paginas
//----------------------------------------------------------------------------------------------------------------------
static void SectionTitle(const D &d, const char *title, const char *sub) {
    Text(d, Big(), Px(d, 17.f, 26.f), d.p(53, 334), Pal().text, title, true);
    Text(d, Small(), Px(d, 7.2f, 13.f), d.p(53, 360), Pal().sub, sub);
}

// estilo dos widgets ImGui comuns dentro da area de conteudo
static int PushWidgetStyle() {
    const bool dk = dark;
    const ImVec4 text = dk ? ImVec4(1, 1, 1, 1) : ImVec4(.12f, .12f, .25f, 1);
    ImGui::PushStyleColor(ImGuiCol_Text, text);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, dk ? ImVec4(.67f, .69f, .82f, 1) : ImVec4(.36f, .38f, .52f, 1));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, dk ? ImVec4(.16f, .17f, .32f, 1) : ImVec4(.86f, .88f, .96f, 1));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, dk ? ImVec4(.22f, .23f, .42f, 1) : ImVec4(.80f, .83f, .95f, 1));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, dk ? ImVec4(.26f, .27f, .50f, 1) : ImVec4(.74f, .78f, .94f, 1));
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(.30f, .82f, .38f, 1));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(.27f, .75f, .96f, 1));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(.40f, .85f, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(.24f, .70f, .94f, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(.32f, .76f, .98f, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(.18f, .58f, .86f, 1));
    ImGui::PushStyleColor(ImGuiCol_Header, dk ? ImVec4(.22f, .23f, .42f, 1) : ImVec4(.80f, .83f, .95f, 1));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, dk ? ImVec4(.28f, .29f, .52f, 1) : ImVec4(.74f, .78f, .94f, 1));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, dk ? ImVec4(.32f, .33f, .58f, 1) : ImVec4(.70f, .74f, .92f, 1));
    ImGui::PushStyleColor(ImGuiCol_Separator, dk ? ImVec4(.40f, .40f, .62f, 1) : ImVec4(.70f, .72f, .86f, 1));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, dk ? ImVec4(.10f, .10f, .20f, .98f) : ImVec4(.96f, .96f, 1, .98f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, dk ? ImVec4(.35f, .36f, .60f, 1) : ImVec4(.66f, .70f, .88f, 1));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10.f);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 10.f);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 12.f);
    return 20;
}
static void PopWidgetStyle(int n) {
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(n);
}

static bool BeginContentChild(const D &d, const char *id) {
    const ImVec2 a = d.p(56, 385), b = d.p(496, 836);
    ImGui::SetCursorScreenPos(a);
    return ImGui::BeginChild(id, ImVec2(b.x - a.x, b.y - a.y), false);
}

static void DrawPageSettings(const D &d) {
    SectionTitle(d, TR("SETTINGS", "AJUSTES"), TR("Window and mod options.", "Opções das janelas e dos mods."));
    const int n = PushWidgetStyle();
    if (BeginContentChild(d, "##settings")) {
        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .55f);
        ImGui::SeparatorText(TR("Language", "Idioma"));
        if (ImGui::Combo("##lang", &StyleVars.language, Lang::kNames, Lang::Count)) {
            StyleVars.language = std::clamp(StyleVars.language, 0, Lang::Count - 1);
            Lang::cur = StyleVars.language;
            SaveStyle(StyleVars);
        }
        ImGui::Spacing();
        ImGui::SeparatorText(TR("Battle panels", "Painéis de batalha"));
        {
            const char *styles[2] = {TR("Compact (icons/numbers)", "Compacto (ícones/números)"),
                                     TR("Detailed (full windows)", "Detalhado (janelas completas)")};
            if (ImGui::Combo(TR("Panel style", "Estilo dos painéis"), &StyleVars.hud_style, styles, 2)) {
                StyleVars.hud_style = std::clamp(StyleVars.hud_style, 0, 1);
                SaveStyle(StyleVars);
            }
            ImGui::TextDisabled("%s", TR("Compact panels have no title bar: drag them anywhere, close them from the cards.",
                                         "Compactos não têm barra de título: arraste por qualquer ponto, feche pelos cards."));
        }
        ImGui::Spacing();
        ImGui::SeparatorText(TR("Main menu", "Menu principal"));
        int pct = (int) std::lround(StyleVars.menu_opacity * 100.f);
        if (ImGui::SliderInt(TR("Menu opacity", "Opacidade do menu"), &pct, 30, 100, "%d%%"))
            StyleVars.menu_opacity = std::clamp(pct, 30, 100) / 100.f;
        if (ImGui::IsItemDeactivatedAfterEdit()) SaveStyle(StyleVars);   // salva ao soltar o dedo
        ImGui::TextDisabled("%s", TR("In the old overlay (fallback) Android caps the menu at 80%.", "No overlay antigo (reserva) o Android limita o menu a 80%."));
        ImGui::Spacing();
        ImGui::SeparatorText(TR("Other", "Outros"));
        DrawMods();   // MenuUI.h: os seus controles que nao sao de batalha
        ImGui::Spacing();
        ImGui::SeparatorText(TR("ImGui theme (fallback widgets)", "Tema do ImGui (widgets de reserva)"));
        ImGui::Combo("##tema", &StyleVars.style_selection, style_list, IM_ARRAYSIZE(style_list), 8);
        ImGui::SameLine();
        if (ImGui::Button(TR("Save", "Salvar"))) SaveStyle(StyleVars);
        ImGui::PopItemWidth();
    }
    ImGui::EndChild();
    PopWidgetStyle(n);
}

//----------------------------------------------------------------------------------------------------------------------
// MY FEATURES: cards que VOCE declara em Mods.h -> ModsBattleCards() { BattleCard("NOME", "descricao", &var); }
// Layout automatico: 3 por linha, rola se passar da area.
//----------------------------------------------------------------------------------------------------------------------
inline D cardCtx{};
inline int cardIndex = 0;

static bool BattleCard(const char *title, const char *sub, bool *value, int color) {
    static const ImU32 kCols[6][2] = {
            {IM_COL32(40, 150, 70, 255), IM_COL32(110, 210, 100, 255)},  {IM_COL32(40, 120, 220, 255), IM_COL32(90, 190, 240, 255)},
            {IM_COL32(150, 60, 214, 255), IM_COL32(214, 92, 186, 255)},  {IM_COL32(232, 128, 22, 255), IM_COL32(244, 182, 40, 255)},
            {IM_COL32(190, 36, 58, 255), IM_COL32(232, 76, 76, 255)},    {IM_COL32(220, 70, 140, 255), IM_COL32(250, 130, 170, 255)}};
    const D &d = cardCtx;
    if (!d.dl) return false;   // chamado fora da pagina MY FEATURES
    const int i = cardIndex++;
    const int ci = (color >= 0 ? color : i) % 6;
    const float gap = d.s(10);
    const float w = (ImGui::GetContentRegionAvail().x - gap * 2.f) / 3.f, h = w * 1.18f;
    if (i % 3) ImGui::SameLine(0, gap);
    const ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + w, a.y + h);
    ImDrawList *dl = ImGui::GetWindowDrawList();
    const float r = d.s(14);
    const bool on = value && *value;
    dl->AddRectFilled(ImVec2(a.x, a.y + d.s(3)), ImVec2(b.x, b.y + d.s(3)), Pal().shadow, r);
    Grad(dl, a, b, kCols[ci][0], kCols[ci][1], r, false, 0, 255, true);
    Grad(dl, a, ImVec2(b.x, a.y + h * .45f), IM_COL32_WHITE, IM_COL32_WHITE, r, true, ImDrawFlags_RoundCornersTop, 22);
    const ImVec2 ic(a.x + w * .3f, a.y + h * .25f);
    dl->AddCircleFilled(ic, w * .19f, IM_COL32(255, 255, 255, 55), 40);
    IcoBolt(dl, ic, w * .1f, IM_COL32_WHITE);
    if (on) IcoBadge(dl, ImVec2(b.x - w * .12f, a.y + w * .12f), w * .07f, IM_COL32_WHITE, IM_COL32(40, 160, 70, 255));
    dl->PushClipRect(a, b, true);
    D dd = d;
    dd.dl = dl;
    Text(dd, Big(), Px(d, 12.f, 17.f), ImVec2(a.x + w * .06f, a.y + h * .52f), IM_COL32_WHITE, title, true);
    Text(dd, Small(), Px(d, 6.4f, 11.f), ImVec2(a.x + w * .06f, a.y + h * .52f + Px(d, 14.f, 20.f)),
         IM_COL32(255, 255, 255, 215), sub ? sub : "", true);
    dl->PopClipRect();
    CardPill(dd, ImVec2(a.x + w * .06f, b.y - h * .2f), ImVec2(a.x + w * .06f + w * .5f, b.y - h * .06f), on,
             TR("TURN ON", "LIGAR"), TR("ON", "LIGADO"));
    ImGui::PushID(i);
    const bool hit = ImGui::InvisibleButton("##card", ImVec2(w, h));
    ImGui::PopID();
    if (ImGui::IsItemActive()) dl->AddRectFilled(a, b, IM_COL32(0, 0, 0, 55), r);
    if (hit && value) *value = !*value;
    return hit;
}

static void DrawPageMine(const D &d) {
    SectionTitle(d, TR("MY FEATURES", "MINHAS FEATURES"),
                 TR("Battle features you add in Mods.h.", "Features de batalha que você adiciona no Mods.h."));
    const int n = PushWidgetStyle();
    if (BeginContentChild(d, "##mine")) {
        cardCtx = d;
        cardCtx.dl = ImGui::GetWindowDrawList();
        cardIndex = 0;
        ModsBattleCards();
        if (!cardIndex) {
            ImGui::TextWrapped("%s", TR("No features yet. In Mods.h, inside ModsBattleCards(), add:",
                                        "Nenhuma feature ainda. No Mods.h, dentro de ModsBattleCards(), adicione:"));
            ImGui::TextDisabled("BattleCard(\"NAME\", \"description\", &myVar);");
        }
        cardCtx = D{};
    }
    ImGui::EndChild();
    PopWidgetStyle(n);
}

static void DrawInfo(const D &d) {
    SectionTitle(d, TR("DIAGNOSTICS", "DIAGNÓSTICO"), TR("BNM, hooks and panel reading.", "BNM, hooks e leitura dos painéis."));
    const int n = PushWidgetStyle();
    if (BeginContentChild(d, "##info")) {
        DrawBnmTab();
        {
            auto &e = Engine();
            std::lock_guard<std::mutex> lk(e.mu);
            if (!e.adhoc.empty()) {
                ImGui::SeparatorText("Hooks");
                for (auto &h: e.adhoc) DrawHookLine(h);
            }
        }
    }
    ImGui::EndChild();
    PopWidgetStyle(n);
}

//----------------------------------------------------------------------------------------------------------------------
// cabecalho, abas, categoria, navegacao
//----------------------------------------------------------------------------------------------------------------------
static void DrawHeader(const D &d, float bottomY) {
    const Palette P = Pal();
    const ImVec2 a = d.p(44, 132), b = d.p(508, bottomY);
    Grad(d.dl, a, b, P.hdr0, P.hdr1, d.s(16), false, 0, 255, true);
    d.dl->AddRect(a, b, P.hdrBorder, d.s(16), 0, d.s(1.2f));

    Avatar(d, d.p(84, 172), d.s(26), true);
    Text(d, Big(), Px(d, 15.5f, 24.f), d.p(120, 140), P.text, kTitle, true);

    // pilula de status (hooks)
    {
        const ImVec2 pa = d.p(120, 168), pb = d.p(318, 203);
        Grad(d.dl, pa, pb, IM_COL32(70, 112, 240, 255), IM_COL32(46, 80, 205, 255), d.s(18), true);
        IcoBadge(d.dl, d.p(140, 185.5f), d.s(9.5f), IM_COL32_WHITE, IM_COL32(50, 90, 215, 255));
        int ok = 0, total = 0;
        HookCount(ok, total);
        char buf[48];
        snprintf(buf, sizeof buf, "%d/%d hooks OK", ok, total);
        const float sz = Px(d, 11.f, 17.f);
        const ImVec2 m = Measure(Small(), sz, buf);
        Text(d, Small(), sz, ImVec2(d.p(155, 0).x, (pa.y + pb.y - m.y) * .5f), IM_COL32_WHITE, buf, true);
        IcoChevron(d.dl, d.p(304, 185.5f), d.s(12), IM_COL32_WHITE, true, d.s(2.2f));
        if (Hit("##pill", pa, pb)) { tab = 1; view = View::Full; }
        PressShade(d, pa, pb, d.s(18));
    }

    // tema claro/escuro
    {
        const ImVec2 ta = d.p(326, 151), tb = d.p(404, 193);
        d.dl->AddRectFilled(ta, tb, dark ? IM_COL32(22, 28, 52, 255) : IM_COL32(236, 240, 252, 255), d.s(21));
        d.dl->AddRect(ta, tb, IM_COL32(110, 120, 190, 160), d.s(21), 0, d.s(1.2f));
        knob += ((dark ? 1.f : 0.f) - knob) * std::min(1.f, ImGui::GetIO().DeltaTime * 12.f);
        IcoSun(d.dl, d.p(346, 172), d.s(9), IM_COL32(120, 210, 130, 200));
        IcoMoon(d.dl, d.p(384, 172), d.s(10), IM_COL32(150, 160, 200, 160), dark ? IM_COL32(22, 28, 52, 255)
                                                                                 : IM_COL32(236, 240, 252, 255));
        const ImVec2 kc = d.p(346 + 38 * knob, 172);
        d.dl->AddCircleFilled(ImVec2(kc.x, kc.y + d.s(1.5f)), d.s(18), IM_COL32(0, 0, 0, 60), 32);
        GradCircle(d.dl, kc, d.s(18), IM_COL32(96, 226, 110, 255), IM_COL32(50, 180, 76, 255));
        if (knob > .5f) IcoMoon(d.dl, kc, d.s(12), IM_COL32_WHITE, IM_COL32(64, 196, 88, 255));
        else IcoSun(d.dl, kc, d.s(11), IM_COL32_WHITE);
        if (Hit("##theme", ta, tb)) {
            dark = StyleVars.menu_dark = !dark;
            SaveStyle(StyleVars);
        }
    }

    // minimizar (so cabecalho) e fechar (vira bolinha)
    {
        const ImVec2 c = d.p(430, 172);
        const float r = d.s(19);
        d.dl->AddCircleFilled(c, r, IM_COL32(22, 58, 42, 255), 32);
        d.dl->AddCircle(c, r, IM_COL32(70, 200, 100, 255), 32, d.s(1.6f));
        d.dl->AddLine(ImVec2(c.x - r * .42f, c.y), ImVec2(c.x + r * .42f, c.y), IM_COL32(80, 220, 110, 255), d.s(2.6f));
        if (Hit("##min", ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r)))
            view = view == View::Header ? View::Full : View::Header;
        PressShade(d, ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r), r);
    }
    {
        const ImVec2 c = d.p(477, 172);
        const float r = d.s(19);
        d.dl->AddCircleFilled(c, r, IM_COL32(70, 20, 32, 255), 32);
        d.dl->AddCircle(c, r, IM_COL32(220, 60, 76, 255), 32, d.s(1.6f));
        const float k = r * .36f, th = d.s(2.6f);
        d.dl->AddLine(ImVec2(c.x - k, c.y - k), ImVec2(c.x + k, c.y + k), IM_COL32(240, 80, 90, 255), th);
        d.dl->AddLine(ImVec2(c.x - k, c.y + k), ImVec2(c.x + k, c.y - k), IM_COL32(240, 80, 90, 255), th);
        if (Hit("##close", ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r))) view = View::Bubble;
        PressShade(d, ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r), r);
    }
}

static void DrawTabs(const D &d) {
    const Palette P = Pal();
    const ImVec2 a = d.p(54, 213), b = d.p(498, 249);
    d.dl->AddRectFilled(a, b, P.bar, d.s(18));
    d.dl->AddRect(a, b, Alpha(P.hdrBorder, .6f), d.s(18), 0, d.s(1.f));
    const char *labels[2] = {"MODS", "INFO"};
    for (int i = 0; i < 2; ++i) {
        const ImVec2 ta = d.p(i ? 250 : 56, 215), tb = d.p(i ? 496 : 248, 247);
        const bool act = tab == i;
        if (act) {
            if (i == 0) Grad(d.dl, ta, tb, IM_COL32(74, 206, 250, 255), IM_COL32(44, 156, 232, 255), d.s(16), true);
            else Grad(d.dl, ta, tb, IM_COL32(246, 178, 70, 255), IM_COL32(226, 124, 34, 255), d.s(16), true);
        }
        const ImU32 col = act ? IM_COL32_WHITE : (i == 0 ? IM_COL32(80, 190, 250, 255) : IM_COL32(236, 164, 58, 255));
        const float sz = Px(d, 11.f, 17.f);
        const ImVec2 m = Measure(Small(), sz, labels[i]);
        const float iconW = d.s(18);
        const float cx = (ta.x + tb.x) * .5f, cy = (ta.y + tb.y) * .5f;
        const float x = cx - (m.x + iconW) * .5f;
        if (i == 0) IcoBadge(d.dl, ImVec2(x + d.s(6), cy), d.s(8), col, act ? IM_COL32(44, 156, 232, 255) : P.bar);
        else IcoInfo(d.dl, ImVec2(x + d.s(6), cy), d.s(7), col, d.s(1.8f));
        Text(d, Small(), sz, ImVec2(x + iconW, cy - m.y * .5f), col, labels[i], true);
        if (Hit(i ? "##tab1" : "##tab0", ta, tb)) tab = i;
    }
}

struct Category { const char *title, *sub; int icon; ImU32 c0, c1; };
static Category CurrentCategory() {
    if (tab == 1) return {TR("DIAGNOSTICS", "DIAGNÓSTICO"), TR("BNM and hook status", "Estado do BNM e dos hooks"), 2, IM_COL32(236, 150, 46, 255), IM_COL32(246, 196, 72, 255)};
    if (page == 0) return {TR("MY FEATURES", "MINHAS FEATURES"), TR("Battle features from Mods.h", "Features de batalha do Mods.h"), 0, IM_COL32(150, 60, 214, 255), IM_COL32(214, 92, 186, 255)};
    return {TR("SETTINGS", "AJUSTES"), TR("Options, language and theme", "Opções, idioma e tema"), 1, IM_COL32(54, 150, 226, 255), IM_COL32(96, 196, 240, 255)};
}

static void DrawCategoryBar(const D &d) {
    const Category c = CurrentCategory();
    const ImVec2 a = d.p(54, 257), b = d.p(498, 301);
    d.dl->AddRectFilled(ImVec2(a.x, a.y + d.s(3)), ImVec2(b.x, b.y + d.s(3)), Pal().shadow, d.s(10));
    Grad(d.dl, a, b, c.c0, c.c1, d.s(10), false);
    const ImVec2 ic = d.p(75, 279);
    if (c.icon == 0) IcoBolt(d.dl, ic, d.s(10), IM_COL32_WHITE, false);
    else if (c.icon == 1) IcoGear(d.dl, ic, d.s(10), IM_COL32_WHITE);
    else IcoInfo(d.dl, ic, d.s(9), IM_COL32_WHITE, d.s(2.f));
    Text(d, Big(), Px(d, 12.5f, 19.f), d.p(94, 262), IM_COL32_WHITE, c.title, true);
    Text(d, Small(), Px(d, 6.6f, 12.f), d.p(94, 283), IM_COL32(255, 255, 255, 220), c.sub, true);

    char buf[16];
    const int pages = tab == 0 ? kPages : 1, cur = tab == 0 ? page + 1 : 1;
    snprintf(buf, sizeof buf, "%d / %d", cur, pages);
    const ImVec2 pa = d.p(404, 267), pb = d.p(444, 291);
    d.dl->AddRectFilled(pa, pb, IM_COL32(255, 255, 255, 60), d.s(12));
    TextCenter(d, Small(), Px(d, 8.5f, 14.f), ImVec2((pa.x + pb.x) * .5f, (pa.y + pb.y) * .5f), IM_COL32_WHITE, buf, true);

    const ImVec2 ga = d.p(452, 260), gb = d.p(490, 298);
    d.dl->AddRectFilled(ga, gb, IM_COL32(255, 255, 255, 75), d.s(9));
    IcoGrid(d.dl, ImVec2((ga.x + gb.x) * .5f, (ga.y + gb.y) * .5f), d.s(9), IM_COL32_WHITE);
    if (Hit("##grid", ga, gb)) ImGui::OpenPopup("##cats");
    PressShade(d, ga, gb, d.s(9));

    const int n = PushWidgetStyle();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 14));
    ImGui::SetNextWindowPos(ImVec2(gb.x, gb.y + 6), ImGuiCond_Always, ImVec2(1, 0));
    if (ImGui::BeginPopup("##cats")) {
        ImGui::TextDisabled("%s", TR("Categories", "Categorias"));
        if (ImGui::Selectable(TR("My features", "Minhas features"), tab == 0 && page == 0)) { tab = 0; page = 0; }
        if (ImGui::Selectable(TR("Settings", "Ajustes"), tab == 0 && page == 1)) { tab = 0; page = 1; }
        if (ImGui::Selectable(TR("Diagnostics", "Diagnóstico"), tab == 1)) tab = 1;
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
    PopWidgetStyle(n);
}

static void DrawBottomNav(const D &d) {
    const Palette P = Pal();
    const ImVec2 a = d.p(44, 850), b = d.p(508, 896);
    d.dl->AddRectFilled(a, b, P.bottom, d.s(14));
    d.dl->AddRect(a, b, Alpha(P.panelBorder, .7f), d.s(14), 0, d.s(1.f));
    const int pages = tab == 0 ? kPages : 1;
    const int cur = tab == 0 ? page : 0;
    const bool canBack = cur > 0, canNext = cur < pages - 1;

    // VOLTAR
    {
        const ImVec2 ba = d.p(52, 856), bb = d.p(156, 890);
        const float al = canBack ? 1.f : .45f;
        d.dl->AddRectFilled(ba, bb, Alpha(P.btnDark, al), d.s(17));
        d.dl->AddRect(ba, bb, Alpha(P.panelBorder, al), d.s(17), 0, d.s(1.f));
        const ImVec2 c = d.p(70, 873);
        d.dl->AddCircleFilled(c, d.s(11), Alpha(IM_COL32(60, 200, 110, 255), al * .35f), 24);
        IcoChevron(d.dl, c, d.s(10), Alpha(IM_COL32(110, 230, 140, 255), al), false, d.s(2.f));
        Text(d, Small(), Px(d, 10.f, 16.f), d.p(88, 865), Alpha(IM_COL32(110, 230, 140, 255), al), TR("BACK", "VOLTAR"), true);
        if (Hit("##back", ba, bb) && canBack) --page;
    }
    // pontos da pagina
    {
        for (int i = 0; i < pages; ++i) {
            const float x = 262 + (i - (pages - 1) * .5f) * 16;
            const bool act = i == cur;
            const ImVec2 pa = d.p(x - (act ? 9 : 3), 863), pb = d.p(x + (act ? 9 : 3), 869);
            d.dl->AddRectFilled(pa, pb, act ? IM_COL32(80, 220, 110, 255) : Alpha(P.sub, .6f), d.s(3));
        }
        char buf[16];
        snprintf(buf, sizeof buf, "%d / %d", cur + 1, pages);
        TextCenter(d, Small(), Px(d, 7.5f, 13.f), d.p(262, 881), P.sub, buf, true);
    }
    // AVANCAR
    {
        const ImVec2 na = d.p(396, 856), nb = d.p(502, 890);
        const float al = canNext ? 1.f : .45f;
        Grad(d.dl, na, nb, IM_COL32(70, 200, 90, 255), IM_COL32(110, 226, 120, 255), d.s(17), false, 0,
             (int) (255 * al));
        Text(d, Small(), Px(d, 10.f, 16.f), d.p(412, 865), Alpha(IM_COL32_WHITE, al), TR("NEXT", "AVANÇAR"), true);
        const ImVec2 c = d.p(484, 873);
        d.dl->AddCircleFilled(c, d.s(12), IM_COL32(255, 255, 255, (int) (70 * al)), 24);
        IcoChevron(d.dl, c, d.s(11), Alpha(IM_COL32_WHITE, al), true, d.s(2.2f));
        if (Hit("##next", na, nb) && canNext) ++page;
    }
}

//----------------------------------------------------------------------------------------------------------------------
// entrada: chame uma vez por frame, dentro do frame ImGui
//----------------------------------------------------------------------------------------------------------------------
static void Draw(float screenW, float screenH) {
    // escala: painel de 480 x 778 unidades, ~88% da largura, sem passar de 92% da altura
    float u = std::min(screenW * .88f / 480.f, screenH * .92f / 778.f);
    u = std::clamp(u, .8f, 2.6f);
    const float bubbleR = 38.f * u / 1.65f + 6.f;

    ImVec2 size;
    if (view == View::Bubble) size = ImVec2(bubbleR * 2.f + 8.f, bubbleR * 2.f + 8.f);
    else if (view == View::Header) size = ImVec2(480.f * u, (218.f - 122.f) * u);
    else size = ImVec2(480.f * u, 778.f * u);

    ImGui::SetNextWindowPos(ImVec2(screenW * .05f, screenH * .12f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1, 1));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    const ImGuiWindowFlags fl = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar |
                                ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground |
                                ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
    const float opacity = std::clamp(StyleVars.menu_opacity, .3f, 1.f);
    dark = StyleVars.menu_dark;
    Lang::cur = std::clamp(StyleVars.language, 0, Lang::Count - 1);
    NightWin::dark = dark;
    NightWin::compact = StyleVars.hud_style == 0;   // as janelas compactas seguem o tema do menu
    // Alpha do estilo: vale para os widgets das paginas (filhos) e popups; as formas desenhadas a mao recebem
    // o mesmo fator no fim (ScaleAlpha), porque ImDrawList nao usa o Alpha do estilo
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, opacity);
    ImGui::Begin("##MainMenu", nullptr, fl);
    ImGui::PopStyleVar(3);
    const int vtx0 = ImGui::GetWindowDrawList()->VtxBuffer.Size;

    // nao deixa o menu sair da tela (ex.: abriu a partir da bolinha perto da borda)
    {
        ImVec2 wp = ImGui::GetWindowPos();
        const ImVec2 cl(std::clamp(wp.x, 0.f, std::max(0.f, screenW - size.x)),
                        std::clamp(wp.y, 0.f, std::max(0.f, screenH - size.y)));
        if (cl.x != wp.x || cl.y != wp.y) ImGui::SetWindowPos(cl);
    }

    D d{ImGui::GetWindowDrawList(), ImGui::GetWindowPos(), u};
    const Palette P = Pal();

    if (view == View::Bubble) {
        const ImVec2 c(d.o.x + size.x * .5f, d.o.y + size.y * .5f);
        const float pulse = .5f + .5f * sinf((float) ImGui::GetTime() * 2.2f);
        d.dl->AddCircleFilled(c, bubbleR + 3.f, IM_COL32(120, 90, 240, (int) (60 + 60 * pulse)), 48);
        Avatar(d, c, bubbleR - 2.f, true);
        ImGui::SetCursorScreenPos(d.o);
        ImGui::InvisibleButton("##bubble", size);
        // arrastar move a bolinha; tocar sem arrastar abre o menu
        if (ImGui::IsItemActivated()) bubbleMoved = false;
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 6.f)) {
            bubbleMoved = true;
            const ImVec2 wp = ImGui::GetWindowPos(), md = ImGui::GetIO().MouseDelta;
            ImGui::SetWindowPos(ImVec2(wp.x + md.x, wp.y + md.y));
        }
        if (ImGui::IsItemDeactivated() && !bubbleMoved) view = View::Full;
    } else {
        const float bottom = view == View::Header ? 218.f : 900.f;
        // painel de fundo
        d.dl->AddRectFilled(ImVec2(d.o.x, d.o.y + d.s(4)), ImVec2(d.o.x + size.x, d.o.y + size.y + d.s(4)),
                            IM_COL32(0, 0, 0, 80), d.s(18));
        d.dl->AddRectFilled(d.o, d.p(516, bottom), P.bg, d.s(18));
        d.dl->AddRect(d.o, d.p(516, bottom), P.bgBorder, d.s(18), 0, d.s(1.3f));

        DrawHeader(d, view == View::Header ? 210.f : 306.f);
        if (view == View::Full) {
            DrawTabs(d);
            DrawCategoryBar(d);
            const ImVec2 ca = d.p(44, 322), cb = d.p(508, 842);
            Grad(d.dl, ca, cb, P.panel0, P.panel1, d.s(16), true);
            d.dl->AddRect(ca, cb, P.panelBorder, d.s(16), 0, d.s(1.f));
            if (tab == 1) DrawInfo(d);
            else if (page == 0) DrawPageMine(d);
            else DrawPageSettings(d);
            DrawBottomNav(d);
        }
    }

    // a janela tem tamanho fixo: um Dummy no fim deixa o ImGui saber ate onde vai o conteudo
    ImGui::SetCursorScreenPos(d.o);
    ImGui::Dummy(ImVec2(1, 1));
    lastPos = ImGui::GetWindowPos();
    lastSize = ImGui::GetWindowSize();
    if (opacity < .999f) {   // ScaleAlpha: multiplica o alfa de tudo que este menu desenhou neste frame
        ImDrawList *dl = ImGui::GetWindowDrawList();
        for (int i = vtx0; i < dl->VtxBuffer.Size; ++i) {
            ImU32 &c = dl->VtxBuffer[i].col;
            const ImU32 a = (ImU32) (((c >> IM_COL32_A_SHIFT) & 0xFF) * opacity);
            c = (c & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
        }
    }
    ImGui::End();
    ImGui::PopStyleVar();   // Alpha
}

} // namespace MainMenu
