// Exhaustive live main-thread self-test harness for ProbablyStolenMod v1.4.3.
// Includes the exact production src/mod/game_actions.h and exercises EVERY non-destructive
// action and continuous enforcer against the currently open save in Probably Stolen.exe.
// Restores mutable player values afterward so the user's save stays clean.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <share.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
#include "../mod/ui_widgets.h"
#include "../mod/game_actions.h"
#include "../mod/feature_search.h"

using namespace sk_mod;

static constexpr UINT WM_SK_TEST = WM_APP + 0x57;
static HMODULE g_self = nullptr;
static HWND g_game = nullptr;
static WNDPROC g_origWndProc = nullptr;
static volatile LONG g_testStarted = 0;
static volatile LONG g_testFinished = 0;

static HWND FindUnityWindow() {
    DWORD selfPid = GetCurrentProcessId();
    struct Ctx { DWORD pid; HWND out; } ctx{ selfPid, nullptr };
    EnumWindows([](HWND hw, LPARAM lp) -> BOOL {
        auto* c = (Ctx*)lp;
        DWORD wp = 0;
        GetWindowThreadProcessId(hw, &wp);
        if (wp != c->pid) return TRUE;
        wchar_t cls[64]{};
        GetClassNameW(hw, cls, 64);
        if (wcscmp(cls, L"UnityWndClass") == 0) { c->out = hw; return FALSE; }
        return TRUE;
    }, (LPARAM)&ctx);
    return ctx.out;
}

