//
// Created by Laughing Muffin on 22.09.2023
//
//======================================================================================================================
#pragma once
//======================================================================================================================
#include <Globals.h>
#include <DrawUtils.h>
#include <Hacks.h>
//======================================================================================================================
using json = nlohmann::json;
//======================================================================================================================
const char *style_list[11] = {
        OBFUSCATE("Classic"),
        OBFUSCATE("Light"),
        OBFUSCATE("Dark Blue"),
        OBFUSCATE("Green & Blue"),
        OBFUSCATE("Dark Red"),
        OBFUSCATE("Deep Dark"),
        OBFUSCATE("Golden Black"),
        OBFUSCATE("Dark Grey"),
        OBFUSCATE("Grey"),
        OBFUSCATE("Soft Dark Red"),
        OBFUSCATE("Steam Half Life")
};
//======================================================================================================================
struct Variables {
    char StylePath[128] = "";
} Vars;
//======================================================================================================================
struct StyleVariables {
    std::string name = OBFUSCATE("style.json");
    int style_selection = 0;
    float menu_opacity = 1.0f;   // opacidade do menu principal (main.h), 0.30..1.00
    bool menu_dark = true;       // tema do menu principal
    int hud_style = 0;           // paineis de batalha: 0 = compactos (chips), 1 = detalhados (NightWin.h)
    int language = 0;            // idioma do menu (Lang.h): 0 = English (US), 1 = Portugues (BR)
} StyleVars;
// if you extend the number of vars remember to declare them here too
// WITH_DEFAULT: um style.json antigo (sem os campos novos) continua carregando, com o valor padrao nos que faltam
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(StyleVariables, name, style_selection, menu_opacity, menu_dark, hud_style, language)

//======================================================================================================================
StyleVariables LoadStyles() {

    // try open file
    FILE *file = fopen(Vars.StylePath, OBFUSCATE("r"));
    if (!file) {
        // return default if not there
        return StyleVars;
    }

    json j;

    // try read file
    try {
        std::ifstream f(Vars.StylePath, std::ifstream::binary);
        f >> j;
        return j.get<StyleVariables>();
    } catch (...) {
        // return default if errors
        return StyleVars;
    }
}

//======================================================================================================================
void SaveStyle(StyleVariables preset) {

    //save or overwrite file
    json j = preset;
    std::ofstream o(Vars.StylePath);
    o << std::setw(4) << j << std::endl;
}

//======================================================================================================================
struct MenuVariables {
    float winWidth = 0.0f;
    float winHeight = 0.0f;
    float winPosWidth = 0.0f;
    float winPosHeight = 0.0f;
    ImVec4 textColor = ImVec4(0.990f, 0.0396f, 0.816f,
                              1.00f); // R G B + GAMMA | Using floats, check readme for picker
    ImVec4 color_red = ImVec4(1.0f, 0.0f, 0.0f, 1.00f); // RED - rgb01(1, 0, 0) | #ff0000
    ImVec4 color_purple = ImVec4(1.0f, 0.0f, 1.0f, 1.00f); // PURPLE - rgb01(1, 0, 1) | #ff00ff
    ImVec4 color_green = ImVec4(0.0f, 1.0f, 0.0f, 1.0f); // GREEN - rgb01(0, 1, 0) | #00ff00
} MenuVars;
//======================================================================================================================
void HelpMarker(const char *desc) {
    ImGui::TextDisabled(OBFUSCATE("(?)"));
    if (ImGui::BeginItemTooltip()) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
        ImGui::TextUnformatted(desc);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

//======================================================================================================================
#include <MenuUI.h>   // aparencia do menu (titulo, abas, controles): edite la
//======================================================================================================================
