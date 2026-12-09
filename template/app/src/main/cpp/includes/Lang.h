//======================================================================================================================
// Lang.h - idioma do mod menu. TR("english", "portugues") devolve o texto do idioma atual.
//   Lang::cur: 0 = English (US, padrao), 1 = Portugues (BR). Salvo em style.json (StyleVars.language) e
//   escolhido em Settings > Language. MainMenu::Draw copia StyleVars.language para Lang::cur a cada frame.
//======================================================================================================================
#pragma once

namespace Lang {
enum : int { EN = 0, PT = 1, Count = 2 };
inline int cur = EN;
inline const char *const kNames[Count] = {"English (US)", "Português (BR)"};
} // namespace Lang

#define TR(en, pt) (Lang::cur == Lang::PT ? (pt) : (en))