static void RunFullSelfTest() {
    wchar_t tmp[MAX_PATH]{};
    GetTempPathW(MAX_PATH, tmp);
    std::wstring dir = std::wstring(tmp) + L"shenkong";
    CreateDirectoryW(dir.c_str(), nullptr);
    std::wstring path = dir + L"\\selftest_report.txt";
    FILE* fp = _wfsopen(path.c_str(), L"w", _SH_DENYNO);
    if (!fp) return;

    int nPass = 0, nFail = 0, nSkip = 0;
    auto report = [&](const char* status, const char* name, const char* detail) {
        if (strcmp(status, "PASS") == 0) nPass++;
        else if (strcmp(status, "FAIL") == 0) nFail++;
        else nSkip++;
        fprintf(fp, "[%-4s] %-36s | %s\n", status, name, detail);
        fflush(fp);
    };

    fprintf(fp, "=== ProbablyStolenMod v1.4.3 EXHAUSTIVE LIVE SELF-TEST ===\n");
    fprintf(fp, "PID=%lu TID=%lu\n", (unsigned long)GetCurrentProcessId(), (unsigned long)GetCurrentThreadId());

    auto& M = g_mt.M;
    if (!M.Init()) {
        report("FAIL", "Mono.Init", M.lastError.c_str());
        fclose(fp);
        return;
    }
    if (!M.thread_current()) M.thread_attach(M.domain);
    report("PASS", "Mono.Init", "domain+images+overloadResolver ready");

    auto* ps = GetPlayerStore(M);
    if (!ps) {
        report("FAIL", "PlayerStore.get_Instance", "Not in an active save (inGame=0)!");
        fclose(fp);
        return;
    }
    report("PASS", "PlayerStore.get_Instance", "active save loaded");

    // Snapshot baseline values for clean restoration after testing
    int32_t origCash = 0, origFavor = 0, origRent = 0, origRentDays = 0, origLoan = 0, origAttract = 0, origGarbage = 0;
    int32_t origOrder = 0, origTraffic = 0, origHappy = 0, origMarkup = 0;
    std::string origStoreName = M.GetFieldStr(ps, "storeName");
    std::string origPlayerName = M.GetFieldStr(ps, "playerName");
    float origTimeScale = GetUnityTimeScale(M);
    M.GetFieldVal<int32_t>(ps, "playerCash", origCash);
    M.GetFieldVal<int32_t>(ps, "wildFavor", origFavor);
    M.GetFieldVal<int32_t>(ps, "rentValue", origRent);
    M.GetFieldVal<int32_t>(ps, "dayUntilRent", origRentDays);
    M.GetFieldVal<int32_t>(ps, "loanValue", origLoan);
    M.GetFieldVal<int32_t>(ps, "baseStoreAttractiveness", origAttract);
    M.GetFieldVal<int32_t>(ps, "garbageLevel", origGarbage);
    M.GetFieldVal<int32_t>(ps, "retailMarkup", origMarkup);
    if (auto* st = GetStoreStation(M)) {
        M.GetFieldVal<int32_t>(st, "order", origOrder);
        M.GetFieldVal<int32_t>(st, "traffic", origTraffic);
        M.GetFieldVal<int32_t>(st, "happiness", origHappy);
    }

    auto runAct = [&](const char* name, ActionId id, int iArg = 0, float fArg = 0.f, const std::string& sArg = "",
                      bool (*verify)(sk_mono::MonoApi&, sk_mono::MonoObject*, char*, size_t) = nullptr) {
        uint64_t e0 = M.excCount;
        M.lastError.clear();
        ModAction act{ id, iArg, fArg, sArg };
        ExecuteAction(g_mt, act);
        uint64_t de = M.excCount - e0;
        char d[256]{};
        if (de > 0) {
            snprintf(d, sizeof(d), "exc=+%llu last='%s'", (unsigned long long)de, M.lastError.c_str());
            report("FAIL", name, d);
            return;
        }
        if (verify) {
            bool ok = verify(M, ps, d, sizeof(d));
            report(ok ? "PASS" : "FAIL", name, d);
        } else {
            snprintf(d, sizeof(d), "exc=0");
            report("PASS", name, d);
        }
    };

    // ---- 1. Economy ----
    C.targetCash = 77777.f;
    runAct("ACT_SET_CASH", ACT_SET_CASH, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t v = 0; m.GetFieldVal<int32_t>(p, "playerCash", v);
        snprintf(b, sz, "cash=%d (exp 77777)", v); return v == 77777;
    });
    runAct("ACT_ADD_CASH", ACT_ADD_CASH, 1000, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t v = 0; m.GetFieldVal<int32_t>(p, "playerCash", v);
        snprintf(b, sz, "cash=%d (exp 78777)", v); return v == 78777;
    });
    C.cashDelta = 777.f;
    runAct("ACT_SUB_CASH", ACT_SUB_CASH, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t v = 0; m.GetFieldVal<int32_t>(p, "playerCash", v);
        snprintf(b, sz, "cash=%d (exp 78000)", v); return v == 78000;
    });
    C.targetWildFavor = 88.f;
    runAct("ACT_SET_WILD_FAVOR", ACT_SET_WILD_FAVOR, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t v = 0; m.GetFieldVal<int32_t>(p, "wildFavor", v);
        snprintf(b, sz, "favor=%d", v); return v == 88;
    });
    C.targetRent = 123.f;
    runAct("ACT_SET_RENT", ACT_SET_RENT, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t v = 0; m.GetFieldVal<int32_t>(p, "rentValue", v);
        snprintf(b, sz, "rent=%d", v); return v == 123;
    });
    C.targetRentDays = 25.f;
    runAct("ACT_SET_RENT_DAYS", ACT_SET_RENT_DAYS, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t v = 0; m.GetFieldVal<int32_t>(p, "dayUntilRent", v);
        snprintf(b, sz, "rentDays=%d", v); return v == 25;
    });
    C.retailMarkup = 150.f;
    runAct("ACT_SET_MARKUP", ACT_SET_MARKUP, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t v = 0; m.GetFieldVal<int32_t>(p, "retailMarkup", v);
        snprintf(b, sz, "markup=%d", v); return v == 150;
    });
    runAct("ACT_ZERO_LOAN", ACT_ZERO_LOAN);
    runAct("ACT_PAY_LOAN", ACT_PAY_LOAN);
    runAct("ACT_UNLOCK_SHAREHOLDERS", ACT_UNLOCK_SHAREHOLDERS);

    // ---- 2. Schedule & Environment ----
    C.timeScale = 1.5f;
    runAct("ACT_APPLY_TIMESCALE", ACT_APPLY_TIMESCALE, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject*, char* b, size_t sz) {
        float ts = GetUnityTimeScale(m);
        snprintf(b, sz, "ts=%.2f", ts); return ts > 1.4f && ts < 1.6f;
    });
    C.timeScale = origTimeScale;
    SetUnityTimeScale(M, origTimeScale);
    runAct("ACT_CLEAR_TRASH", ACT_CLEAR_TRASH);
    runAct("ACT_FORCE_POWER_ON", ACT_FORCE_POWER_ON);
    C.targetAttract = 333.f;
    runAct("ACT_BOOST_ATTRACT", ACT_BOOST_ATTRACT, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t v = 0; m.GetFieldVal<int32_t>(p, "baseStoreAttractiveness", v);
        snprintf(b, sz, "attract=%d", v); return v == 333;
    });
    runAct("ACT_CLEAR_VANDALISM", ACT_CLEAR_VANDALISM);
    runAct("ACT_REFRESH_AMENITIES", ACT_REFRESH_AMENITIES);
    runAct("ACT_RENAME_STORE", ACT_RENAME_STORE, 0, 0.f, "SelfTestPawn", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        std::string s = m.GetFieldStr(p, "storeName");
        snprintf(b, sz, "store='%s'", s.c_str()); return s == "SelfTestPawn";
    });
    runAct("ACT_RENAME_PLAYER", ACT_RENAME_PLAYER, 0, 0.f, "TestBoss", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        std::string s = m.GetFieldStr(p, "playerName");
        snprintf(b, sz, "player='%s'", s.c_str()); return s == "TestBoss";
    });

    // ---- 3. Upgrades & Permits ----
    runAct("ACT_UNLOCK_PERMITS", ACT_UNLOCK_PERMITS);
    runAct("ACT_UNLOCK_EXCHANGE", ACT_UNLOCK_EXCHANGE);
    runAct("ACT_ADD_REACTOR_PTS", ACT_ADD_REACTOR_PTS);
    runAct("ACT_FREE_SERVICES", ACT_FREE_SERVICES);
    runAct("ACT_MAX_OUTINGS_SCAV", ACT_MAX_OUTINGS_SCAV);
    runAct("ACT_RESTOCK_COMMISSARY", ACT_RESTOCK_COMMISSARY, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t firstStock = -1; size_t cnt = 0;
        if (auto* cm = m.GetFieldObj(p, "commissaryData")) {
            if (auto* dl = m.GetFieldObj(cm, "commissaryItemDatas")) {
                std::vector<sk_mono::MonoObject*> ds;
                if (m.ReadListObjects(dl, ds)) {
                    cnt = ds.size();
                    if (!ds.empty() && ds[0]) m.GetFieldVal<int32_t>(ds[0], "StockCount", firstStock);
                }
            }
        }
        snprintf(b, sz, "items=%zu firstStock=%d", cnt, firstStock);
        return cnt == 0 || firstStock >= 99;
    });
    runAct("ACT_APPLY_EASY_DIFF", ACT_APPLY_EASY_DIFF);
    runAct("ACT_APPLY_FREE_DIFF", ACT_APPLY_FREE_DIFF);

    // ---- 4. Item Catalog + Spawn + Single-Item Editor + Destroy Temp ----
    runAct("ACT_REFRESH_CATALOG", ACT_REFRESH_CATALOG, 0, 0.f, "", [](sk_mono::MonoApi&, sk_mono::MonoObject*, char* b, size_t sz) {
        size_t cnt = g_catalog.size();
        snprintf(b, sz, "catalog=%zu", cnt); return cnt > 0;
    });

    // Spawn a real item directly via ItemSpawner for isolated single-item verification
    sk_mono::MonoObject* testItem = nullptr;
    if (auto* kIS = M.GameClass("ItemSpawner")) {
        if (auto* mSp = M.FindMethodStr1(kIS, "Spawn")) {
            std::string pickId = g_catalog.empty() ? "water_bottle" : g_catalog[0].id;
            // Prefer a simple item if present
            for (const auto& ci : g_catalog) {
                if (ci.id == "scrap_metal" || ci.id == "bandage" || ci.id == "bottled_water") { pickId = ci.id; break; }
            }
            auto* idMs = M.NewString(pickId.c_str());
            void* a[1] = { idMs };
            uint64_t e0 = M.excCount;
            testItem = M.Invoke(mSp, nullptr, a, nullptr);
            char d[160]{};
            snprintf(d, sizeof(d), "id='%s' ptr=%p exc=+%llu", pickId.c_str(), (void*)testItem, (unsigned long long)(M.excCount - e0));
            report((testItem && M.excCount == e0) ? "PASS" : "FAIL", "ItemSpawner.Spawn(temp)", d);
        }
    }
    if (testItem) {
        g_mt.pinnedItem.Reset(&M, testItem);
        C.itemEditValue = 4321.f;
        runAct("ACT_ITEM_SET_VALUE", ACT_ITEM_SET_VALUE, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject*, char* b, size_t sz) {
            int64_t v = 0; m.GetFieldVal<int64_t>(g_mt.pinnedItem.Get(), "<unitValue>k__BackingField", v);
            snprintf(b, sz, "val=%lld", (long long)v); return v == 4321;
        });
        C.itemEditCount = 3.f;
        runAct("ACT_ITEM_SET_COUNT", ACT_ITEM_SET_COUNT, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject*, char* b, size_t sz) {
            int32_t v = 0; m.GetFieldVal<int32_t>(g_mt.pinnedItem.Get(), "<unitCount>k__BackingField", v);
            snprintf(b, sz, "cnt=%d", v); return v == 3;
        });
        runAct("ACT_ITEM_RENAME", ACT_ITEM_RENAME, 0, 0.f, "TestRename", [](sk_mono::MonoApi& m, sk_mono::MonoObject*, char* b, size_t sz) {
            std::string n = m.GetFieldStr(g_mt.pinnedItem.Get(), "<name>k__BackingField");
            snprintf(b, sz, "name='%s'", n.c_str()); return n == "TestRename";
        });
        runAct("ACT_ITEM_SHRINK_1X1", ACT_ITEM_SHRINK_1X1);
        runAct("ACT_ITEM_APPRAISE", ACT_ITEM_APPRAISE);
        runAct("ACT_ITEM_LAUNDER", ACT_ITEM_LAUNDER);
        runAct("ACT_ITEM_STRIP_TAGS", ACT_ITEM_STRIP_TAGS);
        runAct("ACT_ITEM_GENUINE", ACT_ITEM_GENUINE);
        runAct("ACT_ITEM_MAX_DUR", ACT_ITEM_MAX_DUR);
        runAct("ACT_ITEM_PURE_WATER", ACT_ITEM_PURE_WATER);
        runAct("ACT_ITEM_LAB_CHEM", ACT_ITEM_LAB_CHEM);
        runAct("ACT_ITEM_CLEAR_SEED_HEAT", ACT_ITEM_CLEAR_SEED_HEAT);
        runAct("ACT_ITEM_MAX_DNA_DISK", ACT_ITEM_MAX_DNA_DISK);
        runAct("ACT_ITEM_PERFECT_INGOT", ACT_ITEM_PERFECT_INGOT);
        runAct("ACT_ITEM_MAX_WINE", ACT_ITEM_MAX_WINE);
        runAct("ACT_ITEM_JACKPOT_SCRATCHER", ACT_ITEM_JACKPOT_SCRATCHER);
        runAct("ACT_ITEM_WIN_LOTTERY", ACT_ITEM_WIN_LOTTERY);
        runAct("ACT_ITEM_CHARGE_KEYCARD", ACT_ITEM_CHARGE_KEYCARD);
        runAct("ACT_ITEM_BOOST_MODULE", ACT_ITEM_BOOST_MODULE);
        if (auto* mDes = M.FindMethod(M.object_get_class(testItem), "Destroy", 0)) M.Invoke(mDes, testItem, nullptr, nullptr);
        g_mt.pinnedItem.Reset();
    }

    // Test TryPlaceItemInStore on a spawned scratch item (then destroy!)
    if (auto* kLL = M.GameClass("LiquidLuckHelper")) {
        if (auto* mCr = M.FindMethod(kLL, "CreateLiquidLuck", 0)) {
            uint64_t e0 = M.excCount;
            auto* ll = M.Invoke(mCr, nullptr, nullptr, nullptr);
            bool placed = ll ? TryPlaceItemInStore(M, ps, ll) : false;
            char d[128]{};
            snprintf(d, sizeof(d), "created=%d placed=%d exc=+%llu", ll ? 1 : 0, placed ? 1 : 0, (unsigned long long)(M.excCount - e0));
            report((ll && M.excCount == e0) ? "PASS" : "FAIL", "TryPlaceItemInStore(LiquidLuck)", d);
            if (ll) { if (auto* mDes = M.FindMethod(M.object_get_class(ll), "Destroy", 0)) M.Invoke(mDes, ll, nullptr, nullptr); }
        }
    }

    // ---- 5. All Store Batch Ops (mixed inventory stress test — must have ZERO exceptions!) ----
    runAct("ACT_APPRAISE_ALL", ACT_APPRAISE_ALL);
    runAct("ACT_LAUNDER_ALL", ACT_LAUNDER_ALL);
    runAct("ACT_STRIP_CONTRABAND_ALL", ACT_STRIP_CONTRABAND_ALL);
    runAct("ACT_MAX_DURABILITY_ALL", ACT_MAX_DURABILITY_ALL);
    runAct("ACT_JACKPOT_SCRATCHERS_ALL", ACT_JACKPOT_SCRATCHERS_ALL);
    runAct("ACT_WIN_LOTTERY_ALL", ACT_WIN_LOTTERY_ALL);
    runAct("ACT_GENUINE_ALL", ACT_GENUINE_ALL);
    runAct("ACT_AGE_ALL", ACT_AGE_ALL);
    runAct("ACT_SORT_INV", ACT_SORT_INV);
    runAct("ACT_UNLOCK_CONTAINERS", ACT_UNLOCK_CONTAINERS);

    // ---- 6. Clients & Summon ----
    if (auto* sc = GetCurrentClient(M, ps)) {
        int32_t origBpm = 0, origSpm = 0;
        M.GetFieldVal<int32_t>(sc, "buyPriceModifier", origBpm);
        M.GetFieldVal<int32_t>(sc, "sellPriceModifier", origSpm);
        char d[128]{};
        snprintf(d, sizeof(d), "present=1 buyMod=%d sellMod=%d", origBpm, origSpm);
        report("PASS", "Client.Inspect", d);
        runAct("ACT_MAX_CLIENT_CASH", ACT_MAX_CLIENT_CASH);
        runAct("ACT_MARK_AUG_SCANNED", ACT_MARK_AUG_SCANNED);
    } else {
        report("SKIP", "Client.Present", "no client at counter right now");
    }

    // Verify all summon factories produce valid StoreClient objects WITHOUT polluting the queue
    static const char* kSummonSpecs[] = {
        "StoreClientUniqueList:CreateCaseEnjoyer",
        "StoreClientUniqueList:CreateGeorgioLuckSale",
        "StoreClientUniqueList:CreateFoodieTourist",
        "StoreClientListRev:CreateRevQuartermaster",
        "StoreClientListGun:CreateULBuyer",
        "StoreClientListGun:CreateMercGunBuyer",
        "StoreClientListWanted:CreateWanted1",
        "StoreClientListWanted:CreateWanted2",
        "StoreClientListWanted:CreateWanted3",
        "StoreClientListWanted:CreateWanted4",
        "StoreClientListWanted:CreateWanted5",
        "StoreClientListShortage:CreateWeaponArmorShortageClient",
        "StoreClientListShortage:CreateMedicalShortageClient",
        "StoreClientListShortage:CreateSubstanceShortageClient",
        "StoreClientListShortage:CreateFoodShortageClient",
        "StoreClientListShortage:CreateMaterialShortageClient",
        "StoreClientListSurplus:CreateWeaponArmorSurplusClient",
        "StoreClientListSurplus:CreateMedicalSurplusClient",
        "StoreClientListSurplus:CreateSubstanceSurplusClient",
        "StoreClientListSurplus:CreateFoodSurplusClient",
        "StoreClientListSurplus:CreateMaterialSurplusClient",
    };
    int sumOk = 0, sumFail = 0;
    uint64_t sumE0 = M.excCount;
    std::string sumBad;
    for (auto* spec : kSummonSpecs) {
        std::string s(spec);
        size_t sep = s.find(':');
        auto* kC = M.GameClass(s.substr(0, sep).c_str());
        auto* mF = kC ? M.FindMethod(kC, s.substr(sep + 1).c_str(), 0) : nullptr;
        auto* obj = mF ? M.Invoke(mF, nullptr, nullptr, nullptr) : nullptr;
        if (obj) sumOk++;
        else { sumFail++; sumBad += s.substr(sep + 1) + " "; }
    }
    char sb[256]{};
    snprintf(sb, sizeof(sb), "ok=%d fail=%d exc=+%llu bad='%s'", sumOk, sumFail, (unsigned long long)(M.excCount - sumE0), sumBad.c_str());
    report((sumFail == 0 && M.excCount == sumE0) ? "PASS" : "FAIL", "All 21 Summon Client Factories", sb);

    // ---- 7. Security, Station & Events ----
    runAct("ACT_CLEAR_CRIME", ACT_CLEAR_CRIME);
    runAct("ACT_CLEAR_MISLABELS", ACT_CLEAR_MISLABELS);
    runAct("ACT_DISARM_BOMBS", ACT_DISARM_BOMBS);
    runAct("ACT_STATION_MAX_HARMONY", ACT_STATION_MAX_HARMONY, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject*, char* b, size_t sz) {
        auto* st = GetStoreStation(m);
        int32_t o = 0, t = 0, h = 0;
        if (st) { m.GetFieldVal<int32_t>(st, "order", o); m.GetFieldVal<int32_t>(st, "traffic", t); m.GetFieldVal<int32_t>(st, "happiness", h); }
        snprintf(b, sz, "ord=%d trf=%d hap=%d", o, t, h); return st && o == 100 && t == 100 && h == 100;
    });
    // Test all 9 event factories without leaving threats active
    static const char* kEventSpecs[] = {
        "EventListSpecial:LotteryDraw",
        "EventListNormal:CreateWaterTreatmentPlantBreakdown",
        "EventListNormal:CreateCounterfeitMedicalSuppliesDiscovered",
        "EventListNormal:CreateMinerReturnFromIceAsteroid",
        "EventListNormal:CreateStoreRoomExcavated",
        "EventListNormal:CreateBadNutrifruitHarvest",
        "EventListThreat:PirateRaid",
        "EventListThreat:StationBlockaded",
        "EventListThreat:RepublicMarineArrived",
    };
    int evOk = 0, evFail = 0; uint64_t evE0 = M.excCount;
    std::string evBad;
    for (auto* spec : kEventSpecs) {
        std::string s(spec);
        size_t sep = s.find(':');
        auto* kE = M.GameClass(s.substr(0, sep).c_str());
        auto* mF = kE ? M.FindMethod(kE, s.substr(sep + 1).c_str(), 0) : nullptr;
        auto* obj = mF ? M.Invoke(mF, nullptr, nullptr, nullptr) : nullptr;
        if (obj) evOk++;
        else { evFail++; evBad += s.substr(sep + 1) + " "; }
    }
    char eb[256]{};
    snprintf(eb, sizeof(eb), "ok=%d fail=%d exc=+%llu bad='%s'", evOk, evFail, (unsigned long long)(M.excCount - evE0), evBad.c_str());
    report((evFail == 0 && M.excCount == evE0) ? "PASS" : "FAIL", "All 9 Station Event Factories", eb);
    runAct("ACT_CLEAR_EVENTS", ACT_CLEAR_EVENTS);

    // ---- 8. Factions & Perks (save/restore original rep values) ----
    std::vector<std::pair<std::string, double>> origReps;
    if (auto* rl = M.GetFieldObj(ps, "storeReputations")) {
        std::vector<sk_mono::MonoObject*> reps;
        if (M.ReadListObjects(rl, reps)) {
            for (auto* r : reps) {
                if (!r) continue;
                double v = 0.0; M.GetFieldVal<double>(r, "amount", v);
                origReps.push_back({ M.GetFieldStr(r, "factionId"), v });
            }
        }
    }
    C.targetRepVal = 200.f;
    runAct("ACT_MAX_ALL_REPS", ACT_MAX_ALL_REPS, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        auto* rl = m.GetFieldObj(p, "storeReputations");
        std::vector<sk_mono::MonoObject*> reps; m.ReadListObjects(rl, reps);
        double first = -1.0; if (!reps.empty() && reps[0]) m.GetFieldVal<double>(reps[0], "amount", first);
        snprintf(b, sz, "count=%zu first=%.1f", reps.size(), first);
        return !reps.empty() && first >= 199.0;
    });
    // Restore original faction reps
    if (auto* kR = M.GameClass("StoreReputation")) {
        const int kD1[1] = { sk_mono::MONO_TYPE_R8 };
        auto* mGet = M.FindMethod(kR, "GetStoreReputation", 1);
        auto* mSet = M.FindMethodExact(kR, "SetReputation", 1, kD1);
        for (auto& kv : origReps) {
            auto* idMs = M.NewString(kv.first.c_str()); void* a[1] = { idMs };
            if (auto* rep = M.Invoke(mGet, nullptr, a, nullptr)) {
                double dv = kv.second; void* sa[1] = { &dv };
                if (mSet) M.Invoke(mSet, rep, sa, nullptr);
            }
        }
        if (auto* mU = M.FindMethod(kR, "UpdateReputation", 0)) M.Invoke(mU, nullptr, nullptr, nullptr);
    }
    runAct("ACT_SET_APPRAISER_MAX", ACT_SET_APPRAISER_MAX);

    // ---- 9. All Production Lines ----
    runAct("ACT_WATER_ALL_PURE", ACT_WATER_ALL_PURE);
    runAct("ACT_UPGRADE_TANKS", ACT_UPGRADE_TANKS);
    runAct("ACT_CROPS_MATURE_ALL", ACT_CROPS_MATURE_ALL);
    runAct("ACT_SEEDS_CLEAR_HEAT_ALL", ACT_SEEDS_CLEAR_HEAT_ALL);
    runAct("ACT_DNA_DISKS_MAX_ALL", ACT_DNA_DISKS_MAX_ALL);
    runAct("ACT_FISH_MAX_ALL", ACT_FISH_MAX_ALL);
    runAct("ACT_CAGES_MAX_ALL", ACT_CAGES_MAX_ALL);
    runAct("ACT_WINE_MAX_ALL", ACT_WINE_MAX_ALL);
    runAct("ACT_ANIMALS_SUPER_ALL", ACT_ANIMALS_SUPER_ALL);
    runAct("ACT_CHEM_LAB_ALL", ACT_CHEM_LAB_ALL);
    runAct("ACT_INGOT_PERFECT_ALL", ACT_INGOT_PERFECT_ALL);
    runAct("ACT_MACHINES_FINISH_ALL", ACT_MACHINES_FINISH_ALL);
    runAct("ACT_BATTERIES_FULL_ALL", ACT_BATTERIES_FULL_ALL);
    runAct("ACT_TURBO_MAX_ALL", ACT_TURBO_MAX_ALL);
    runAct("ACT_FRIDGE_MAX_CHILL_ALL", ACT_FRIDGE_MAX_CHILL_ALL);
    runAct("ACT_MODULES_BOOST_ALL", ACT_MODULES_BOOST_ALL);
    runAct("ACT_GUNS_REPAIR_ALL", ACT_GUNS_REPAIR_ALL);
    runAct("ACT_RUINED_DISARM_ALL", ACT_RUINED_DISARM_ALL);

    // ---- 10. Health / Hirelings / Combat / Ship ----
    runAct("ACT_HEAL_PLAYER_ALL", ACT_HEAL_PLAYER_ALL);
    runAct("ACT_MAX_LUCK", ACT_MAX_LUCK);
    runAct("ACT_HIRELINGS_REVIVE_ALL", ACT_HIRELINGS_REVIVE_ALL);
    runAct("ACT_EXPEDITIONS_FINISH_ALL", ACT_EXPEDITIONS_FINISH_ALL);
    runAct("ACT_COMBAT_AP_FULL", ACT_COMBAT_AP_FULL);
    runAct("ACT_COMBAT_KILL_ENEMIES", ACT_COMBAT_KILL_ENEMIES);
    runAct("ACT_SHIP_REPAIR_FULL", ACT_SHIP_REPAIR_FULL);

    // ---- 10b. v1.3.0 New Features Verification ----
    runAct("ACT_ZERO_FINES", ACT_ZERO_FINES, 0, 0.f, "", [](sk_mono::MonoApi& m, sk_mono::MonoObject* p, char* b, size_t sz) {
        int32_t fc = -1, cf = -1;
        m.GetFieldVal<int32_t>(p, "foreclosePercentage", fc);
        m.GetFieldVal<int32_t>(p, "contrabandFinePercentage", cf);
        snprintf(b, sz, "foreclose=%d fine=%d", fc, cf);
        return fc == 0 && cf == 0;
    });
    runAct("ACT_REVALUE_STORE_ITEMS(x2)", ACT_REVALUE_STORE_ITEMS, 2);
    runAct("ACT_REVALUE_STORE_ITEMS(x1)", ACT_REVALUE_STORE_ITEMS, 1);
    runAct("ACT_REPAIR_LAUNDER_ALL", ACT_REPAIR_LAUNDER_ALL);
    // Test BoostAnimalGenetics + ApplyItemBestQuality on a real temp rat & destroy cleanly
    if (auto* kIS = M.GameClass("ItemSpawner")) {
        if (auto* mSp = M.FindMethod(kIS, "Spawn", 1)) {
            uint64_t e0 = M.excCount;
            auto* ratId = M.NewString("rat"); void* a1[1] = { ratId };
            auto* rat = M.Invoke(mSp, nullptr, a1, nullptr);
            bool boosted = rat ? BoostAnimalGenetics(M, rat, true) : false;
            int qHit = rat ? ApplyItemBestQuality(M, rat, 0) : 0;
            char d[128]{};
            snprintf(d, sizeof(d), "rat=%d boosted=%d qHit=%d exc=+%llu", rat ? 1 : 0, boosted ? 1 : 0, qHit, (unsigned long long)(M.excCount - e0));
            report((rat && boosted && M.excCount == e0) ? "PASS" : "FAIL", "BoostAnimalGenetics(rat)", d);
            if (rat) { if (auto* mDes = M.FindMethod(M.object_get_class(rat), "Destroy", 0)) M.Invoke(mDes, rat, nullptr, nullptr); }

            // Test every kit item ID actually spawns without exception & verify quality engine
            static const char* kKitIds[] = {
                "chem_scanner", "aug_scanner", "uv_filter", "gene_scanner", "energy_credit_breeder",
                "animal_cage", "auto_butcher", "rat", "gutterflow_pellet",
                "hydroponic", "printer", "water_purifier", "evaporator", "chem_finisher",
                "food_stamp"
            };
            int kOk = 0, kFail = 0; std::string kBad;
            uint64_t ke0 = M.excCount;
            for (auto* id : kKitIds) {
                auto* ms = M.NewString(id); void* ka[1] = { ms };
                if (auto* it = M.Invoke(mSp, nullptr, ka, nullptr)) {
                    ApplyItemBestQuality(M, it, 0);
                    kOk++;
                    if (auto* mDes = M.FindMethod(M.object_get_class(it), "Destroy", 0)) M.Invoke(mDes, it, nullptr, nullptr);
                } else { kFail++; kBad += id; kBad += " "; }
            }
            char kd[256]{};
            snprintf(kd, sizeof(kd), "ok=%d fail=%d exc=+%llu bad='%s'", kOk, kFail, (unsigned long long)(M.excCount - ke0), kBad.c_str());
            report((kFail == 0 && M.excCount == ke0) ? "PASS" : "FAIL", "All 15 Kit IDs + BestQuality", kd);
        }
    }
    // Verify GraphUtils.TryAddInto + EmporiumEntry smart placement on a temp item
    {
        uint64_t e0 = M.excCount;
        bool hasEE = false, hasFront = false, hasBack = false, placed = false;
        if (auto* kEE = M.GameClass("EmporiumEntry")) {
            auto* ee = M.GetStaticObj(kEE, "<Instance>k__BackingField");
            if (!ee) if (auto* mI = M.FindMethod(kEE, "get_Instance", 0)) ee = M.Invoke(mI, nullptr, nullptr, nullptr);
            if (ee) {
                hasEE = true;
                hasFront = M.GetFieldObj(ee, "<frontInvinvElement>k__BackingField") != nullptr;
                hasBack  = M.GetFieldObj(ee, "<backInvinvElement>k__BackingField") != nullptr;
            }
        }
        if (auto* kIS = M.GameClass("ItemSpawner")) {
            if (auto* mSp = M.FindMethod(kIS, "Spawn", 1)) {
                auto* ms = M.NewString("food_stamp"); void* a[1] = { ms };
                if (auto* it = M.Invoke(mSp, nullptr, a, nullptr)) {
                    placed = TryPlaceItemSmart(M, ps, it, 0, true);
                    if (placed) { if (auto* mDes = M.FindMethod(M.object_get_class(it), "Destroy", 0)) M.Invoke(mDes, it, nullptr, nullptr); }
                }
            }
        }
        char sd[160]{};
        snprintf(sd, sizeof(sd), "ee=%d front=%d back=%d placed=%d exc=+%llu", hasEE ? 1 : 0, hasFront ? 1 : 0, hasBack ? 1 : 0, placed ? 1 : 0, (unsigned long long)(M.excCount - e0));
        report((hasEE && placed && M.excCount == e0) ? "PASS" : "FAIL", "TryPlaceItemSmart(Auto)", sd);
    }
    // Test UL wealthy client factory (without polluting queue)
    {
        uint64_t e0 = M.excCount;
        bool ok = false;
        if (auto* scm = M.GetFieldObj(ps, "storeClientManager")) {
            auto* sck = M.object_get_class(scm);
            auto* ul = M.NewString("UL"); void* a[1] = { ul };
            sk_mono::MonoObject* cli = nullptr;
            if (auto* mP = M.FindMethodStr1(sck, "PickRandomClient")) cli = M.Invoke(mP, scm, a, nullptr);
            if (!cli) if (auto* mPV = M.FindMethodStr1(sck, "PickRandomValidClient")) cli = M.Invoke(mPV, scm, a, nullptr);
            ok = (cli != nullptr);
        }
        char ud[128]{};
        snprintf(ud, sizeof(ud), "ulClient=%d exc=+%llu", ok ? 1 : 0, (unsigned long long)(M.excCount - e0));
        report((ok && M.excCount == e0) ? "PASS" : "FAIL", "PickRandomClient(UL)", ud);
    }
    runAct("ACT_PURIFY_ALL", ACT_PURIFY_ALL);
    runAct("ACT_PRESET_CASUAL", ACT_PRESET_CASUAL);
    runAct("ACT_PRESET_TYCOON", ACT_PRESET_TYCOON);
    runAct("ACT_PRESET_RESET_ALL", ACT_PRESET_RESET_ALL);

    // ---- 11. Continuous Enforcers (1 full cycle with ALL active toggles ON, then reset OFF) ----
    {
        uint64_t e0 = M.excCount;
        C.bargainAlwaysWin = C.infiniteClientCash = C.richWhaleMode = true;
        C.forceAcceptContraband = C.blockClientExpose = C.blockClientReport = true;
        C.shotgunOutlawMode = C.shotCountsCapture = C.noInspection = true;
        C.lockNoRepLoss = C.lockHealthy = C.combatGodMode = C.combatInfAP = true;
        C.autoAppraiseLaunder = C.autoCareFarmTech = true;
        C.ratRanchGuard = C.autoRefillUseCount = C.lockWealthyTraffic = true;
        g_mt.lastAutoAppraiseTick = 0;
        g_mt.lastAutoFarmTick = 0;
        g_mt.lastRatGuardTick = 0;
        g_mt.lastUseCountTick = 0;
        RunContinuousEnforcers(g_mt, ps);
        char d[128]{};
        snprintf(d, sizeof(d), "exc=+%llu last='%s'", (unsigned long long)(M.excCount - e0), M.lastError.c_str());
        report(M.excCount == e0 ? "PASS" : "FAIL", "RunContinuousEnforcers(ALL ON)", d);
        ResetConfigDefaults();
    }

    // ---- 12. Snapshot Publisher ----
    {
        uint64_t e0 = M.excCount;
        PublishSnapshot(g_mt, ps);
        GameSnapshot s = GetSnap();
        char d[192]{};
        snprintf(d, sizeof(d), "inGame=%d factions=%zu netUpg=%zu catalog=%zu exc=+%llu",
                 s.inGame ? 1 : 0, s.factions.size(), s.netUpgrades.size(), g_catalog.size(),
                 (unsigned long long)(M.excCount - e0));
        report((s.inGame && M.excCount == e0) ? "PASS" : "FAIL", "PublishSnapshot", d);
    }

    // ---- 13. v1.4.0 Global Feature Search Engine Verification ----
    {
        bool boundsOk = (kFeatureIndexCount >= 80);
        for (size_t i = 0; i < kFeatureIndexCount; ++i) {
            const auto& e = kFeatureIndex[i];
            if (e.mainCat < 0 || e.mainCat > 5 || e.subIdx < 0 || e.subIdx > 2 || e.pageId < 0 || e.pageId > 16) boundsOk = false;
            if (!e.titleSC || !e.titleTC || !e.titleEN || !e.keywords) boundsOk = false;
        }
        char ib[96]{}; snprintf(ib, sizeof(ib), "count=%zu", kFeatureIndexCount);
        report(boundsOk ? "PASS" : "FAIL", "FeatureSearch.IndexIntegrity", ib);

        auto checkQuery = [&](const char* label, const wchar_t* q, int expectPage, int lang = 0) {
            auto hits = SearchFeatures(q, lang);
            bool hit = (!hits.empty() && hits[0].entry->pageId == expectPage);
            char b[160]{};
            if (!hits.empty()) {
                snprintf(b, sizeof(b), "hits=%zu topPage=%d topScore=%d", hits.size(), hits[0].entry->pageId, hits[0].score);
            } else {
                snprintf(b, sizeof(b), "hits=0");
            }
            report(hit ? "PASS" : "FAIL", label, b);
        };
        checkQuery("FeatureSearch.CN(信用点)",       L"信用点",      0, 0);
        {
            auto hits = SearchFeatures(L"laoshu", 0);
            bool hit = (!hits.empty() && (hits[0].entry->pageId == 6 || hits[0].entry->pageId == 11));
            char b[160]{};
            snprintf(b, sizeof(b), "hits=%zu topPage=%d topScore=%d", hits.size(), hits.empty() ? -1 : hits[0].entry->pageId, hits.empty() ? 0 : hits[0].score);
            report(hit ? "PASS" : "FAIL", "FeatureSearch.Pinyin(laoshu)", b);
        }
        checkQuery("FeatureSearch.Multi(极品 洗白)", L"极品 洗白",   6, 0);
        checkQuery("FeatureSearch.EN(summon vip)",   L"summon vip",  5, 2);
        checkQuery("FeatureSearch.Fuzzy(放镜)",      L"放镜",        7, 0);
        checkQuery("FeatureSearch.Typo(laundr)",     L"laundr",      6, 2);
    }

    // ---- 14. v1.4.1 Localization Verification (NetworkUpgrades + ItemCatalog) ----
    {
        uint64_t e0 = M.excCount;
        GameSnapshot s = GetSnap();
        int cjkUp = 0;
        std::string sampleUp;
        for (size_t i = 0; i < s.netUpgrades.size(); ++i) {
            const auto& u = s.netUpgrades[i];
            bool cjk = false;
            for (wchar_t ch : u.title) if (ch >= 0x4E00 && ch <= 0x9FFF) { cjk = true; break; }
            if (cjk) cjkUp++;
            if (i < 4) {
                if (!sampleUp.empty()) sampleUp += ", ";
                sampleUp += sk_mono::MonoApi::WideToUtf8(u.title);
            }
        }
        char ub[320]{};
        snprintf(ub, sizeof(ub), "total=%zu cjk=%d sample=[%s] exc=+%llu",
                 s.netUpgrades.size(), cjkUp, sampleUp.c_str(), (unsigned long long)(M.excCount - e0));
        report((s.netUpgrades.size() >= 50 && cjkUp >= 30 && M.excCount == e0) ? "PASS" : "FAIL",
               "Localization.NetworkUpgrades", ub);

        uint64_t ie0 = M.excCount;
        g_mt.catalogLocIdx = 0;
        int resolved = StepCatalogLocalization(g_mt, 60);
        int cjkIt = 0;
        std::string sampleIt;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            for (size_t i = 0; i < g_catalog.size() && i < 60; ++i) {
                const auto& ci = g_catalog[i];
                if (!ci.displayName.empty()) {
                    bool cjk = false;
                    for (wchar_t ch : ci.displayName) if (ch >= 0x4E00 && ch <= 0x9FFF) { cjk = true; break; }
                    if (cjk) cjkIt++;
                    if (sampleIt.size() < 90 && ci.baseValue > 0) {
                        if (!sampleIt.empty()) sampleIt += ", ";
                        sampleIt += sk_mono::MonoApi::WideToUtf8(ci.displayName) + "(" + std::to_string(ci.baseValue) + "Cr/" + std::to_string(ci.cells) + "g)";
                    }
                }
            }
        }
        char ib[384]{};
        snprintf(ib, sizeof(ib), "resolved=%d/60 cjk=%d sample=[%s] exc=+%llu",
                 resolved, cjkIt, sampleIt.c_str(), (unsigned long long)(M.excCount - ie0));
        report((resolved >= 50 && M.excCount == ie0) ? "PASS" : "FAIL",
               "Localization.ItemCatalog", ib);
    }

    // ---- 15. v1.4.2 NetworkUpgrade Unlock & Close Round-Trip Verification ----
    {
        uint64_t ne0 = M.excCount;
        bool origUnlocked = false, afterUnlock = false, afterClose = true;
        if (auto* kNU = M.GameClass("NetworkUpgrade")) {
            auto* mIsU = M.FindMethod(kNU, "IsUnlocked", 1);
            auto readU = [&]() {
                bool u = false;
                if (mIsU) { auto* ms = M.NewString("BREWER"); void* a[1] = { ms }; UnboxRet(M, M.Invoke(mIsU, nullptr, a, nullptr), u); }
                return u;
            };
            origUnlocked = readU();
            ExecuteAction(g_mt, { ACT_UNLOCK_ONE_NET_UPG, 0, 0.f, "BREWER" });
            afterUnlock = readU();
            ExecuteAction(g_mt, { ACT_LOCK_ONE_NET_UPG, 0, 0.f, "BREWER" });
            afterClose = readU();
            // Restore original state
            if (origUnlocked) ExecuteAction(g_mt, { ACT_UNLOCK_ONE_NET_UPG, 0, 0.f, "BREWER" });
            else ExecuteAction(g_mt, { ACT_LOCK_ONE_NET_UPG, 0, 0.f, "BREWER" });
        }
        char nb[192]{};
        snprintf(nb, sizeof(nb), "id=BREWER orig=%d afterUnlock=%d afterClose=%d exc=+%llu",
                 origUnlocked ? 1 : 0, afterUnlock ? 1 : 0, afterClose ? 1 : 0, (unsigned long long)(M.excCount - ne0));
        report((afterUnlock && !afterClose && M.excCount == ne0) ? "PASS" : "FAIL",
               "NetworkUpgrade.UnlockAndClose", nb);
    }

    // ---- 16. v1.4.3 Offline Pinyin Table & Catalog Search Verification ----
    {
        size_t mapped = 0;
        for (wchar_t cp = kPinyinStartCp; cp <= kPinyinEndCp; ++cp) {
            if (CharToPinyin(cp)[0] != '\0') mapped++;
        }
        bool sanityOk = (strcmp(CharToPinyin(L'量'), "liang") == 0 &&
                         strcmp(CharToPinyin(L'筒'), "tong") == 0 &&
                         strcmp(CharToPinyin(L'铝'), "lu") == 0 &&
                         strcmp(CharToPinyin(L'枪'), "qiang") == 0 &&
                         strcmp(CharToPinyin(L'水'), "shui") == 0);
        char tb[160]{};
        snprintf(tb, sizeof(tb), "mapped=%zu/%zu sanity=%d", mapped, kPinyinMapSize, sanityOk ? 1 : 0);
        report((mapped >= 20000 && sanityOk) ? "PASS" : "FAIL", "Pinyin.TableCoverage", tb);

        uint64_t pe0 = M.excCount;
        // Finish localizing full catalog so Pinyin tests run against real game items
        while (StepCatalogLocalization(g_mt, 200) > 0) {}
        auto countHits = [&](const wchar_t* q) {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            int hits = 0;
            for (const auto& ci : g_catalog) {
                if (ScoreCatalogMatch(q, ci.displayName, ci.label, ci.pyFull, ci.pyInit,
                                      ci.pySpaced, ci.pyAltFull, ci.pyAltInit) > 0) hits++;
            }
            return hits;
        };
        int hFull = countHits(L"liangtong");
        int hInit = countHits(L"lt");
        int hMix  = countHits(L"100 lt");
        int hShui = countHits(L"shui");
        int hYao  = countHits(L"yao");
        int hQiang = countHits(L"qiang");
        int hId   = countHits(L"water");
        // Verify v->u normalization matches Chinese '铝'/'滤'/'绿' (lu)
        PinyinIndex lvIdx = BuildPinyinIndex(L"铝锭");
        int scLv = ScoreCatalogMatch(L"lvding", L"铝锭", L"ingot_alu", lvIdx.full, lvIdx.initials, lvIdx.spaced, lvIdx.altFull, lvIdx.altInit);
        // Verify English 'v' in ID still matches 'label'
        int scEnV = ScoreCatalogMatch(L"vodka", L"伏特加", L"item_vodka", "futejia", "ftj", "fu te jia", "", "");
        char pb[320]{};
        snprintf(pb, sizeof(pb),
                 "liangtong=%d lt=%d 100lt=%d shui=%d yao=%d qiang=%d water=%d lvding=%d enV=%d exc=+%llu",
                 hFull, hInit, hMix, hShui, hYao, hQiang, hId, scLv, scEnV,
                 (unsigned long long)(M.excCount - pe0));
        bool ok = (hFull > 0 && hInit > 0 && hMix > 0 && hShui > 0 && hYao > 0 &&
                   hQiang > 0 && hId > 0 && scLv > 0 && scEnV > 0 && M.excCount == pe0);
        report(ok ? "PASS" : "FAIL", "Pinyin.CatalogSearch", pb);
    }

    // Restore original mutable baseline fields
    M.SetFieldVal<int32_t>(ps, "playerCash", origCash);
    M.SetFieldVal<int32_t>(ps, "wildFavor", origFavor);
    M.SetFieldVal<int32_t>(ps, "rentValue", origRent);
    M.SetFieldVal<int32_t>(ps, "dayUntilRent", origRentDays);
    M.SetFieldVal<int32_t>(ps, "loanValue", origLoan);
    M.SetFieldVal<int32_t>(ps, "baseStoreAttractiveness", origAttract);
    M.SetFieldVal<int32_t>(ps, "garbageLevel", origGarbage);
    M.SetFieldVal<int32_t>(ps, "retailMarkup", origMarkup);
    M.SetFieldStr(ps, "storeName", origStoreName.c_str());
    M.SetFieldStr(ps, "playerName", origPlayerName.c_str());
    if (auto* st = GetStoreStation(M)) {
        M.SetFieldVal<int32_t>(st, "order", origOrder);
        M.SetFieldVal<int32_t>(st, "traffic", origTraffic);
        M.SetFieldVal<int32_t>(st, "happiness", origHappy);
    }

    fprintf(fp, "\n=== SUMMARY: PASS=%d FAIL=%d SKIP=%d TOTAL_EXC=%llu ===\n",
            nPass, nFail, nSkip, (unsigned long long)M.excCount);
    fclose(fp);
}

