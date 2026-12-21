#pragma once
// Persistent configuration for ProbablyStolenMod (%APPDATA%\ProbablyStolenMod\config.ini).
// Safe startup rule: ALL active game-modification toggles default to FALSE.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shlobj.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "i18n_shenkong.h"

namespace sk_mod {

struct Config {
    int uiLang = 0; // 0=简, 1=繁, 2=EN

    // ---- Store & Economy ----
    bool lockCash = false;
    float targetCash = 99999.f;
    float cashDelta = 10000.f;
    float targetWildFavor = 100.f;
    bool lockNoRent = false;
    bool lockNoLoan = false;
    float targetRent = 0.f;
    float targetRentDays = 30.f;
    float targetLoan = 0.f;
    float retailMarkup = 100.f;

    bool autoCleanTrash = false;
    bool keepPowerOn = false;
    bool autoNoVandalism = false;
    bool autoPauseMenu = false;
    float timeScale = 1.f;
    bool instantTypewriter = false;
    bool instantClientMove = false;
    float targetAttract = 200.f;
    float targetDateDay = 1.f;
    float targetDateMonth = 1.f;

    // ---- Clients & Deals ----
    bool bargainAlwaysWin = false;
    bool infiniteClientCash = false;
    bool richWhaleMode = false;
    float buyDiscountPct = 50.f;     // lower = cheaper buying
    float sellMarkupPct = 200.f;     // higher = pricier selling
    bool forceAcceptContraband = false;
    bool blockClientExpose = false;
    bool blockClientReport = false;
    bool shotgunOutlawMode = false;
    bool shotCountsCapture = false;

    // ---- Items & Spawner ----
    float itemEditValue = 1000.f;
    float itemEditCount = 1.f;
    float spawnQty = 1.f;
    int spawnTarget = 0;  // 0=Auto (Front->Back->Bag), 1=Front, 2=Back, 3=Bag
    int spawnQuality = 0; // 0=Best, 1=High, 2=Game Default
    bool spawnShowInternal = false;
    bool spawnAutoAppraise = true;
    bool spawnAutoLaunder = true;
    int spawnCategory = 0;

    // ---- Security & Factions ----
    bool noInspection = false;
    bool lockNoRepLoss = false;
    float targetRepVal = 200.f;
    float targetAppraiserLvl = 5.f;
    float opUnrest = 0.f;
    float opFriendliness = 100.f;
    float opPower = 100.f;

    // ---- Production & Combat ----
    bool lockHealthy = false;
    bool combatGodMode = false;
    bool combatInfAP = false;
    bool autoMachineBoost = false;
    bool autoPurifyWater = false;
    bool autoAppraiseLaunder = false;
    bool autoCareFarmTech = false;
    bool ratRanchGuard = false;
    bool autoRefillUseCount = false;
    bool lockWealthyTraffic = false;

    // ---- Station & Operations ----
    float targetStationOrder = 100.f;
    float targetStationTraffic = 100.f;
    float targetStationHappiness = 100.f;

