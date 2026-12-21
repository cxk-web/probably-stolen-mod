// Phase 1 self-unloading live main-thread Mono probe for Probably Stolen.
// Dumps exact Mono field types and live values to %TEMP%\shenkong\probe_report.txt,
// performs a non-destructive Time.timeScale read/write/restore check, then unloads cleanly.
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
#include "../mono/mono_core.h"

static constexpr UINT WM_SK_PROBE = WM_APP + 0x55;

static HMODULE g_self = nullptr;
static HWND g_game = nullptr;
static WNDPROC g_origWndProc = nullptr;
static volatile LONG g_probeDone = 0;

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
        if (wcscmp(cls, L"UnityWndClass") == 0) {
            c->out = hw;
            return FALSE;
        }
        return TRUE;
    }, (LPARAM)&ctx);
    return ctx.out;
}

static void DumpClassFields(FILE* fp, sk_mono::MonoApi& M, sk_mono::MonoClass* k, sk_mono::MonoObject* inst,
                            const char* const* wanted = nullptr, int wantedCount = 0) {
    if (!k) { fprintf(fp, "  <class null>\n"); return; }
    const char* cname = M.class_get_name(k);
    fprintf(fp, "\n=== %s (inst=%p) ===\n", cname ? cname : "?", (void*)inst);

    auto emitField = [&](sk_mono::MonoClassField* f) {
        if (!f) return;
        const char* fn = M.field_get_name(f);
        uint32_t flags = M.field_get_flags(f);
        bool isStatic = (flags & 0x0010) != 0;
        bool isConst = (flags & 0x0040) != 0;
        sk_mono::MonoType* mt = M.field_get_type(f);
        int tkind = mt ? M.type_get_type(mt) : -1;
        std::string tname = M.GetTypeName(mt);
        int32_t off = M.field_get_offset(f);
        fprintf(fp, "  %-36s type=%-28s kind=0x%02x off=0x%03x%s",
                fn, tname.c_str(), tkind, off, isStatic ? " [STATIC]" : (isConst ? " [CONST]" : ""));

        if (isConst) { fprintf(fp, "\n"); return; }
        void* vt = isStatic ? M.GetVTable(k) : nullptr;
        auto readRaw = [&](void* buf) -> bool {
            if (isStatic) {
                if (!vt) return false;
                M.field_static_get_value((sk_mono::MonoVTable*)vt, f, buf);
                return true;
            }
            if (!inst) return false;
            M.field_get_value(inst, f, buf);
            return true;
        };

        if (tkind == sk_mono::MONO_TYPE_BOOLEAN) {
            uint8_t v = 0; if (readRaw(&v)) fprintf(fp, "  val=%s", v ? "true" : "false");
        } else if (tkind == sk_mono::MONO_TYPE_I4) {
            int32_t v = 0; if (readRaw(&v)) fprintf(fp, "  val=%d", v);
        } else if (tkind == sk_mono::MONO_TYPE_U4) {
            uint32_t v = 0; if (readRaw(&v)) fprintf(fp, "  val=%u", v);
        } else if (tkind == sk_mono::MONO_TYPE_I8) {
            int64_t v = 0; if (readRaw(&v)) fprintf(fp, "  val=%lld", (long long)v);
        } else if (tkind == sk_mono::MONO_TYPE_R4) {
            float v = 0; if (readRaw(&v)) fprintf(fp, "  val=%.4f", v);
        } else if (tkind == sk_mono::MONO_TYPE_R8) {
            double v = 0; if (readRaw(&v)) fprintf(fp, "  val=%.4f", v);
        } else if (tkind == sk_mono::MONO_TYPE_STRING) {
            sk_mono::MonoString* s = nullptr;
            if (readRaw(&s)) fprintf(fp, "  val=\"%s\"", M.GetString(s).c_str());
        } else if (tkind == sk_mono::MONO_TYPE_CLASS || tkind == sk_mono::MONO_TYPE_SZARRAY) {
            sk_mono::MonoObject* o = nullptr;
            if (readRaw(&o)) fprintf(fp, "  obj=%p", (void*)o);
        }
        fprintf(fp, "\n");
    };

    if (wanted && wantedCount > 0) {
        for (int i = 0; i < wantedCount; ++i) {
            sk_mono::MonoClassField* f = M.FindField(k, wanted[i]);
            if (f) emitField(f);
            else fprintf(fp, "  %-36s [NOT FOUND]\n", wanted[i]);
        }
    } else {
        void* iter = nullptr;
        sk_mono::MonoClassField* f = nullptr;
        while ((f = M.class_get_fields(k, &iter)) != nullptr) {
            emitField(f);
        }
    }
}

