//
// MenuUI.h - SEUS CONTROLES do menu. O menu principal (Lycoris: cabecalho, paginas, cards) fica em main.h.
//   DrawMods()            -> aparece em Settings > Other (opcoes que NAO sao de batalha)
//   ModsBattleCards()     -> no Mods.h: features de batalha viram cards na pagina MY FEATURES
//
// Receita rapida (cole dentro de DrawMods()):
//   ImGui::Checkbox("Ligar exemplo 1", &ligar_exemplo_1);                 // liga/desliga uma variavel bool (de Mods.h)
//   ImGui::SliderInt("Valor", &valor_exemplo_2, 0, 9999);                 // slider de int   (SliderFloat para float)
//   if (ImGui::Button("Meu botao", ImVec2(0, 60))) { /* acao */ }         // botao (largura 0 = automatica)
//   ImGui::SeparatorText("Secao");                                        // titulo de secao
//   ImGui::TextColored(ImVec4(0, 1, 0, 1), "texto verde");                // texto colorido (R,G,B,A de 0 a 1)
//   ImGui::SameLine();                                                    // proximo item na mesma linha
//======================================================================================================================
#pragma once
//======================================================================================================================
#include <Globals.h>
//======================================================================================================================
// Titulo da janela do menu (padrao: "<Jogo> - Mod Menu", vindo do GameConfig.h)
#define MENU_TITLE GAME_MENU_TITLE
// #define MENU_TITLE "Meu Menu v1"

//======================================================================================================================
// Settings > Other: os SEUS controles (use TR("english", "portugues") para traduzir)
//======================================================================================================================
static void DrawMods() {
    // Exemplo (as variaveis vem do exemplo de Mods.h: descomente os dois):
    // ImGui::SeparatorText("Exemplo");
    // ImGui::Checkbox("Ligar exemplo 1", &ligar_exemplo_1);
    // ImGui::SliderInt("Valor", &valor_exemplo_2, 0, 9999);
}

//======================================================================================================================
// Aba "Estilo": escolher o tema do ImGui (salvo no aparelho)
//======================================================================================================================
[[maybe_unused]] static void DrawStyleEditor() {
    ImGui::Spacing();
    ImGui::Text(OBFUSCATE("Tema do menu"));
    ImGui::Combo(OBFUSCATE("##Default Style Picker"), &StyleVars.style_selection, style_list,
                 IM_ARRAYSIZE(style_list), 15);
    ImGui::Spacing();
    if (ImGui::Button(OBFUSCATE("Salvar"), ImVec2(170, 50))) {
        SaveStyle(StyleVars);
    }
}

//======================================================================================================================
// Menu principal desenhado a mao (cards, abas, paginas, idioma, opacidade): main.h. O Natives.h chama MainMenu::Draw().
//======================================================================================================================
#include <main.h>