    // ---- Global Custom Hotkeys (work when menu is closed) ----
    int hkAddCash = 0;
    int hkAppraiseAll = 0;
    int hkLaunderAll = 0;
    int hkClearCrime = 0;
    int hkHealAll = 0;
    int hkTogglePause = 0;
    int hkNextClient = 0;
    int hkInstantArrive = 0;
};

inline Config C;

inline void ResetConfigDefaults() {
    int keepLang = C.uiLang;
    C = Config{};
    C.uiLang = keepLang;
}

inline std::wstring GetConfigPath() {
    wchar_t appData[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring dir;
    if (n > 0 && n < MAX_PATH) {
        dir = std::wstring(appData) + L"\\ProbablyStolenMod";
    } else {
        wchar_t tmp[MAX_PATH]{};
        GetTempPathW(MAX_PATH, tmp);
        dir = std::wstring(tmp) + L"shenkong";
    }
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir + L"\\config.ini";
}

inline void WriteIniInt(const wchar_t* path, const wchar_t* sec, const wchar_t* key, int v) {
    wchar_t b[32];
    swprintf(b, 32, L"%d", v);
    WritePrivateProfileStringW(sec, key, b, path);
}
inline void WriteIniFloat(const wchar_t* path, const wchar_t* sec, const wchar_t* key, float v) {
    wchar_t b[48];
    swprintf(b, 48, L"%.3f", v);
    WritePrivateProfileStringW(sec, key, b, path);
}
inline int ReadIniInt(const wchar_t* path, const wchar_t* sec, const wchar_t* key, int def) {
    return (int)GetPrivateProfileIntW(sec, key, def, path);
}
inline float ReadIniFloat(const wchar_t* path, const wchar_t* sec, const wchar_t* key, float def) {
    wchar_t d[48], b[64];
    swprintf(d, 48, L"%.3f", def);
    GetPrivateProfileStringW(sec, key, d, b, 64, path);
    wchar_t* end = nullptr;
    double v = wcstod(b, &end);
    return (end != b) ? (float)v : def;
}

inline bool SaveConfig() {
    std::wstring p = GetConfigPath();
    const wchar_t* f = p.c_str();
    WriteIniInt(f, L"UI", L"lang", C.uiLang);
    WriteIniInt(f, L"UI", L"autoPauseMenu", C.autoPauseMenu ? 1 : 0);

    WriteIniFloat(f, L"Economy", L"targetCash", C.targetCash);
    WriteIniFloat(f, L"Economy", L"cashDelta", C.cashDelta);
    WriteIniFloat(f, L"Economy", L"targetWildFavor", C.targetWildFavor);
    WriteIniFloat(f, L"Economy", L"targetRent", C.targetRent);
    WriteIniFloat(f, L"Economy", L"targetRentDays", C.targetRentDays);
    WriteIniFloat(f, L"Economy", L"targetLoan", C.targetLoan);
    WriteIniFloat(f, L"Economy", L"retailMarkup", C.retailMarkup);
    WriteIniFloat(f, L"Economy", L"timeScale", C.timeScale);
    WriteIniFloat(f, L"Economy", L"targetAttract", C.targetAttract);

    WriteIniFloat(f, L"Clients", L"buyDiscountPct", C.buyDiscountPct);
    WriteIniFloat(f, L"Clients", L"sellMarkupPct", C.sellMarkupPct);

    WriteIniFloat(f, L"Items", L"itemEditValue", C.itemEditValue);
    WriteIniFloat(f, L"Items", L"itemEditCount", C.itemEditCount);
    WriteIniFloat(f, L"Items", L"spawnQty", C.spawnQty);
    WriteIniInt(f, L"Items", L"spawnTarget", C.spawnTarget);
    WriteIniInt(f, L"Items", L"spawnQuality", C.spawnQuality);
    WriteIniInt(f, L"Items", L"spawnAutoAppraise", C.spawnAutoAppraise ? 1 : 0);
    WriteIniInt(f, L"Items", L"spawnAutoLaunder", C.spawnAutoLaunder ? 1 : 0);
    WriteIniInt(f, L"Items", L"spawnShowInternal", C.spawnShowInternal ? 1 : 0);

    WriteIniFloat(f, L"Factions", L"targetRepVal", C.targetRepVal);
    WriteIniFloat(f, L"Factions", L"targetAppraiserLvl", C.targetAppraiserLvl);

    WriteIniInt(f, L"Hotkeys", L"hkAddCash", C.hkAddCash);
    WriteIniInt(f, L"Hotkeys", L"hkAppraiseAll", C.hkAppraiseAll);
    WriteIniInt(f, L"Hotkeys", L"hkLaunderAll", C.hkLaunderAll);
    WriteIniInt(f, L"Hotkeys", L"hkClearCrime", C.hkClearCrime);
    WriteIniInt(f, L"Hotkeys", L"hkHealAll", C.hkHealAll);
    WriteIniInt(f, L"Hotkeys", L"hkTogglePause", C.hkTogglePause);
    WriteIniInt(f, L"Hotkeys", L"hkNextClient", C.hkNextClient);
    WriteIniInt(f, L"Hotkeys", L"hkInstantArrive", C.hkInstantArrive);
    return true;
}

inline bool LoadConfig() {
    std::wstring p = GetConfigPath();
    if (GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
    const wchar_t* f = p.c_str();
    C.uiLang = ReadIniInt(f, L"UI", L"lang", 0);
    if (C.uiLang < 0 || C.uiLang > 2) C.uiLang = 0;
    g_uiLangRef = C.uiLang;
    C.autoPauseMenu = ReadIniInt(f, L"UI", L"autoPauseMenu", 0) != 0;

    C.targetCash = ReadIniFloat(f, L"Economy", L"targetCash", 99999.f);
    C.cashDelta = ReadIniFloat(f, L"Economy", L"cashDelta", 10000.f);
    C.targetWildFavor = ReadIniFloat(f, L"Economy", L"targetWildFavor", 100.f);
    C.targetRent = ReadIniFloat(f, L"Economy", L"targetRent", 0.f);
    C.targetRentDays = ReadIniFloat(f, L"Economy", L"targetRentDays", 30.f);
    C.targetLoan = ReadIniFloat(f, L"Economy", L"targetLoan", 0.f);
    C.retailMarkup = ReadIniFloat(f, L"Economy", L"retailMarkup", 100.f);
    C.timeScale = ReadIniFloat(f, L"Economy", L"timeScale", 1.f);
    if (C.timeScale < 0.25f || C.timeScale > 5.f) C.timeScale = 1.f;
    C.targetAttract = ReadIniFloat(f, L"Economy", L"targetAttract", 200.f);

    C.buyDiscountPct = ReadIniFloat(f, L"Clients", L"buyDiscountPct", 50.f);
    C.sellMarkupPct = ReadIniFloat(f, L"Clients", L"sellMarkupPct", 200.f);

    C.itemEditValue = ReadIniFloat(f, L"Items", L"itemEditValue", 1000.f);
    C.itemEditCount = ReadIniFloat(f, L"Items", L"itemEditCount", 1.f);
    C.spawnQty = ReadIniFloat(f, L"Items", L"spawnQty", 1.f);
    C.spawnTarget = ReadIniInt(f, L"Items", L"spawnTarget", 0);
    if (C.spawnTarget < 0 || C.spawnTarget > 3) C.spawnTarget = 0;
    C.spawnQuality = ReadIniInt(f, L"Items", L"spawnQuality", 0);
    if (C.spawnQuality < 0 || C.spawnQuality > 2) C.spawnQuality = 0;
    C.spawnAutoAppraise = ReadIniInt(f, L"Items", L"spawnAutoAppraise", 1) != 0;
    C.spawnAutoLaunder = ReadIniInt(f, L"Items", L"spawnAutoLaunder", 1) != 0;
    C.spawnShowInternal = ReadIniInt(f, L"Items", L"spawnShowInternal", 0) != 0;

    C.targetRepVal = ReadIniFloat(f, L"Factions", L"targetRepVal", 200.f);
    if (C.targetRepVal < -200.f) C.targetRepVal = -200.f;
    if (C.targetRepVal > 200.f) C.targetRepVal = 200.f;
    C.targetAppraiserLvl = ReadIniFloat(f, L"Factions", L"targetAppraiserLvl", 5.f);

    C.hkAddCash = ReadIniInt(f, L"Hotkeys", L"hkAddCash", 0);
    C.hkAppraiseAll = ReadIniInt(f, L"Hotkeys", L"hkAppraiseAll", 0);
    C.hkLaunderAll = ReadIniInt(f, L"Hotkeys", L"hkLaunderAll", 0);
    C.hkClearCrime = ReadIniInt(f, L"Hotkeys", L"hkClearCrime", 0);
    C.hkHealAll = ReadIniInt(f, L"Hotkeys", L"hkHealAll", 0);
    C.hkTogglePause = ReadIniInt(f, L"Hotkeys", L"hkTogglePause", 0);
    C.hkNextClient = ReadIniInt(f, L"Hotkeys", L"hkNextClient", 0);
    C.hkInstantArrive = ReadIniInt(f, L"Hotkeys", L"hkInstantArrive", 0);
    return true;
}

inline bool DeleteConfig() {
    std::wstring p = GetConfigPath();
    if (GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
    return DeleteFileW(p.c_str()) != 0;
}

} // namespace sk_mod
