#pragma once
// Trilingual UI helper (Simplified Chinese / Traditional Chinese / English)

namespace sk_mod {

inline int g_uiLangRef = 0; // 0=简, 1=繁, 2=EN

inline const wchar_t* T(const wchar_t* sc, const wchar_t* tc, const wchar_t* en) {
    if (g_uiLangRef == 1) return tc ? tc : sc;
    if (g_uiLangRef == 2) return en ? en : sc;
    return sc;
}

} // namespace sk_mod