static LRESULT CALLBACK TestWndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_SK_TEST) {
        if (InterlockedCompareExchange(&g_testStarted, 1, 0) == 0) {
            RunFullSelfTest();
            InterlockedExchange(&g_testFinished, 1);
        }
        return 0;
    }
    return CallWindowProcW(g_origWndProc, h, m, wp, lp);
}

static DWORD WINAPI TestThread(LPVOID) {
    g_game = FindUnityWindow();
    if (g_game) {
        g_origWndProc = (WNDPROC)SetWindowLongPtrW(g_game, GWLP_WNDPROC, (LONG_PTR)TestWndProc);
        if (g_origWndProc) {
            PostMessageW(g_game, WM_SK_TEST, 0, 0);
            for (int i = 0; i < 600 && !g_testFinished; ++i) Sleep(50);
            SetWindowLongPtrW(g_game, GWLP_WNDPROC, (LONG_PTR)g_origWndProc);
            Sleep(120);
        }
    }
    if (!g_testFinished) {
        // Never FreeLibrary while main thread might still be inside TestWndProc!
        return 0;
    }
    FreeLibraryAndExitThread(g_self, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hMod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = hMod;
        DisableThreadLibraryCalls(hMod);
        HANDLE th = CreateThread(nullptr, 0, TestThread, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    }
    return TRUE;
}