static void RunProbeOnMainThread() {
    wchar_t tmp[MAX_PATH]{};
    GetTempPathW(MAX_PATH, tmp);
    std::wstring dir = std::wstring(tmp) + L"shenkong";
    CreateDirectoryW(dir.c_str(), nullptr);
    std::wstring outPath = dir + L"\\probe_report.txt";
    FILE* fp = _wfsopen(outPath.c_str(), L"w", _SH_DENYNO);
    if (!fp) return;

    fprintf(fp, "Probably Stolen Phase 1 Live Main-Thread Probe\n");
    fprintf(fp, "PID=%lu TID=%lu\n", (unsigned long)GetCurrentProcessId(), (unsigned long)GetCurrentThreadId());

    sk_mono::MonoApi M;
    if (!M.Init()) {
        fprintf(fp, "FATAL: Mono init failed: %s\n", M.lastError.c_str());
        fclose(fp);
        return;
    }
    fprintf(fp, "Mono ready! domain=%p thread_current=%p imgGame=%p imgUnity=%p imgCore=%p\n",
            (void*)M.domain, (void*)M.thread_current(), (void*)M.imgGame, (void*)M.imgUnity, (void*)M.imgCore);

    // Ensure thread is attached check (DO NOT detach if Unity main thread already attached)
    if (!M.thread_current()) {
        fprintf(fp, "WARN: mono_thread_current() is NULL on WndProc thread! Attaching temporarily.\n");
        M.thread_attach(M.domain);
    }

    // 1. Test UnityEngine.Time get_timeScale / set_timeScale non-destructively
    sk_mono::MonoClass* kTime = M.UnityClass("Time");
    if (kTime) {
        auto* mGet = M.FindMethod(kTime, "get_timeScale", 0);
        auto* mSet = M.FindMethod(kTime, "set_timeScale", 1);
        std::string err;
        auto* ret = M.Invoke(mGet, nullptr, nullptr, &err);
        float origTs = ret ? *(float*)M.object_unbox(ret) : -1.f;
        fprintf(fp, "\n[UnityEngine.Time] orig timeScale=%.4f err='%s'\n", origTs, err.c_str());
        if (mSet && origTs > 0.f && err.empty()) {
            float testTs = origTs;
            void* a1[1] = { &testTs };
            M.Invoke(mSet, nullptr, a1, &err);
            auto* ret2 = M.Invoke(mGet, nullptr, nullptr, &err);
            float afterTs = ret2 ? *(float*)M.object_unbox(ret2) : -1.f;
            fprintf(fp, "[UnityEngine.Time] write-back same=%.4f err='%s'\n", afterTs, err.c_str());
        }
    }

    // 2. PlayerStore.get_Instance()
    sk_mono::MonoClass* kPS = M.GameClass("PlayerStore");
    sk_mono::MonoObject* ps = nullptr;
    if (kPS) {
        std::string err;
        auto* mHas = M.FindMethod(kPS, "get_HasInstance", 0);
        bool hasInst = false;
        if (mHas) {
            auto* r = M.Invoke(mHas, nullptr, nullptr, &err);
            if (r) hasInst = (*(uint8_t*)M.object_unbox(r)) != 0;
        }
        fprintf(fp, "\n[PlayerStore] hasInstance=%d err='%s'\n", hasInst ? 1 : 0, err.c_str());
        if (hasInst) {
            auto* mInst = M.FindMethod(kPS, "get_Instance", 0);
            ps = M.Invoke(mInst, nullptr, nullptr, &err);
            fprintf(fp, "[PlayerStore] instance=%p err='%s'\n", (void*)ps, err.c_str());
        }
    }

    static const char* kPsFields[] = {
        "storeName","playerName","playerCash","wildFavor",
        "dayUntilRent","rentValue","dayUntilLoan","loanValue","temporaryRent","startingRent",
        "retailMarkup","contrabandMarkupLow","contrabandMarkupMid","contrabandMarkupHigh","contrabandMarkupCritial",
        "baseStoreAttractiveness","projectorAttractivenessBonus","dealMakerBargainBonus",
        "garbageLevel","isPowerOn","isVandalized","daySinceLastVandalism",
        "hasBusinessPermit","isVendingMachineUnlocked","isVendingFountainUnlocked","isShootingUnlocked",
        "endlessMode","devMode","appraiserLevel","appraisalProgress",
        "visitLeftTonight","scavengingAttempts",
        "dumpingGroundMajorWoundImmunitySearchesLeft","dumpingGroundMinorWoundImmunitySearchesLeft",
        "currentWinningLotteryNumber","currentLotteryEdition",
        "cartelExitStage","isCartelExited","wrongfulReportCount","isSecurityAlarmActive",
        "IsPropertyPaid","mortgageWeekLeft","isPayingMortgage","mortgageWeeklyPayment",
        "storeState","storeClientManager","storeReputations","secData","healthData","expeditionData",
        "exchangeManager","commissaryData","currentClientInstance","networkUpgrade","storeService",
        "startingPerks","difficultyId","isHardMode",
        "vendingMislabelCount","vendingMislabelFraudValue","requestMislabelCount","fountainMislabelRepLossLL",
        "mainInvJSON","storeRequests"
    };
    DumpClassFields(fp, M, kPS, ps, kPsFields, (int)(sizeof(kPsFields) / sizeof(kPsFields[0])));

    // 3. Nested live objects from PlayerStore
    if (ps) {
        if (auto* sd = M.GetFieldObj(ps, "secData")) {
            DumpClassFields(fp, M, M.object_get_class(sd), sd);
        }
        if (auto* hd = M.GetFieldObj(ps, "healthData")) {
            DumpClassFields(fp, M, M.object_get_class(hd), hd);
        }
        if (auto* scm = M.GetFieldObj(ps, "storeClientManager")) {
            static const char* kScmF[] = {
                "clientStack","daySinceInspection","dayUntilInspection","inspectionSeeded",
                "isTodayWantedQueued","daySinceWantedWasQueued","isAugSpawnHandledToday"
            };
            DumpClassFields(fp, M, M.object_get_class(scm), scm, kScmF, 7);
        }
        if (auto* reps = M.GetFieldObj(ps, "storeReputations")) {
            fprintf(fp, "\n=== storeReputations runtime class: %s ===\n", M.class_get_name(M.object_get_class(reps)));
            std::vector<sk_mono::MonoObject*> items;
            if (M.ReadListObjects(reps, items)) {
                fprintf(fp, "  List count=%zu\n", items.size());
                for (auto* r : items) {
                    if (!r) continue;
                    std::string fid = M.GetFieldStr(r, "factionId");
                    std::string fdisp = M.GetFieldStr(r, "factionDisplay");
                    auto* mGetR = M.FindMethod(M.object_get_class(r), "GetReputation", 0);
                    std::string err;
                    auto* rr = M.Invoke(mGetR, r, nullptr, &err);
                    float rv = 0.f;
                    int32_t ri = 0;
                    if (rr) {
                        sk_mono::MonoClass* rk = M.object_get_class(rr);
                        if (rk && strcmp(M.class_get_name(rk), "Single") == 0) rv = *(float*)M.object_unbox(rr);
                        else if (rk && strcmp(M.class_get_name(rk), "Int32") == 0) ri = *(int32_t*)M.object_unbox(rr);
                    }
                    fprintf(fp, "  faction=%-16s display=%-16s rep_f=%.2f rep_i=%d\n", fid.c_str(), fdisp.c_str(), rv, ri);
                }
            }
            if (auto* rk = M.GameClass("StoreReputation")) {
                static const char* kRepF[] = {"amount","strength","influence","maxInfluence","repLossMultiplier","currentReportPenalty","factionId"};
                DumpClassFields(fp, M, rk, items.empty() ? nullptr : items[0], kRepF, 7);
            }
        }
        if (auto* ci = M.GetFieldObj(ps, "currentClientInstance")) {
            DumpClassFields(fp, M, M.object_get_class(ci), ci);
            if (auto* sc = M.GetFieldObj(ci, "storeClient")) {
                static const char* kScF[] = {
                    "displayName","realName","identifier","clientFaction","clientCash","clientBudget","useClientBudget",
                    "buyPriceModifier","sellPriceModifier","clientImpatience","dismissable","nonShootable","forceShootable",
                    "shotCountsAsCapture","survivesShot","alwaysRejectBadBargain","staysAfterFailedBargain",
                    "isBargainAvailable","canClientExposeFeature","CanExposeChem","noAcceptingContraband",
                    "AcceptingContrabandOverride","isNoContributeToEvidence","reported","isWanted","isStealthWanted",
                    "isSecurity","isAug","augTier","isAugScanned","isRequireVariety","clientBlackTagList","clientBlackIdList"
                };
                DumpClassFields(fp, M, M.object_get_class(sc), sc, kScF, (int)(sizeof(kScF) / sizeof(kScF[0])));
            }
        }
        if (auto* ed = M.GetFieldObj(ps, "expeditionData")) {
            DumpClassFields(fp, M, M.object_get_class(ed), ed);
        }
        if (auto* ex = M.GetFieldObj(ps, "exchangeManager")) {
            DumpClassFields(fp, M, M.object_get_class(ex), ex);
        }
        if (auto* cm = M.GetFieldObj(ps, "commissaryData")) {
            DumpClassFields(fp, M, M.object_get_class(cm), cm);
        }
        if (auto* nu = M.GetFieldObj(ps, "networkUpgrade")) {
            fprintf(fp, "\n=== networkUpgrade runtime class: %s ===\n", M.class_get_name(M.object_get_class(nu)));
        }
        if (auto* sp = M.GetFieldObj(ps, "startingPerks")) {
            fprintf(fp, "\n=== startingPerks runtime class: %s ===\n", M.class_get_name(M.object_get_class(sp)));
        }
        if (auto* ss = M.GetFieldObj(ps, "storeService")) {
            fprintf(fp, "\n=== storeService runtime class: %s ===\n", M.class_get_name(M.object_get_class(ss)));
        }
    } else {
        DumpClassFields(fp, M, M.GameClass("SecData"), nullptr);
        DumpClassFields(fp, M, M.GameClass("HealthData"), nullptr);
        DumpClassFields(fp, M, M.GameClass("StoreReputation"), nullptr);
    }

    // 4. Key static classes & difficulty/operation types
    if (auto* kSD = M.GameClass("StoreDate")) {
        auto* mToday = M.FindMethod(kSD, "GetDateToday", 0);
        std::string err;
        auto* td = M.Invoke(mToday, nullptr, nullptr, &err);
        DumpClassFields(fp, M, kSD, td);
    }
    DumpClassFields(fp, M, M.GameClass("DifficultyRules"), nullptr);
    DumpClassFields(fp, M, M.GameClass("Difficulty"), nullptr);
    DumpClassFields(fp, M, M.GameClass("StoreOperationManager"), nullptr);
    DumpClassFields(fp, M, M.GameClass("StoreEventManager"), nullptr);
    DumpClassFields(fp, M, M.GameClass("Hireling"), nullptr);
    DumpClassFields(fp, M, M.GameClass("ExpeditionRun"), nullptr);

    // 5. Check StoreClientManager / StoreOperationManager static accessors
    if (auto* kSOM = M.GameClass("StoreOperationManager")) {
        fprintf(fp, "\n=== StoreOperationManager methods ===\n");
        void* it = nullptr; sk_mono::MonoMethod* mm;
        while ((mm = M.class_get_methods(kSOM, &it)) != nullptr) {
            fprintf(fp, "  %s\n", M.method_get_name(mm));
        }
    }
    if (auto* kDiff = M.GameClass("Difficulty")) {
        fprintf(fp, "\n=== Difficulty methods ===\n");
        void* it = nullptr; sk_mono::MonoMethod* mm;
        while ((mm = M.class_get_methods(kDiff, &it)) != nullptr) {
            fprintf(fp, "  %s\n", M.method_get_name(mm));
        }
    }
    if (auto* kUI = M.GameClass("CustomUIItemSpawner")) {
        std::string err;
        auto* mBG = M.FindMethod(kUI, "BuildGroups", 0);
        auto* mVI = M.FindMethod(kUI, "VisibleIdentifiers", 0);
        auto* gObj = mBG ? M.Invoke(mBG, nullptr, nullptr, &err) : nullptr;
        fprintf(fp, "\n[CustomUIItemSpawner] BuildGroups=%p (%s) err='%s'\n",
                (void*)gObj, gObj ? M.class_get_name(M.object_get_class(gObj)) : "null", err.c_str());
        if (gObj) {
            std::vector<sk_mono::MonoObject*> gl;
            if (M.ReadListObjects(gObj, gl)) fprintf(fp, "  groups count=%zu\n", gl.size());
        }
        auto* vObj = mVI ? M.Invoke(mVI, nullptr, nullptr, &err) : nullptr;
        fprintf(fp, "[CustomUIItemSpawner] VisibleIdentifiers=%p (%s) err='%s'\n",
                (void*)vObj, vObj ? M.class_get_name(M.object_get_class(vObj)) : "null", err.c_str());
        if (vObj) {
            std::vector<sk_mono::MonoObject*> vl;
            if (M.ReadListObjects(vObj, vl)) fprintf(fp, "  identifiers count=%zu\n", vl.size());
        }
    }

    // 6. Check ItemMouseHandler / ItemSelectHandler / BargainUIManager / GameItem / StoreUIManager / StoreClientMono
    if (auto* kIMH = M.GameClass("ItemMouseHandler")) {
        auto* cur = M.GetStaticObj(kIMH, "current");
        fprintf(fp, "\n[ItemMouseHandler] current=%p\n", (void*)cur);
    }
    if (auto* kISH = M.GameClass("ItemSelectHandler")) {
        auto* cur = M.GetStaticObj(kISH, "current");
        fprintf(fp, "[ItemSelectHandler] current=%p\n", (void*)cur);
    }
    if (auto* kSUI = M.GameClass("StoreUIManager")) {
        auto* mI = M.FindMethod(kSUI, "get_Instance", 0);
        std::string err;
        auto* inst = M.Invoke(mI, nullptr, nullptr, &err);
        fprintf(fp, "[StoreUIManager] inst=%p err='%s'\n", (void*)inst, err.c_str());
    }
    if (auto* kGI = M.GameClass("GameItem")) {
        static const char* kGiF[] = {
            "<identifier>k__BackingField","<name>k__BackingField","<unitCount>k__BackingField",
            "<unitValue>k__BackingField","<unitBaseValue>k__BackingField","<lateUnitValue>k__BackingField",
            "itemFeatures","itemTypes"
        };
        DumpClassFields(fp, M, kGI, nullptr, kGiF, 8);
    }
    if (auto* kGM = M.GameClass("GameMaster")) {
        auto* mI = M.FindMethod(kGM, "get_current", 0);
        std::string err;
        auto* gm = M.Invoke(mI, nullptr, nullptr, &err);
        fprintf(fp, "\n[GameMaster] current=%p err='%s'\n", (void*)gm, err.c_str());
        if (gm) {
            DumpClassFields(fp, M, kGM, gm);
        }
    }
    if (auto* kDM = M.GameClass("DevMode")) {
        auto* mI = M.FindMethod(kDM, "get_Instance", 0);
        std::string err;
        auto* dm = M.Invoke(mI, nullptr, nullptr, &err);
        fprintf(fp, "[DevMode] inst=%p err='%s'\n", (void*)dm, err.c_str());
        if (dm) DumpClassFields(fp, M, kDM, dm);
    }
    fprintf(fp, "\n=== PROBE COMPLETE (excCount=%llu) ===\n", (unsigned long long)M.excCount);
    fclose(fp);
}

static LRESULT CALLBACK ProbeWndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_SK_PROBE) {
        if (InterlockedCompareExchange(&g_probeDone, 1, 0) == 0) {
            RunProbeOnMainThread();
        }
        return 0;
    }
    return CallWindowProcW(g_origWndProc, h, m, wp, lp);
}

static DWORD WINAPI ProbeThread(LPVOID) {
    g_game = FindUnityWindow();
    if (!g_game) {
        Sleep(200);
        g_game = FindUnityWindow();
    }
    if (g_game) {
        g_origWndProc = (WNDPROC)SetWindowLongPtrW(g_game, GWLP_WNDPROC, (LONG_PTR)ProbeWndProc);
        if (g_origWndProc) {
            PostMessageW(g_game, WM_SK_PROBE, 0, 0);
            for (int i = 0; i < 80 && !g_probeDone; ++i) Sleep(50);
            SetWindowLongPtrW(g_game, GWLP_WNDPROC, (LONG_PTR)g_origWndProc);
            Sleep(80);
        }
    }
    FreeLibraryAndExitThread(g_self, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hMod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = hMod;
        DisableThreadLibraryCalls(hMod);
        HANDLE th = CreateThread(nullptr, 0, ProbeThread, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    }
    return TRUE;
}
