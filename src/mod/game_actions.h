#pragma once
// Real-time Unity Mono game actions, continuous enforcers, and snapshot publisher.
// INVARIANT: TickMainThread() and every Mono call run STRICTLY on Unity's main thread.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <queue>
#include <mutex>
#include <atomic>
#include <algorithm>
#include <unordered_set>
#include "../mono/mono_core.h"
#include "config.h"
#include "pinyin_table.h"

namespace sk_mod {

// ---- Shared Action Queue ----
enum ActionId : int {
    ACT_NONE = 0,
    // Economy
    ACT_SET_CASH,
    ACT_ADD_CASH,
    ACT_SUB_CASH,
    ACT_SET_WILD_FAVOR,
    ACT_SET_RENT,
    ACT_SET_RENT_DAYS,
    ACT_PAY_LOAN,
    ACT_ZERO_LOAN,
    ACT_BUYOUT_STORE,
    ACT_PAYOFF_MORTGAGE,
    ACT_SET_MARKUP,
    ACT_UNLOCK_SHAREHOLDERS,
    // Schedule & Env
    ACT_OPEN_SHUTTER,
    ACT_END_DAY,
    ACT_ADVANCE_DAY,
    ACT_SET_DATE,
    ACT_APPLY_TIMESCALE,
    ACT_CLEAR_TRASH,
    ACT_FORCE_POWER_ON,
    ACT_BOOST_ATTRACT,
    ACT_CLEAR_VANDALISM,
    ACT_REFRESH_AMENITIES,
    ACT_RENAME_STORE,
    ACT_RENAME_PLAYER,
    // Upgrades & Permits
    ACT_UNLOCK_PERMITS,
    ACT_UNLOCK_ALL_NET_UPG,
    ACT_UNLOCK_ONE_NET_UPG,
    ACT_LOCK_ALL_NET_UPG,
    ACT_LOCK_ONE_NET_UPG,
    ACT_FILL_REACTOR,
    ACT_ADD_REACTOR_PTS,
    ACT_FREE_SERVICES,
    ACT_MAX_VENDING,
    ACT_MAX_OUTINGS_SCAV,
    ACT_RESTOCK_COMMISSARY,
    ACT_UNLOCK_EXCHANGE,
    ACT_APPLY_EASY_DIFF,
    ACT_APPLY_FREE_DIFF,
    // Clients & Bargain
    ACT_BUY_ALL_DEAL,
    ACT_SELL_ALL_DEAL,
    ACT_NEXT_CLIENT,
    ACT_DISMISS_CLIENT,
    ACT_MAX_CLIENT_CASH,
    ACT_MARK_AUG_SCANNED,
    ACT_OPEN_CUSTOMER_DICT,
    // Items Batch
    ACT_APPRAISE_ALL,
    ACT_LAUNDER_ALL,
    ACT_STRIP_CONTRABAND_ALL,
    ACT_MAX_DURABILITY_ALL,
    ACT_JACKPOT_SCRATCHERS_ALL,
    ACT_WIN_LOTTERY_ALL,
    ACT_GENUINE_ALL,
    ACT_AGE_ALL,
    ACT_SORT_INV,
    ACT_UNLOCK_CONTAINERS,
    ACT_EXPAND_MAIN_INV,
    // Live Tracked Item
    ACT_PIN_TOGGLE,
    ACT_ITEM_SET_VALUE,
    ACT_ITEM_SET_COUNT,
    ACT_ITEM_SHRINK_1X1,
    ACT_ITEM_CLONE,
    ACT_ITEM_RENAME,
    ACT_ITEM_APPRAISE,
    ACT_ITEM_LAUNDER,
    ACT_ITEM_STRIP_TAGS,
    ACT_ITEM_GENUINE,
    ACT_ITEM_MAX_DUR,
    ACT_ITEM_PURE_WATER,
    ACT_ITEM_LAB_CHEM,
    ACT_ITEM_CLEAR_SEED_HEAT,
    ACT_ITEM_MAX_DNA_DISK,
    ACT_ITEM_PERFECT_INGOT,
    ACT_ITEM_MAX_WINE,
    ACT_ITEM_JACKPOT_SCRATCHER,
    ACT_ITEM_WIN_LOTTERY,
    ACT_ITEM_CHARGE_KEYCARD,
    ACT_ITEM_BOOST_MODULE,
    // Spawner
    ACT_REFRESH_CATALOG,
    ACT_SPAWN_ITEM,
    // Security & Events
    ACT_CLEAR_CRIME,
    ACT_CLEAR_MISLABELS,
    ACT_DISARM_BOMBS,
    ACT_CLEAR_EVENTS,
    ACT_TRIGGER_SHORTAGE,
    ACT_APPLY_OPS,
    // Factions & Perks
    ACT_SET_FACTION_REP,
    ACT_MAX_ALL_REPS,
    ACT_UNLOCK_ALL_REP_PERKS,
    ACT_SET_APPRAISER_MAX,
    ACT_EXIT_CARTEL,
    ACT_OPEN_MIND_REPROG,
    // Production Lines
    ACT_WATER_ALL_PURE,
    ACT_UPGRADE_TANKS,
    ACT_CROPS_MATURE_ALL,
    ACT_SEEDS_CLEAR_HEAT_ALL,
    ACT_DNA_DISKS_MAX_ALL,
    ACT_FISH_MAX_ALL,
    ACT_CAGES_MAX_ALL,
    ACT_WINE_MAX_ALL,
    ACT_CHEM_LAB_ALL,
    ACT_INGOT_PERFECT_ALL,
    ACT_MACHINES_FINISH_ALL,
    ACT_BATTERIES_FULL_ALL,
    ACT_TURBO_MAX_ALL,
    ACT_FRIDGE_MAX_CHILL_ALL,
    ACT_MODULES_BOOST_ALL,
    ACT_GUNS_REPAIR_ALL,
    ACT_RUINED_DISARM_ALL,
    // Health / Hirelings / Combat / Ship
    ACT_HEAL_PLAYER_ALL,
    ACT_MAX_LUCK,
    ACT_HIRELINGS_REVIVE_ALL,
    ACT_EXPEDITIONS_FINISH_ALL,
    ACT_COMBAT_KILL_ENEMIES,
    ACT_COMBAT_AP_FULL,
    ACT_SHIP_REPAIR_FULL,
    // Dev & Sandbox
    ACT_TOGGLE_DEVMODE,
    ACT_OPEN_DEBUG_PANEL,
    ACT_OPEN_DEBUG_STORY,
    ACT_OPEN_DEBUG_MOD,
    ACT_OPEN_NATIVE_SPAWNER,
    ACT_OPEN_GUN_MOD_EDITOR,
    ACT_OPEN_SPRITE_DICT,
    ACT_OPEN_AFTERHOUR_PANEL,
    ACT_OPEN_PAPER_EDITOR,
    ACT_FIND_HIDDEN_STASH,
    ACT_ENDING_BUYOUT,
    ACT_ENDING_ARREST,
    // v1.1.0 Fun Sandbox Expansion
    ACT_SUMMON_CLIENT,
    ACT_TRIGGER_STATION_EVENT,
    ACT_INSPECT_CONFRONT_WIN,
    ACT_GIFT_GAMBLING_PACK,
    ACT_GIFT_CASSETTE,
    ACT_ANIMALS_SUPER_ALL,
    ACT_STATION_MAX_HARMONY,
    ACT_STATION_APPLY_OPS,
    // v1.3.0 Trainers Parity, Quality Engine & Kits
    ACT_REVALUE_STORE_ITEMS,
    ACT_REPAIR_LAUNDER_ALL,
    ACT_ITEM_BEST_QUALITY,
    ACT_KIT_APPRAISAL,
    ACT_KIT_RAT_RANCH,
    ACT_KIT_MACHINES,
    ACT_KIT_FOOD_STAMPS,
    ACT_DOUBLE_CLIENT_BUDGET,
    ACT_CLIENT_ACCEPT_MARKUP,
    ACT_SUMMON_WEALTHY_UL,
    ACT_ZERO_FINES,
    ACT_PURIFY_ALL,
    ACT_CLOSE_SHUTTER,
    ACT_TOGGLE_PAUSE,
    ACT_PRESET_CASUAL,
    ACT_PRESET_TYCOON,
    ACT_PRESET_RESET_ALL,
};

struct ModAction {
    ActionId id = ACT_NONE;
    int iArg = 0;
    float fArg = 0.f;
    std::string sArg;
};

struct FactionSnap {
    std::string id;
    std::wstring display;
    double rep = 0.0;
    int perkCount = 0;
    int unlockedPerks = 0;
};

struct NetUpgSnap {
    std::string id;
    std::wstring title;
    bool unlocked = false;
    int cost = 0;
};

struct CatalogItem {
    std::string id;
    std::wstring label;
    std::wstring displayName;
    std::wstring category;
    int64_t baseValue = 0;
    int cells = 0;
    int catIdx = 0; // 0=All,1=Guns,2=Meds/Chem,3=Food/Water,4=Hydro/Fish,5=Tools/Mod,6=Misc/Story
    bool isInternal = false;
    bool localized = false;
    std::string pyFull;
    std::string pyInit;
    std::string pySpaced;
    std::string pyAltFull;
    std::string pyAltInit;
};

struct TrackedItemSnap {
    bool valid = false;
    bool pinned = false;
    std::wstring name;
    std::string id;
    int count = 0;
    int64_t baseVal = 0;
    int64_t curVal = 0;
    int64_t trueVal = 0;
    bool isStolen = false;
    int heat = 0;
    int featTotal = 0;
    int featHidden = 0;
    bool hasContraband = false;
    std::wstring extraInfo;
};

struct GameSnapshot {
    bool monoReady = false;
    bool inGame = false;
    uint64_t mtTicks = 0;
    uint64_t excCount = 0;
    std::wstring statusMsg;

    // Store & Economy
    std::wstring storeName;
    std::wstring playerName;
    int cash = 0;
    int wildFavor = 0;
    int rentVal = 0;
    int rentDays = 0;
    int loanVal = 0;
    int loanDays = 0;
    bool propertyPaid = false;
    int dateDay = 0, dateMonth = 0, dateYear = 0;
    int storeState = 0;
    float timeScale = 1.f;
    int garbage = 0;
    bool powerOn = true;
    int attract = 0;
    bool vandalized = false;
    std::wstring lotteryWin;
    int cartelStage = 0;
    bool cartelExited = false;
    int visitLeft = 0;
    int scavLeft = 0;
    int appraiserLvl = 0;
    double appraiserProg = 0.0;
    bool permit = false;
    bool vendingOn = false;
    bool fountainOn = false;
    bool shootOn = false;
    bool devModeOn = false;

    // Client Radar
    bool hasClient = false;
    std::wstring cliName;
    std::wstring cliRealName;
    std::wstring cliFaction;
    int cliCash = 0;
    int cliBudget = 0;
    bool cliWanted = false;
    bool cliStealthWanted = false;
    bool cliSecurity = false;
    bool cliAug = false;
    int cliAugTier = 0;
    bool cliAugScanned = false;
    int cliIntent = 0;
    int cliReward = 0;
    bool cliAcceptMarkup = false;
    int queueCount = 0;

    // Security & Ops
    int crimeTotal = 0;
    int evidenceLvl = 0;
    int inspectDays = 0;
    bool alarmActive = false;
    int wrongfulReports = 0;
    int activeEvents = 0;
    bool bombDetected = false;
    int opUnrest = 0, opFriendly = 0, opRev = 0, opSec = 0, opBm = 0;
    int stationOrder = 0, stationTraffic = 0, stationHappiness = 0;

    // Magnifier / Inspection X-Ray
    bool inspectValid = false;
    std::wstring inspectName;
    std::wstring inspectVerdict;
    std::wstring inspectClues;
    int64_t inspectTrueVal = 0;

    // Health & Expeditions
    int woundState = 0;
    int sentinelPool = 0;
    int luck = 0;
    int liquidLuckDays = 0;
    bool hasAddiction = false;
    int hirelingTotal = 0;
    int hirelingDown = 0;
    int expActive = 0;
    bool inRaid = false;
    bool inCombat = false;

    std::vector<FactionSnap> factions;
    std::vector<NetUpgSnap> netUpgrades;
    TrackedItemSnap tracked;
    int catalogTotal = 0;
    int catalogLocalized = 0;
};

// ---- Global State ----
inline std::mutex g_actMtx;
inline std::queue<ModAction> g_actQueue;
inline std::mutex g_snapMtx;
inline GameSnapshot g_snap;
inline std::vector<CatalogItem> g_catalog;
inline std::atomic<uint64_t> g_mtTicks{0};
inline std::atomic<bool> g_unloadRequested{false};
inline std::atomic<bool> g_unloadDone{false};
inline std::atomic<bool> g_menuOpenAtom{true};

inline void QueueAction(ActionId id, int iArg = 0, float fArg = 0.f, const std::string& sArg = "") {
    std::lock_guard<std::mutex> lk(g_actMtx);
    g_actQueue.push({ id, iArg, fArg, sArg });
}

inline GameSnapshot GetSnap() {
    std::lock_guard<std::mutex> lk(g_snapMtx);
    return g_snap;
}

// ---- Main-Thread Context (accessed ONLY inside TickMainThread) ----
struct MainThreadCtx {
    sk_mono::MonoApi M;
    sk_mono::MonoApi::GcPin pinnedItem;
    bool reentrant = false;
    bool catalogLoaded = false;
    size_t catalogLocIdx = 0;
    std::unordered_map<std::string, std::wstring> netTitleCache;
    int lastNetCacheLang = -1;
    bool pausedByMenu = false;
    float prePauseScale = 1.f;
    bool fastTypewriterApplied = false;
    float savedDialogSpeed = 1.f;
    ULONGLONG lastSnapTick = 0;
    ULONGLONG lastEnforceTick = 0;
    ULONGLONG lastAutoAppraiseTick = 0;
    ULONGLONG lastAutoFarmTick = 0;
    ULONGLONG lastRatGuardTick = 0;
    ULONGLONG lastUseCountTick = 0;
    std::wstring lastStatus;
};
inline MainThreadCtx g_mt;

// Helper to safely unbox primitive return
template <typename T>
inline bool UnboxRet(sk_mono::MonoApi& M, sk_mono::MonoObject* obj, T& out) {
    if (!obj) return false;
    void* p = M.object_unbox(obj);
    if (!p) return false;
    out = *reinterpret_cast<T*>(p);
    return true;
}

inline sk_mono::MonoObject* GetPlayerStore(sk_mono::MonoApi& M) {
    auto* kPS = M.GameClass("PlayerStore");
    if (!kPS) return nullptr;
    auto* mHas = M.FindMethod(kPS, "get_HasInstance", 0);
    if (!mHas) return nullptr;
    std::string err;
    bool has = false;
    if (!UnboxRet(M, M.Invoke(mHas, nullptr, nullptr, &err), has) || !has) return nullptr;
    auto* mInst = M.FindMethod(kPS, "get_Instance", 0);
    return M.Invoke(mInst, nullptr, nullptr, &err);
}

inline sk_mono::MonoObject* GetCurrentClient(sk_mono::MonoApi& M, sk_mono::MonoObject* ps) {
    if (!ps) return nullptr;
    auto* ci = M.GetFieldObj(ps, "currentClientInstance");
    if (!ci) return nullptr;
    return M.GetFieldObj(ci, "storeClient");
}

inline sk_mono::MonoObject* GetStoreStation(sk_mono::MonoApi& M) {
    auto* kSS = M.GameClass("StoreStation");
    if (!kSS) return nullptr;
    auto* mI = M.FindMethod(kSS, "get_Instance", 0);
    if (!mI) return nullptr;
    return M.Invoke(mI, nullptr, nullptr, nullptr);
}

inline void RefreshNegUI(sk_mono::MonoApi& M) {
    if (auto* kN = M.GameClass("NegociationUIManager")) {
        auto* mI = M.FindMethod(kN, "get_Instance", 0);
        auto* inst = M.Invoke(mI, nullptr, nullptr, nullptr);
        if (inst && M.IsUnityObjAlive(inst)) {
            if (auto* mR = M.FindMethod(kN, "RefreshNow", 0)) M.Invoke(mR, inst, nullptr, nullptr);
        }
    }
    if (auto* kB = M.GameClass("BargainUIManager")) {
        auto* mI = M.FindMethod(kB, "get_Instance", 0);
        auto* inst = M.Invoke(mI, nullptr, nullptr, nullptr);
        if (inst && M.IsUnityObjAlive(inst)) {
            if (auto* mR = M.FindMethod(kB, "RefreshUI", 0)) M.Invoke(mR, inst, nullptr, nullptr);
        }
    }
}

inline void SetUnityTimeScale(sk_mono::MonoApi& M, float ts) {
    if (auto* kT = M.UnityClass("Time")) {
        if (auto* mS = M.FindMethod(kT, "set_timeScale", 1)) {
            void* a[1] = { &ts };
            M.Invoke(mS, nullptr, a, nullptr);
        }
    }
}

inline float GetUnityTimeScale(sk_mono::MonoApi& M) {
    float ts = 1.f;
    if (auto* kT = M.UnityClass("Time")) {
        if (auto* mG = M.FindMethod(kT, "get_timeScale", 0)) {
            UnboxRet(M, M.Invoke(mG, nullptr, nullptr, nullptr), ts);
        }
    }
    return ts;
}

inline void SetCashExact(sk_mono::MonoApi& M, sk_mono::MonoObject* ps, int32_t target) {
    if (!ps) return;
    M.SetFieldVal<int32_t>(ps, "playerCash", target);
}

inline void ModCashSafe(sk_mono::MonoApi& M, sk_mono::MonoObject* ps, int32_t delta) {
    if (!ps) return;
    auto* kPS = M.GameClass("PlayerStore");
    auto* m = M.FindMethod(kPS, "ModCash", 2);
    if (m) {
        uint8_t sound = 0;
        void* a[2] = { &delta, &sound };
        M.Invoke(m, ps, a, nullptr);
    } else {
        int32_t cur = 0;
        M.GetFieldVal<int32_t>(ps, "playerCash", cur);
        M.SetFieldVal<int32_t>(ps, "playerCash", cur + delta);
    }
}

// Collect all owned items recursively (including items inside containers / animal cages)
inline void CollectAllOwnedItems(sk_mono::MonoApi& M, sk_mono::MonoObject* ps, std::vector<sk_mono::MonoObject*>& out) {
    out.clear();
    if (!ps) return;
    auto* kPS = M.GameClass("PlayerStore");
    auto* mFind = M.FindMethod(kPS, "FindAllItem", 1);
    if (!mFind) return;
    uint8_t owned = 1;
    void* a[1] = { &owned };
    auto* list = M.Invoke(mFind, ps, a, nullptr);
    if (!list) return;
    std::vector<sk_mono::MonoObject*> roots;
    if (!M.ReadListObjects(list, roots)) return;
    std::unordered_set<void*> seen;
    seen.reserve(roots.size() * 2 + 16);
    auto* kGI = M.GameClass("GameItem");
    auto* mChildren = kGI ? M.FindMethod(kGI, "FindAllChildItems", 0) : nullptr;
    for (auto* r : roots) {
        if (!r) continue;
        if (seen.insert(r).second) out.push_back(r);
        if (mChildren) {
            if (auto* cl = M.Invoke(mChildren, r, nullptr, nullptr)) {
                std::vector<sk_mono::MonoObject*> ch;
                if (M.ReadListObjects(cl, ch)) {
                    for (auto* c : ch) {
                        if (c && seen.insert(c).second) out.push_back(c);
                    }
                }
            }
        }
    }
}

// ---- Exact TagSystem / Static Constant Helpers ----
inline std::string GetStaticConstStr(sk_mono::MonoApi& M, const char* clsName, const char* fieldName, const char* fallback = "") {
    if (auto* k = M.GameClass(clsName)) {
        if (auto* f = M.FindField(k, fieldName)) {
            if (auto* vt = M.GetVTable(k)) {
                sk_mono::MonoString* ms = nullptr;
                M.field_static_get_value(vt, f, &ms);
                if (ms) {
                    std::string s = M.GetString(ms);
                    if (!s.empty()) return s;
                }
            }
        }
    }
    return fallback ? fallback : "";
}

inline bool ItemHasTagStr(sk_mono::MonoApi& M, sk_mono::MonoObject* item, const std::string& tagName) {
    if (!item || tagName.empty()) return false;
    auto* ts = M.GetFieldObj(item, "<state>k__BackingField");
    if (ts) {
        auto* mIs = M.FindMethodStr1(M.object_get_class(ts), "IsTag");
        if (mIs) {
            auto* s = M.NewString(tagName.c_str());
            void* a[1] = { s };
            bool hit = false;
            if (UnboxRet(M, M.Invoke(mIs, ts, a, nullptr), hit)) return hit;
        }
    }
    if (auto* mIs = M.FindMethodStr1(M.object_get_class(item), "IsTag")) {
        auto* s = M.NewString(tagName.c_str());
        void* a[1] = { s };
        bool hit = false;
        if (UnboxRet(M, M.Invoke(mIs, item, a, nullptr), hit)) return hit;
    }
    return false;
}

inline sk_mono::MonoObject* GetItemTagState(sk_mono::MonoApi& M, sk_mono::MonoObject* item, const std::string& key, bool createIfMissing) {
    if (!item || key.empty()) return nullptr;
    auto* tagSys = M.GetFieldObj(item, "<state>k__BackingField");
    if (!tagSys) return nullptr;
    auto* tk = M.object_get_class(tagSys);
    auto* ks = M.NewString(key.c_str());
    void* a[1] = { ks };
    if (createIfMissing) {
        if (auto* mInit = M.FindMethodStr1(tk, "InitTagString")) M.Invoke(mInit, tagSys, a, nullptr);
    }
    if (auto* mGet = M.FindMethodStr1(tk, "GetTag")) {
        return M.Invoke(mGet, tagSys, a, nullptr);
    }
    return nullptr;
}

inline bool SetItemTagInt(sk_mono::MonoApi& M, sk_mono::MonoObject* item, const std::string& key, int32_t v, bool create = false) {
    auto* st = GetItemTagState(M, item, key, create);
    if (!st) return false;
    auto* sk = M.object_get_class(st);
    const int kI4[1] = { sk_mono::MONO_TYPE_I4 };
    if (auto* m = M.FindMethodExact(sk, "SetInt", 1, kI4)) {
        void* a[1] = { &v };
        M.Invoke(m, st, a, nullptr);
    } else {
        M.SetFieldVal<int32_t>(st, "valueInt", v);
    }
    if (auto* mE = M.FindMethod(sk, "Enable", 0)) M.Invoke(mE, st, nullptr, nullptr);
    return true;
}

inline bool SetItemTagStr(sk_mono::MonoApi& M, sk_mono::MonoObject* item, const std::string& key, const std::string& val, bool create = false) {
    auto* st = GetItemTagState(M, item, key, create);
    if (!st) return false;
    auto* sk = M.object_get_class(st);
    if (auto* m = M.FindMethodStr1(sk, "SetString")) {
        auto* vs = M.NewString(val.c_str());
        void* a[1] = { vs };
        M.Invoke(m, st, a, nullptr);
    } else {
        M.SetFieldStr(st, "internalValueString", val.c_str());
    }
    if (auto* mE = M.FindMethod(sk, "Enable", 0)) M.Invoke(mE, st, nullptr, nullptr);
    return true;
}

inline int32_t ReadItemTagInt(sk_mono::MonoApi& M, sk_mono::MonoObject* item, const std::string& key, int32_t defVal = 0) {
    auto* st = GetItemTagState(M, item, key, false);
    if (!st) return defVal;
    int32_t out = defVal;
    M.GetFieldVal<int32_t>(st, "valueInt", out);
    return out;
}

inline float ReadItemTagFloat(sk_mono::MonoApi& M, sk_mono::MonoObject* item, const std::string& key, float defVal = 0.f) {
    auto* st = GetItemTagState(M, item, key, false);
    if (!st) return defVal;
    float out = defVal;
    M.GetFieldVal<float>(st, "valueFloat", out);
    return out;
}

inline bool SetItemTagFloat(sk_mono::MonoApi& M, sk_mono::MonoObject* item, const std::string& key, float v, bool create = false) {
    auto* st = GetItemTagState(M, item, key, create);
    if (!st) return false;
    auto* sk = M.object_get_class(st);
    const int kR4[1] = { sk_mono::MONO_TYPE_R4 };
    if (auto* m = M.FindMethodExact(sk, "SetFloat", 1, kR4)) {
        void* a[1] = { &v };
        M.Invoke(m, st, a, nullptr);
    } else {
        M.SetFieldVal<float>(st, "valueFloat", v);
    }
    if (auto* mE = M.FindMethod(sk, "Enable", 0)) M.Invoke(mE, st, nullptr, nullptr);
    return true;
}

inline bool DisableItemTag(sk_mono::MonoApi& M, sk_mono::MonoObject* item, const std::string& key) {
    if (!item || key.empty()) return false;
    auto* tagSys = M.GetFieldObj(item, "<state>k__BackingField");
    if (!tagSys) return false;
    if (auto* m = M.FindMethodStr1(M.object_get_class(tagSys), "DisableTag")) {
        auto* ks = M.NewString(key.c_str());
        void* a[1] = { ks };
        M.Invoke(m, tagSys, a, nullptr);
        return true;
    }
    return false;
}

// ---- Single Item Mutation Helpers (100% Tag-Guarded & Exact Signatures) ----
inline void AppraiseItem(sk_mono::MonoApi& M, sk_mono::MonoObject* item) {
    if (!item) return;
    auto* feats = M.GetFieldObj(item, "itemFeatures");
    std::vector<sk_mono::MonoObject*> fl;
    if (!feats || !M.ReadListObjects(feats, fl)) return;
    for (auto* f : fl) {
        if (!f) continue;
        auto* fk = M.object_get_class(f);
        if (auto* m = M.FindMethod(fk, "SetFeatureDiscovered", 1)) {
            uint8_t t = 1; void* a[1] = { &t }; M.Invoke(m, f, a, nullptr);
        }
        if (auto* m = M.FindMethod(fk, "SetExposed", 1)) {
            uint8_t t = 1; void* a[1] = { &t }; M.Invoke(m, f, a, nullptr);
        }
        M.SetFieldVal<uint8_t>(f, "isFeatureExposed", 1);
        M.SetFieldVal<uint8_t>(f, "isFeatureDiscovered", 1);
    }
    if (auto* mV = M.FindMethod(M.object_get_class(item), "Validate", 0)) M.Invoke(mV, item, nullptr, nullptr);
}

inline void LaunderItem(sk_mono::MonoApi& M, sk_mono::MonoObject* item) {
    if (!item) return;
    if (auto* kS = M.GameClass("StolenHelper")) {
        bool stolen = false;
        void* a1[1] = { item };
        if (auto* mIs = M.FindMethod(kS, "IsStolenItem", 1)) UnboxRet(M, M.Invoke(mIs, nullptr, a1, nullptr), stolen);
        if (stolen) {
            if (auto* m = M.FindMethod(kS, "RemoveStolenStatus", 1)) M.Invoke(m, nullptr, a1, nullptr);
            int32_t zero = 0;
            void* a2[2] = { item, &zero };
            if (auto* m = M.FindMethod(kS, "SetHeat", 2)) M.Invoke(m, nullptr, a2, nullptr);
            if (auto* mV = M.FindMethod(M.object_get_class(item), "Validate", 0)) M.Invoke(mV, item, nullptr, nullptr);
        }
    }
}

inline void StripItemContraband(sk_mono::MonoApi& M, sk_mono::MonoObject* item) {
    if (!item) return;
    auto* ik = M.object_get_class(item);
    if (auto* m = M.FindMethod(ik, "RemoveContrabandFeature", 0)) M.Invoke(m, item, nullptr, nullptr);
    if (auto* m = M.FindMethod(ik, "RemoveRestrictedFeature", 0)) M.Invoke(m, item, nullptr, nullptr);
    if (auto* m = M.FindMethod(ik, "Validate", 0)) M.Invoke(m, item, nullptr, nullptr);
}

inline bool SetItemGenuine(sk_mono::MonoApi& M, sk_mono::MonoObject* item) {
    if (!item) return false;
    bool hit = false;
    std::string cigTag = GetStaticConstStr(M, "InsCigaretteHelper", "CIGARETTE_TAG");
    if (!cigTag.empty() && ItemHasTagStr(M, item, cigTag)) {
        if (auto* k = M.GameClass("InsCigaretteHelper")) {
            if (auto* m = M.FindMethod(k, "SetGenuine", 1)) { void* a[1] = { item }; M.Invoke(m, nullptr, a, nullptr); hit = true; }
        }
    }
    std::string stTag = GetStaticConstStr(M, "InsStampHelper", "FOOD_STAMP_TAG");
    if (!stTag.empty() && ItemHasTagStr(M, item, stTag)) {
        if (auto* k = M.GameClass("InsStampHelper")) {
            const int kS[2] = { -1, sk_mono::MONO_TYPE_I4 };
            if (auto* m = M.FindMethodExact(k, "SetGenuine", 2, kS)) {
                int32_t amt = ReadItemTagInt(M, item, "STAMP_AMOUNT", 100);
                if (amt <= 0) amt = 100;
                void* a[2] = { item, &amt };
                M.Invoke(m, nullptr, a, nullptr);
                hit = true;
            }
        }
    }
    std::string injTag = GetStaticConstStr(M, "InsInjectorHelper", "INS_INJECTOR_TAG");
    if (!injTag.empty() && ItemHasTagStr(M, item, injTag)) {
        if (auto* k = M.GameClass("InsInjectorHelper")) {
            if (auto* m = M.FindMethod(k, "SetGenuine", 1)) { void* a[1] = { item }; M.Invoke(m, nullptr, a, nullptr); hit = true; }
        }
    }
    return hit;
}

inline bool MaxItemDurabilityAndUses(sk_mono::MonoApi& M, sk_mono::MonoObject* item) {
    if (!item) return false;
    bool hit = false;
    if (auto* kD = M.GameClass("DurabilityHelper")) {
        if (auto* mGet = M.FindMethod(kD, "GetMaxDurability", 1)) {
            void* a[1] = { item };
            int32_t maxD = 0;
            if (UnboxRet(M, M.Invoke(mGet, nullptr, a, nullptr), maxD) && maxD > 0) {
                const int k4[4] = { -1, sk_mono::MONO_TYPE_I4, sk_mono::MONO_TYPE_I4, sk_mono::MONO_TYPE_I4 };
                if (auto* mSet = M.FindMethodExact(kD, "SetDurability", 4, k4)) {
                    void* s[4] = { item, &maxD, &maxD, &maxD };
                    M.Invoke(mSet, nullptr, s, nullptr);
                    hit = true;
                }
            }
        }
    }
    std::string uTag = GetStaticConstStr(M, "UseCountHelper", "USE_COUNT_ITEM_TAG");
    if (!uTag.empty() && ItemHasTagStr(M, item, uTag)) {
        std::string maxKey = GetStaticConstStr(M, "UseCountHelper", "MAX_USE_COUNT_INT");
        int32_t maxU = ReadItemTagInt(M, item, maxKey, 99);
        if (maxU <= 0) maxU = 99;
        if (auto* kU = M.GameClass("UseCountHelper")) {
            const int k2[2] = { -1, sk_mono::MONO_TYPE_I4 };
            if (auto* m = M.FindMethodExact(kU, "SetCurrentUseCount", 2, k2)) {
                void* a[2] = { item, &maxU };
                M.Invoke(m, nullptr, a, nullptr);
                hit = true;
            }
        }
    }
    return hit;
}

inline bool JackpotScratcher(sk_mono::MonoApi& M, sk_mono::MonoObject* item) {
    if (!item) return false;
    std::string scTag = GetStaticConstStr(M, "ScratcherHelper", "SCRATCHER_TAG");
    if (scTag.empty() || !ItemHasTagStr(M, item, scTag)) return false;
    auto* kSc = M.GameClass("ScratcherHelper");
    if (!kSc) return false;
    int32_t sym = 1;
    M.GetStaticVal<int32_t>(kSc, "NUTRIFRUIT_SYMBOL", sym);
    if (auto* mS = M.FindMethod(kSc, "SetSymbol", 4)) {
        int32_t luckDir = 1;
        for (int32_t idx = 0; idx < 3; ++idx) {
            void* a[4] = { item, &idx, &sym, &luckDir };
            M.Invoke(mS, nullptr, a, nullptr);
        }
    }
    if (auto* mU = M.FindMethod(kSc, "UpdateValue", 1)) {
        void* a[1] = { item };
        M.Invoke(mU, nullptr, a, nullptr);
    }
    return true;
}

inline bool WinLotteryTicket(sk_mono::MonoApi& M, sk_mono::MonoObject* ps, sk_mono::MonoObject* item) {
    if (!ps || !item) return false;
    std::string win = M.GetFieldStr(ps, "currentWinningLotteryNumber");
    if (win.empty()) return false;
    std::string ltTag = GetStaticConstStr(M, "LotteryHelper", "LOTTERY_TICKET_TAG");
    if (ltTag.empty() || !ItemHasTagStr(M, item, ltTag)) return false;
    auto* kL = M.GameClass("LotteryHelper");
    if (kL) {
        if (auto* mS = M.FindMethod(kL, "SetSpawnLuck", 2)) {
            int32_t bigLuck = 100;
            void* a[2] = { item, &bigLuck };
            M.Invoke(mS, nullptr, a, nullptr);
        }
    }
    std::string numKey = GetStaticConstStr(M, "LotteryHelper", "LOTTERY_NUMBER_TAG");
    if (!numKey.empty()) {
        SetItemTagStr(M, item, numKey, win, false);
        if (auto* mV = M.FindMethod(M.object_get_class(item), "Validate", 0)) M.Invoke(mV, item, nullptr, nullptr);
        return true;
    }
    return false;
}

inline bool PurifyWaterItem(sk_mono::MonoApi& M, sk_mono::MonoObject* item) {
    if (!item) return false;
    std::string wTag = GetStaticConstStr(M, "WaterHelper", "LIQUID_CONTAINER_TAG");
    if (wTag.empty() || !ItemHasTagStr(M, item, wTag)) return false;
    auto* kW = M.GameClass("WaterHelper");
    if (!kW) return false;
    void* a[1] = { item };
    if (auto* m = M.FindMethod(kW, "FillWithPureWater", 1)) { M.Invoke(m, nullptr, a, nullptr); return true; }
    return false;
}

inline bool LabPureChemItem(sk_mono::MonoApi& M, sk_mono::MonoObject* item) {
    if (!item) return false;
    std::string cTag = GetStaticConstStr(M, "ChemicalProductHelper", "CHEMICAL_PRODUCT_TAG");
    if (cTag.empty() || !ItemHasTagStr(M, item, cTag)) return false;
    std::string pKey = GetStaticConstStr(M, "ChemicalProductHelper", "CHEMICAL_PRODUCT_PURITY_TAG");
    if (!pKey.empty()) SetItemTagInt(M, item, pKey, 100, false);
    if (auto* kC = M.GameClass("ChemicalProductHelper")) {
        if (auto* mG = M.FindMethod(kC, "GradeProduct", 1)) {
            void* a[1] = { item };
            M.Invoke(mG, nullptr, a, nullptr);
        }
    }
    return true;
}

inline bool ShrinkItem1x1(sk_mono::MonoApi& M, sk_mono::MonoObject* item) {
    if (!item) return false;
    auto* kGSB = M.GameClass("GridShapeBuilder");
    if (!kGSB) return false;
    auto* curShape = M.GetFieldObj(item, "<shape>k__BackingField");
    if (!curShape) return false;
    auto* builder = M.object_new(M.domain, kGSB);
    if (!builder) return false;
    const int kC1[1] = { -1 };
    auto* mCtor = M.FindMethodExact(kGSB, ".ctor", 1, kC1);
    if (!mCtor) return false;
    // Pick the constructor taking GridShape (not GridShapeBuilder)
    void* iter = nullptr;
    sk_mono::MonoMethod* mm = nullptr;
    while ((mm = M.class_get_methods(kGSB, &iter)) != nullptr) {
        if (strcmp(M.method_get_name(mm), ".ctor") != 0) continue;
        auto* sig = M.method_signature(mm);
        if (!sig || M.signature_get_param_count(sig) != 1) continue;
        void* piter = nullptr;
        auto* pt = M.signature_get_params(sig, &piter);
        if (M.GetTypeName(pt).find("GridShapeBuilder") == std::string::npos) {
            mCtor = mm;
            break;
        }
    }
    std::string err;
    void* ca[1] = { curShape };
    M.Invoke(mCtor, builder, ca, &err);
    if (!err.empty()) return false;
    const int kF3[3] = { sk_mono::MONO_TYPE_I4, sk_mono::MONO_TYPE_I4, sk_mono::MONO_TYPE_U1 };
    if (auto* mFill = M.FindMethodExact(kGSB, "SetDataFill", 3, kF3)) {
        int32_t w = 1, h = 1; uint8_t one = 1;
        void* fa[3] = { &w, &h, &one };
        M.Invoke(mFill, builder, fa, &err);
    }
    if (auto* mBuild = M.FindMethod(kGSB, "Build", 0)) {
        if (auto* newShape = M.Invoke(mBuild, builder, nullptr, &err)) {
            if (auto* mSet = M.FindMethod(M.object_get_class(item), "SetShape", 1)) {
                void* sa[1] = { newShape };
                M.Invoke(mSet, item, sa, &err);
                if (auto* mV = M.FindMethod(M.object_get_class(item), "Validate", 0)) M.Invoke(mV, item, nullptr, nullptr);
                return err.empty();
            }
        }
    }
    return false;
}

inline bool TryPlaceItemInStore(sk_mono::MonoApi& M, sk_mono::MonoObject* ps, sk_mono::MonoObject* item) {
    if (!ps || !item) return false;
    auto* kPS = M.GameClass("PlayerStore");
    auto* mInv = M.FindMethod(kPS, "GetStoreInventory", 0);
    auto* inv = M.Invoke(mInv, ps, nullptr, nullptr);
    if (!inv) return false;
    auto* ik = M.object_get_class(inv);
    if (auto* mTry = M.FindMethod(ik, "TryFindOneValidInventorySlot", 1)) {
        void* a[1] = { item };
        auto* slot = M.Invoke(mTry, inv, a, nullptr);
        if (slot) {
            auto* sk = M.object_get_class(slot);
            bool valid = false;
            if (auto* mV = M.FindMethod(sk, "IsValid", 0)) {
                UnboxRet(M, M.Invoke(mV, slot, nullptr, nullptr), valid);
            }
            if (valid) {
                if (auto* mAcc = M.FindMethod(sk, "AcceptUnchecked", 0)) {
                    std::string err;
                    M.Invoke(mAcc, slot, nullptr, &err);
                    return err.empty();
                }
            }
        }
    }
    return false;
}

inline bool TryPlaceItemSmart(sk_mono::MonoApi& M, sk_mono::MonoObject* ps, sk_mono::MonoObject* item, int targetMode, bool destroyOnFail = false) {
    if (!ps || !item) return false;
    auto tryGraph = [&](sk_mono::MonoObject* storage) -> bool {
        if (!storage) return false;
        auto* kGU = M.GameClass("GraphUtils");
        if (!kGU) return false;
        auto* mAdd = M.FindMethod(kGU, "TryAddInto", 2);
        if (!mAdd) return false;
        void* a[2] = { storage, item };
        bool ok = false;
        std::string err;
        if (UnboxRet(M, M.Invoke(mAdd, nullptr, a, &err), ok) && ok && err.empty()) return true;
        return false;
    };
    sk_mono::MonoObject* front = nullptr;
    sk_mono::MonoObject* back = nullptr;
    if (auto* kEE = M.GameClass("EmporiumEntry")) {
        sk_mono::MonoObject* ee = M.GetStaticObj(kEE, "<Instance>k__BackingField");
        if (!ee) if (auto* mI = M.FindMethod(kEE, "get_Instance", 0)) ee = M.Invoke(mI, nullptr, nullptr, nullptr);
        if (ee) {
            front = M.GetFieldObj(ee, "<frontInvinvElement>k__BackingField");
            back  = M.GetFieldObj(ee, "<backInvinvElement>k__BackingField");
        }
    }
    bool placed = false;
    if (targetMode == 1) {
        placed = tryGraph(front);
    } else if (targetMode == 2) {
        placed = tryGraph(back);
    } else if (targetMode == 3) {
        placed = TryPlaceItemInStore(M, ps, item);
    } else {
        // 0 = Auto: Front -> Back -> Main Bag
        placed = tryGraph(front);
        if (!placed) placed = tryGraph(back);
        if (!placed) placed = TryPlaceItemInStore(M, ps, item);
    }
    if (!placed && destroyOnFail) {
        if (auto* kGU = M.GameClass("GraphUtils")) {
            if (auto* mD = M.FindMethod(kGU, "DestroyIfUnplaced", 2)) {
                auto* why = M.NewString("mod_spawn");
                void* a[2] = { item, why };
                M.Invoke(mD, nullptr, a, nullptr);
            }
        }
    }
    return placed;
}

inline bool BoostAnimalGenetics(sk_mono::MonoApi& M, sk_mono::MonoObject* item, bool matureAndMaxTraits) {
    if (!item) return false;
    std::string aTag = GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_ITEM_TAG");
    if (aTag.empty() || !ItemHasTagStr(M, item, aTag)) return false;
    auto* kH = M.GameClass("HusbandryHelper");
    if (!kH) return false;
    // Skip dead animals safely
    bool dead = false;
    if (auto* mDead = M.FindMethod(kH, "IsAnimalDead", 1)) {
        void* a1[1] = { item };
        UnboxRet(M, M.Invoke(mDead, nullptr, a1, nullptr), dead);
        if (dead) return false;
    }
    DisableItemTag(M, item, GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_PRION_TAG"));
    DisableItemTag(M, item, GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_DISEASED_TAG"));
    DisableItemTag(M, item, GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_IS_STARVING_TAG"));

    std::string hKey = GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_HEALTH_TAG");
    std::string mhKey = GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_MAX_HEALTH_TAG");
    float maxH = ReadItemTagFloat(M, item, mhKey, 100.f);
    if (maxH <= 0.f) maxH = 100.f;
    if (!hKey.empty()) SetItemTagFloat(M, item, hKey, maxH, false);

    float maxHun = 100.f;
    if (auto* mMH = M.FindMethod(kH, "GetMaxHunger", 1)) {
        void* a1[1] = { item };
        float mh = 0.f;
        if (UnboxRet(M, M.Invoke(mMH, nullptr, a1, nullptr), mh) && mh > 0.f) maxHun = mh;
    }
    std::string hunKey = GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_HUNGER_TAG");
    if (!hunKey.empty()) SetItemTagFloat(M, item, hunKey, maxHun, false);

    if (matureAndMaxTraits) {
        std::string ferKey = GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_FERTILITY_TAG");
        std::string grwKey = GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_GROWTH_RATE_TAG");
        if (!ferKey.empty()) SetItemTagInt(M, item, ferKey, 100, false);
        if (!grwKey.empty()) SetItemTagInt(M, item, grwKey, 100, false);

        sk_mono::MonoObject* sp = nullptr;
        if (auto* mSp = M.FindMethod(kH, "GetSpecies", 1)) {
            void* a1[1] = { item };
            sp = M.Invoke(mSp, nullptr, a1, nullptr);
        }
        if (sp) {
            // Mature age to last growthStages entry
            int32_t adultAge = 10;
            if (auto* gsObj = M.GetFieldObj(sp, "growthStages")) {
                auto* arr = reinterpret_cast<sk_mono::MonoArray*>(gsObj);
                uintptr_t len = M.array_length ? M.array_length(arr) : 0;
                if (len > 0 && M.array_addr_with_size) {
                    int32_t* p = reinterpret_cast<int32_t*>(M.array_addr_with_size(arr, (int)sizeof(int32_t), len - 1));
                    if (p && *p > 0) adultAge = *p;
                }
            }
            std::string ageKey = GetStaticConstStr(M, "HusbandryHelper", "ANIMAL_AGE_TAG");
            if (!ageKey.empty()) SetItemTagInt(M, item, ageKey, adultAge, false);

            // Optimize all genetic traits via GeneticHelper.SetTrait using StatHigherIsBetter + geneticBaseValues
            auto* kG = M.GameClass("GeneticHelper");
            auto* mSetT = kG ? M.FindMethod(kG, "SetTrait", 4) : nullptr;
            auto* higherDict = M.GetStaticObj(kH, "StatHigherIsBetter");
            auto* baseDict = M.GetFieldObj(sp, "geneticBaseValues");
            auto* traitList = M.GetFieldObj(sp, "geneticTraitIDs");
            std::vector<sk_mono::MonoObject*> traits;
            if (mSetT && traitList && M.ReadListObjects(traitList, traits)) {
                auto* mHHas = higherDict ? M.FindMethod(M.object_get_class(higherDict), "ContainsKey", 1) : nullptr;
                auto* mHGet = higherDict ? M.FindMethod(M.object_get_class(higherDict), "get_Item", 1) : nullptr;
                auto* mBHas = baseDict ? M.FindMethod(M.object_get_class(baseDict), "ContainsKey", 1) : nullptr;
                auto* mBGet = baseDict ? M.FindMethod(M.object_get_class(baseDict), "get_Item", 1) : nullptr;
                for (auto* tObj : traits) {
                    if (!tObj) continue;
                    bool higher = true;
                    if (higherDict && mHHas && mHGet) {
                        bool has = false; void* ka[1] = { tObj };
                        if (UnboxRet(M, M.Invoke(mHHas, higherDict, ka, nullptr), has) && has) {
                            UnboxRet(M, M.Invoke(mHGet, higherDict, ka, nullptr), higher);
                        }
                    }
                    float baseVal = 0.f; bool hasBase = false;
                    if (baseDict && mBHas && mBGet) {
                        bool has = false; void* ka[1] = { tObj };
                        if (UnboxRet(M, M.Invoke(mBHas, baseDict, ka, nullptr), has) && has) {
                            hasBase = UnboxRet(M, M.Invoke(mBGet, baseDict, ka, nullptr), baseVal);
                        }
                    }
                    float target = hasBase && baseVal > 0.f
                        ? (higher ? baseVal * 2.0f : std::max(0.1f, baseVal * 0.5f))
                        : (higher ? 100.f : 1.f);
                    void* sa[4] = { item, sp, tObj, &target };
                    M.Invoke(mSetT, nullptr, sa, nullptr);
                }
            }
        }
        if (auto* mSpr = M.FindMethod(kH, "TryChangeSprite", 1)) {
            void* a1[1] = { item };
            M.Invoke(mSpr, nullptr, a1, nullptr);
        }
    }
    return true;
}

// tier: 0=Best, 1=High, 2=Game Default (no-op)
inline int ApplyItemBestQuality(sk_mono::MonoApi& M, sk_mono::MonoObject* item, int tier) {
    if (!item || tier >= 2) return 0;
    int touched = 0;
    // 1. Durability
    if (auto* kD = M.GameClass("DurabilityHelper")) {
        if (auto* mGet = M.FindMethod(kD, "GetMaxDurability", 1)) {
            int32_t maxD = 0; void* a1[1] = { item };
            if (UnboxRet(M, M.Invoke(mGet, nullptr, a1, nullptr), maxD) && maxD > 0) {
                int32_t target = (tier == 0) ? maxD : std::max(1, maxD * 85 / 100);
                const int k2[2] = { -1, sk_mono::MONO_TYPE_I4 };
                if (auto* mSet = M.FindMethodExact(kD, "SetCurrentDurability", 2, k2)) {
                    void* a[2] = { item, &target }; M.Invoke(mSet, nullptr, a, nullptr); touched++;
                }
            }
        }
    }
    // 2. Power / Battery
    std::string pTag = GetStaticConstStr(M, "PowerHelper", "POWER_SOURCE_ITEM_TAG");
    if (!pTag.empty() && ItemHasTagStr(M, item, pTag)) {
        std::string maxKey = GetStaticConstStr(M, "PowerHelper", "POWER_SOURCE_ITEM_MAX_ENERGY");
        int32_t maxE = ReadItemTagInt(M, item, maxKey, 100);
        if (maxE <= 0) maxE = 100;
        int32_t target = (tier == 0) ? maxE : std::max(1, maxE * 85 / 100);
        if (auto* kP = M.GameClass("PowerHelper")) {
            const int k2[2] = { -1, sk_mono::MONO_TYPE_I4 };
            if (auto* mS = M.FindMethodExact(kP, "SetPowerSourceAt", 2, k2)) {
                void* a[2] = { item, &target }; M.Invoke(mS, nullptr, a, nullptr); touched++;
            }
        }
    }
    // 3. UseCount
    std::string uTag = GetStaticConstStr(M, "UseCountHelper", "USE_COUNT_ITEM_TAG");
    if (!uTag.empty() && ItemHasTagStr(M, item, uTag)) {
        std::string maxKey = GetStaticConstStr(M, "UseCountHelper", "MAX_USE_COUNT_INT");
        int32_t maxU = ReadItemTagInt(M, item, maxKey, 1);
        if (maxU > 0) {
            if (auto* kU = M.GameClass("UseCountHelper")) {
                const int k2[2] = { -1, sk_mono::MONO_TYPE_I4 };
                if (auto* m = M.FindMethodExact(kU, "SetCurrentUseCount", 2, k2)) {
                    void* a[2] = { item, &maxU }; M.Invoke(m, nullptr, a, nullptr); touched++;
                }
            }
        }
    }
    // 4. IngotPurity
    std::string iTag = GetStaticConstStr(M, "IngotPurityHelper", "INGOT_PURITY_TAG");
    if (!iTag.empty() && ItemHasTagStr(M, item, iTag)) {
        std::string pStr = GetStaticConstStr(M, "IngotPurityHelper", tier == 0 ? "INGOT_PURITY_PERFECT" : "INGOT_PURITY_HIGH");
        if (!pStr.empty()) {
            if (auto* kI = M.GameClass("IngotPurityHelper")) {
                if (auto* m = M.FindMethod(kI, "SetPurity", 2)) {
                    auto* ms = M.NewString(pStr.c_str()); void* a[2] = { item, ms }; M.Invoke(m, nullptr, a, nullptr); touched++;
                }
            }
        }
    }
    // 5. Water container (exclude big water tanks)
    std::string wTag = GetStaticConstStr(M, "WaterHelper", "LIQUID_CONTAINER_TAG");
    std::string wtTag = GetStaticConstStr(M, "WaterTankHelper", "WATER_TANK_TAG");
    if (!wTag.empty() && ItemHasTagStr(M, item, wTag) && (wtTag.empty() || !ItemHasTagStr(M, item, wtTag))) {
        if (auto* kW = M.GameClass("WaterHelper")) {
            void* a1[1] = { item };
            if (auto* mE = M.FindMethod(kW, "EmptyContainer", 1)) M.Invoke(mE, nullptr, a1, nullptr);
            if (auto* mF = M.FindMethod(kW, tier == 0 ? "FillWithPureWater" : "FillWithHighQualityWater", 1)) M.Invoke(mF, nullptr, a1, nullptr);
            if (auto* kSp = M.GameClass("SpriteHelper")) {
                if (auto* mU = M.FindMethod(kSp, "UpdateWaterContainerSprite", 1)) M.Invoke(mU, nullptr, a1, nullptr);
            }
            touched++;
        }
    }
    // 6. Canteen
    std::string cnTag = GetStaticConstStr(M, "CanteenHelper", "CANTEEN_TAG");
    if (!cnTag.empty() && ItemHasTagStr(M, item, cnTag)) {
        int32_t maxC = ReadItemTagInt(M, item, GetStaticConstStr(M, "CanteenHelper", "CANTEEN_MAX_TAG"), 100);
        if (maxC <= 0) maxC = 100;
        SetItemTagInt(M, item, GetStaticConstStr(M, "CanteenHelper", "CANTEEN_CURRENT_TAG"), maxC, false);
        touched++;
    }
    // 7. Legacy Liquid Container
    std::string llTag = GetStaticConstStr(M, "LiquidContainerHelper", "LIQUID_CONTAINER_TAG");
    if (!llTag.empty() && ItemHasTagStr(M, item, llTag)) {
        int32_t maxL = ReadItemTagInt(M, item, GetStaticConstStr(M, "LiquidContainerHelper", "LIQUID_CONTAINER_MAX"), 100);
        if (maxL <= 0) maxL = 100;
        SetItemTagInt(M, item, GetStaticConstStr(M, "LiquidContainerHelper", "LIQUID_CONTAINER_CURRENT"), maxL, false);
        touched++;
    }
    // 8. Gun Condition (EquipmentCondition: New=0, Excellent=1)
    std::string gTag = GetStaticConstStr(M, "GunHelper", "GUN_FIREPOWER_TAG");
    if (!gTag.empty() && ItemHasTagStr(M, item, gTag)) {
        if (auto* kG = M.GameClass("GunHelper")) {
            if (auto* mC = M.FindMethod(kG, "SetEquipmentCondition", 2)) {
                int32_t cond = (tier == 0) ? 0 : 1;
                void* a[2] = { item, &cond }; M.Invoke(mC, nullptr, a, nullptr); touched++;
            }
        }
    }
    // 9. Gun Frame Print Quality
    std::string gfTag = GetStaticConstStr(M, "GunFrameHelper", "GUN_FRAME_TAG");
    if (!gfTag.empty() && ItemHasTagStr(M, item, gfTag)) {
        if (auto* kGF = M.GameClass("GunFrameHelper")) {
            if (auto* mPQ = M.FindMethod(kGF, "SetPrintQuality", 2)) {
                int32_t pq = (tier == 0) ? 100 : 85;
                void* a[2] = { item, &pq }; M.Invoke(mPQ, nullptr, a, nullptr); touched++;
            }
        }
    }
    // 10. Armor
    std::string arTag = GetStaticConstStr(M, "ArmorHelper", "ARMOR_TAG");
    if (!arTag.empty() && ItemHasTagStr(M, item, arTag)) {
        if (auto* kA = M.GameClass("ArmorHelper")) {
            if (auto* mR = M.FindMethod(kA, "RepairArmorWithoutLoss", 1)) {
                void* a1[1] = { item }; M.Invoke(mR, nullptr, a1, nullptr); touched++;
            }
        }
    }
    // 11. Fresh Food
    std::string ffTag = GetStaticConstStr(M, "ConstHelper", "FRESH_FOOD_TAG");
    if (!ffTag.empty() && ItemHasTagStr(M, item, ffTag)) {
        if (auto* kFF = M.GameClass("FoodItemHelper")) {
            const int k2[2] = { -1, sk_mono::MONO_TYPE_I4 };
            if (auto* mI = M.FindMethodExact(kFF, "InitFreshFood", 2, k2)) {
                int32_t fresh = (tier == 0) ? 100 : 85;
                void* a[2] = { item, &fresh }; M.Invoke(mI, nullptr, a, nullptr); touched++;
            }
        }
    }
    // 12. Berry
    std::string brTag = GetStaticConstStr(M, "WineHelper", "BERRY_TAG");
    if (!brTag.empty() && ItemHasTagStr(M, item, brTag)) {
        if (auto* kW = M.GameClass("WineHelper")) {
            const int k3[3] = { -1, sk_mono::MONO_TYPE_I4, sk_mono::MONO_TYPE_I4 };
            if (auto* mB = M.FindMethodExact(kW, "SetBerryCondition", 3, k3)) {
                int32_t cond = (tier == 0) ? 100 : 85, var = 0;
                void* a[3] = { item, &cond, &var }; M.Invoke(mB, nullptr, a, nullptr); touched++;
            }
        }
    }
    // 13. Chemical Product
    if (LabPureChemItem(M, item)) touched++;
    // 14. Live Animal
    if (BoostAnimalGenetics(M, item, tier == 0)) touched++;
    return touched;
}

inline int SpawnAndPlaceKit(sk_mono::MonoApi& M, sk_mono::MonoObject* ps, const std::vector<std::pair<const char*, int>>& spec) {
    if (!ps) return 0;
    auto* kIS = M.GameClass("ItemSpawner");
    auto* mIS = kIS ? M.FindMethod(kIS, "Spawn", 1) : nullptr;
    if (!mIS) return 0;
    int placed = 0;
    for (const auto& kv : spec) {
        for (int i = 0; i < kv.second; ++i) {
            auto* idStr = M.NewString(kv.first);
            void* a[1] = { idStr };
            if (auto* it = M.Invoke(mIS, nullptr, a, nullptr)) {
                ApplyItemBestQuality(M, it, C.spawnQuality);
                if (C.spawnAutoAppraise) AppraiseItem(M, it);
                if (C.spawnAutoLaunder) LaunderItem(M, it);
                if (TryPlaceItemSmart(M, ps, it, C.spawnTarget, true)) placed++;
            }
        }
    }
    return placed;
}

inline sk_mono::MonoObject* GetLiveHoveredOrSelectedItem(sk_mono::MonoApi& M) {
    if (auto* kH = M.GameClass("ItemMouseHandler")) {
        if (auto* cur = M.GetStaticObj(kH, "current")) {
            if (auto* it = M.GetFieldObj(cur, "currentItem")) return it;
        }
    }
    if (auto* kS = M.GameClass("ItemSelectHandler")) {
        if (auto* cur = M.GetStaticObj(kS, "current")) {
            if (auto* it = M.GetFieldObj(cur, "currentItem")) return it;
        }
    }
    return nullptr;
}

inline sk_mono::MonoObject* GetTargetItem(MainThreadCtx& ctx) {
    if (ctx.pinnedItem.Valid()) return ctx.pinnedItem.Get();
    return GetLiveHoveredOrSelectedItem(ctx.M);
}

// ---- Dynamic Item Catalog Loader ----
inline int ClassifyItemId(const std::string& id, bool& outInternal) {
    outInternal = false;
    std::string lo = id;
    std::transform(lo.begin(), lo.end(), lo.begin(), ::tolower);
    if (lo.find("debug") != std::string::npos || lo.find("test") != std::string::npos ||
        lo.find("placeholder") != std::string::npos || lo.find("story") != std::string::npos ||
        lo.find("dev_") != std::string::npos || lo.find("unused") != std::string::npos) {
        outInternal = true;
    }
    if (lo.find("gun") != std::string::npos || lo.find("pistol") != std::string::npos ||
        lo.find("rifle") != std::string::npos || lo.find("shotgun") != std::string::npos ||
        lo.find("ammo") != std::string::npos || lo.find("knife") != std::string::npos ||
        lo.find("bullet") != std::string::npos) return 1;
    if (lo.find("med") != std::string::npos || lo.find("pill") != std::string::npos ||
        lo.find("drug") != std::string::npos || lo.find("chem") != std::string::npos ||
        lo.find("inject") != std::string::npos || lo.find("acid") != std::string::npos ||
        lo.find("vaccine") != std::string::npos || lo.find("bandage") != std::string::npos) return 2;
    if (lo.find("water") != std::string::npos || lo.find("food") != std::string::npos ||
        lo.find("beer") != std::string::npos || lo.find("wine") != std::string::npos ||
        lo.find("meat") != std::string::npos || lo.find("nutri") != std::string::npos ||
        lo.find("cheese") != std::string::npos || lo.find("snack") != std::string::npos) return 3;
    if (lo.find("seed") != std::string::npos || lo.find("plant") != std::string::npos ||
        lo.find("fish") != std::string::npos || lo.find("dna") != std::string::npos ||
        lo.find("cap") != std::string::npos || lo.find("berry") != std::string::npos ||
        lo.find("rat") != std::string::npos || lo.find("cage") != std::string::npos) return 4;
    if (lo.find("tool") != std::string::npos || lo.find("mod") != std::string::npos ||
        lo.find("battery") != std::string::npos || lo.find("chip") != std::string::npos ||
        lo.find("card") != std::string::npos || lo.find("key") != std::string::npos ||
        lo.find("machine") != std::string::npos || lo.find("scanner") != std::string::npos) return 5;
    return 6;
}

inline std::string StripUnityRichText(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    bool inTag = false;
    for (char c : s) {
        if (c == '<') { inTag = true; continue; }
        if (c == '>') { inTag = false; continue; }
        if (!inTag) out.push_back(c);
    }
    size_t l = 0;
    while (l < out.size() && (out[l] == ' ' || out[l] == '\t' || out[l] == '\r' || out[l] == '\n')) l++;
    size_t r = out.size();
    while (r > l && (out[r - 1] == ' ' || out[r - 1] == '\t' || out[r - 1] == '\r' || out[r - 1] == '\n')) r--;
    return out.substr(l, r - l);
}

inline const wchar_t* TranslateNetUpgradeFallback(const std::string& id) {
    static const struct { const char* id; const wchar_t* sc; } kMap[] = {
        {"BREWER",                     L"酿酒商渠道"},
        {"CHEMIST",                    L"化学家渠道"},
        {"PHARMA",                     L"药剂师渠道"},
        {"MINER",                      L"矿工渠道"},
        {"BREWER_SHAREHOLDER",         L"酿酒财团股东"},
        {"MINER_SHAREHOLDER",          L"矿业财团股东"},
        {"CHEMIST_SHAREHOLDER",        L"化学财团股东"},
        {"PHARMA_SHAREHOLDER",         L"制药财团股东"},
        {"LANDLORD_GRACE",             L"房东宽限期"},
        {"SEC_GRACE",                  L"治安宽限期"},
        {"INSPECTION_INFORMANT",       L"稽查线人"},
        {"BUY_REFERAL",                L"进货渠道引荐"},
        {"SELL_REFERAL",               L"销货渠道引荐"},
        {"CRIMINEL_NETWORK",           L"地下犯罪网络"},
        {"POWER_HIJACK",               L"窃电改装 I"},
        {"POWER_HIJACK2",              L"窃电改装 II"},
        {"POWER_HIJACK3",              L"窃电改装 III"},
        {"COMMERCIAL_POWER",           L"商用供电线路"},
        {"SHOWCASE_I",                 L"展示柜 I"},
        {"SHOWCASE_II",                L"展示柜 II"},
        {"WILD_FIXER",                 L"荒野清道夫 I"},
        {"WILD_FIXER2",                L"荒野清道夫 II"},
        {"WILD_FIXER3",                L"荒野清道夫 III"},
        {"EVIDENCE_REMOVAL",           L"证据清除服务"},
        {"GUTTERFLOW_TAP",             L"下水道水龙头"},
        {"RUSTWATER_TAP",              L"锈水水龙头"},
        {"RUINED_MACHINE_UNLOCK",      L"残破机器解锁"},
        {"RUINED_MACHINE1",            L"残破机器渠道 I"},
        {"RUINED_MACHINE2",            L"残破机器渠道 II"},
        {"RUINED_MACHINE3",            L"残破机器渠道 III"},
        {"RETIRED_FARMER",             L"退休农夫"},
        {"RETIRED_GUNSMITH",           L"退休枪匠"},
        {"RETIRED_CHEMIST",            L"退休化学家"},
        {"RETIRED_RANCHER",            L"退休牧场主"},
        {"WATER_TRADER",               L"水商渠道"},
        {"GUN_PERMIT_I",               L"持枪许可 I"},
        {"GUN_PERMIT_II",              L"持枪许可 II"},
        {"GUN_PERMIT_III",             L"持枪许可 III"},
        {"AMMO_RELOADING",             L"弹药复装工艺"},
        {"MARKETPLACE_REQUESTS",       L"市场采购订单"},
        {"UNDERGROUND_EXCHANGE_ACCESS",L"地下交易所通行证"},
        {"COUNTERFEIT_SPOTTING",       L"假货鉴别训练"},
        {"JACKSON1",                   L"杰克逊渠道 I"},
        {"JACKSON2",                   L"杰克逊渠道 II"},
        {"JACKSON_SPECIAL_STOCK",      L"杰克逊特供库存"},
        {"RENOVATION1",                L"店铺翻新 I"},
        {"RENOVATION2",                L"店铺翻新 II"},
        {"RENOVATION3",                L"店铺翻新 III"},
        {"VENDING_MACHINE",            L"自动售货机"},
        {"VENDING_FOUNTAIN",           L"自动售水机"},
        {"WINEMAKER",                  L"酿酒工坊"},
        {"AQUACULTURE",                L"水产养殖 I"},
        {"AQUACULTURE_II",             L"水产养殖 II"},
        {"PLANT_DNA",                  L"植物基因工程"},
        {"DOSSIER_UPGRADE",            L"档案柜扩容"},
        {"TRASHCAN_UPGRADE",           L"垃圾桶扩容"},
        {"HYPERTECH_SMUGGLER",         L"超科技走私商"},
        {"ENDORSEMENT1",               L"商誉背书 I"},
        {"ENDORSEMENT2",               L"商誉背书 II"},
        {"ENDORSEMENT3",               L"商誉背书 III"},
    };
    for (const auto& kv : kMap) {
        if (id == kv.id) return kv.sc;
    }
    return nullptr;
}

inline const wchar_t* TranslateFactionFallback(const std::string& id) {
    if (id == "LL") return L"下层区";
    if (id == "UL") return L"上层区";
    if (id == "SEC") return L"治安部";
    if (id == "BM") return L"黑市";
    if (id == "REV") return L"革命军";
    if (id == "TOURIST") return L"游客";
    if (id == "CHURCH") return L"教会";
    if (id == "CARTEL") return L"卡特尔";
    return nullptr;
}

inline void LoadItemCatalog(sk_mono::MonoApi& M) {
    std::vector<CatalogItem> built;
    auto* kSp = M.GameClass("CustomUIItemSpawner");
    if (kSp) {
        if (auto* mBG = M.FindMethod(kSp, "BuildGroups", 0)) M.Invoke(mBG, nullptr, nullptr, nullptr);
        sk_mono::MonoObject* listObj = nullptr;
        if (auto* mVI = M.FindMethod(kSp, "VisibleIdentifiers", 0)) listObj = M.Invoke(mVI, nullptr, nullptr, nullptr);
        std::vector<sk_mono::MonoObject*> ids;
        if (listObj) M.ReadListObjects(listObj, ids);
        if (ids.empty()) {
            if (auto* mBS = M.FindMethod(kSp, "BuildShownIdentifiers", 0)) {
                if (auto* l2 = M.Invoke(mBS, nullptr, nullptr, nullptr)) M.ReadListObjects(l2, ids);
            }
        }
        built.reserve(ids.size());
        for (auto* o : ids) {
            if (!o) continue;
            std::string id = M.GetString(reinterpret_cast<sk_mono::MonoString*>(o));
            if (id.empty()) continue;
            CatalogItem ci;
            ci.id = id;
            ci.label = sk_mono::MonoApi::Utf8ToWide(id);
            ci.catIdx = ClassifyItemId(id, ci.isInternal);
            built.push_back(std::move(ci));
        }
    }
    std::sort(built.begin(), built.end(), [](const CatalogItem& a, const CatalogItem& b) {
        return a.id < b.id;
    });
    std::lock_guard<std::mutex> lk(g_snapMtx);
    g_catalog = std::move(built);
    g_mt.catalogLoaded = !g_catalog.empty();
    g_mt.catalogLocIdx = 0;
}

// Incremental zero-stutter localization of catalog items on Unity main thread
inline int StepCatalogLocalization(MainThreadCtx& ctx, size_t maxPerTick = 40) {
    auto& M = ctx.M;
    std::vector<std::pair<size_t, std::string>> batch;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        if (ctx.catalogLocIdx >= g_catalog.size()) return 0;
        size_t end = std::min(g_catalog.size(), ctx.catalogLocIdx + maxPerTick);
        batch.reserve(end - ctx.catalogLocIdx);
        for (size_t i = ctx.catalogLocIdx; i < end; ++i) {
            batch.push_back({ i, g_catalog[i].id });
        }
        ctx.catalogLocIdx = end;
    }

    auto* kDM = M.GameClass("DirectoryMaster");
    const int kSB[2] = { sk_mono::MONO_TYPE_STRING, sk_mono::MONO_TYPE_BOOLEAN };
    auto* mItem = kDM ? M.FindMethodExact(kDM, "Item", 2, kSB) : nullptr;
    auto* kIS = !mItem ? M.GameClass("ItemSpawner") : nullptr;
    auto* mSp = kIS ? M.FindMethod(kIS, "Spawn", 1) : nullptr;
    if (!mItem && !mSp) return 0;

    struct Resolved { size_t idx; std::wstring name; int64_t val; int cells; };
    std::vector<Resolved> out;
    out.reserve(batch.size());
    for (const auto& kv : batch) {
        auto* idStr = M.NewString(kv.second.c_str());
        sk_mono::MonoObject* it = nullptr;
        if (mItem) {
            uint8_t isMod = 0;
            void* a[2] = { idStr, &isMod };
            it = M.Invoke(mItem, nullptr, a, nullptr);
        } else {
            void* a[1] = { idStr };
            it = M.Invoke(mSp, nullptr, a, nullptr);
        }
        if (!it) continue;
        std::string rawNm = StripUnityRichText(M.GetFieldStr(it, "<name>k__BackingField"));
        int64_t val = 0;
        int32_t cells = 0;
        auto* ik = M.object_get_class(it);
        if (auto* mB = M.FindMethod(ik, "GetBaseValue", 0)) UnboxRet(M, M.Invoke(mB, it, nullptr, nullptr), val);
        if (val <= 0) M.GetFieldVal<int64_t>(it, "<unitBaseValue>k__BackingField", val);
        if (auto* mSz = M.FindMethod(ik, "GetItemSize", 0)) UnboxRet(M, M.Invoke(mSz, it, nullptr, nullptr), cells);
        if (auto* mDes = M.FindMethod(ik, "Destroy", 0)) M.Invoke(mDes, it, nullptr, nullptr);
        out.push_back({ kv.first, sk_mono::MonoApi::Utf8ToWide(rawNm), val, (int)cells });
    }

    std::lock_guard<std::mutex> lk(g_snapMtx);
    for (auto& r : out) {
        if (r.idx < g_catalog.size()) {
            auto& ci = g_catalog[r.idx];
            if (!r.name.empty()) ci.displayName = std::move(r.name);
            PinyinIndex pi = BuildPinyinIndex(!ci.displayName.empty() ? ci.displayName : ci.label);
            ci.pyFull = std::move(pi.full);
            ci.pyInit = std::move(pi.initials);
            ci.pySpaced = std::move(pi.spaced);
            ci.pyAltFull = std::move(pi.altFull);
            ci.pyAltInit = std::move(pi.altInit);
            ci.baseValue = r.val;
            ci.cells = r.cells;
            ci.localized = true;
        }
    }
    return (int)out.size();
}

// ---- Execute Single Queued Action ----
inline bool SetNetworkUpgradeLocked(sk_mono::MonoApi& M, const std::string& id) {
    if (id.empty()) return false;
    auto* kNU = M.GameClass("NetworkUpgrade");
    if (!kNU) return false;
    auto* mGet = M.FindMethodStr1(kNU, "GetUpgradeById");
    if (!mGet) return false;
    auto* ms = M.NewString(id.c_str());
    void* a[1] = { ms };
    auto* u = M.Invoke(mGet, nullptr, a, nullptr);
    if (!u) return false;
    M.SetFieldVal<int32_t>(u, "state", 1); // 1=Ready/Closed (IsUnlocked checks state == 2)
    M.SetFieldVal<int32_t>(u, "cooldownCurrent", 0);
    return true;
}

inline void ExecuteAction(MainThreadCtx& ctx, const ModAction& act) {
    auto& M = ctx.M;
    auto* ps = GetPlayerStore(M);

    auto toast = [&](const wchar_t* s) { ctx.lastStatus = s; ShowToast(s); };

    switch (act.id) {
        // ---- Economy ----
        case ACT_SET_CASH:
            if (ps) { SetCashExact(M, ps, (int32_t)C.targetCash); toast(T(L"已设定信用点", L"已設定信用點", L"Credits updated")); }
            break;
        case ACT_ADD_CASH:
            if (ps) { ModCashSafe(M, ps, (int32_t)(act.iArg ? act.iArg : (int)C.cashDelta)); toast(T(L"信用点已增加", L"信用點已增加", L"Credits added")); }
            break;
        case ACT_SUB_CASH:
            if (ps) { ModCashSafe(M, ps, -(int32_t)C.cashDelta); toast(T(L"信用点已减少", L"信用點已減少", L"Credits subtracted")); }
            break;
        case ACT_SET_WILD_FAVOR:
            if (ps) { M.SetFieldVal<int32_t>(ps, "wildFavor", (int32_t)C.targetWildFavor); toast(T(L"已修改荒野好感", L"已修改荒野好感", L"Wild favor set")); }
            break;
        case ACT_SET_RENT:
            if (ps) { M.SetFieldVal<int32_t>(ps, "rentValue", (int32_t)C.targetRent); toast(T(L"已修改房租", L"已修改房租", L"Rent updated")); }
            break;
        case ACT_SET_RENT_DAYS:
            if (ps) { M.SetFieldVal<int32_t>(ps, "dayUntilRent", (int32_t)C.targetRentDays); toast(T(L"已延后交租天数", L"已延後交租天數", L"Rent days updated")); }
            break;
        case ACT_PAY_LOAN:
            if (ps) {
                if (auto* m = M.FindMethod(M.GameClass("PlayerStore"), "PaidLoan", 0)) M.Invoke(m, ps, nullptr, nullptr);
                M.SetFieldVal<int32_t>(ps, "loanValue", 0);
                toast(T(L"贷款已清偿", L"貸款已清償", L"Loan paid off"));
            }
            break;
        case ACT_ZERO_LOAN:
            if (ps) { M.SetFieldVal<int32_t>(ps, "loanValue", (int32_t)C.targetLoan); toast(T(L"贷款金额已设定", L"貸款金額已設定", L"Loan set")); }
            break;
        case ACT_BUYOUT_STORE:
            if (ps) {
                if (auto* m = M.FindMethod(M.GameClass("PlayerStore"), "BuyOutStore", 0)) M.Invoke(m, ps, nullptr, nullptr);
                M.SetFieldVal<uint8_t>(ps, "IsPropertyPaid", 1);
                M.SetFieldVal<uint8_t>(ps, "isPayingMortgage", 0);
                M.SetFieldVal<int32_t>(ps, "mortgageWeekLeft", 0);
                M.SetFieldVal<int32_t>(ps, "rentValue", 0);
                toast(T(L"已买断店铺产权", L"已買斷店鋪產權", L"Store property bought out"));
            }
            break;
        case ACT_PAYOFF_MORTGAGE:
            if (ps) {
                if (auto* m = M.FindMethod(M.GameClass("PlayerStore"), "PayOffMortgage", 0)) M.Invoke(m, ps, nullptr, nullptr);
                M.SetFieldVal<uint8_t>(ps, "IsPropertyPaid", 1);
                M.SetFieldVal<uint8_t>(ps, "isPayingMortgage", 0);
                toast(T(L"按揭已结清", L"按揭已結清", L"Mortgage paid off"));
            }
            break;
        case ACT_SET_MARKUP:
            if (ps) {
                int32_t mk = (int32_t)C.retailMarkup;
                M.SetFieldVal<int32_t>(ps, "retailMarkup", mk);
                M.SetFieldVal<int32_t>(ps, "contrabandMarkupLow", mk);
                M.SetFieldVal<int32_t>(ps, "contrabandMarkupMid", mk);
                M.SetFieldVal<int32_t>(ps, "contrabandMarkupHigh", mk);
                M.SetFieldVal<int32_t>(ps, "contrabandMarkupCritial", mk);
                toast(T(L"加价倍率已应用", L"加價倍率已應用", L"Markup applied"));
            }
            break;
        case ACT_UNLOCK_SHAREHOLDERS:
            if (auto* kNU = M.GameClass("NetworkUpgrade")) {
                static const char* kIds[] = { "BREWER_SHAREHOLDER", "MINER_SHAREHOLDER", "CHEMIST_SHAREHOLDER", "PHARMA_SHAREHOLDER" };
                for (auto* fn : kIds) {
                    if (auto* f = M.FindField(kNU, fn)) {
                        sk_mono::MonoString* idMs = nullptr;
                        M.field_static_get_value(M.GetVTable(kNU), f, &idMs);
                        if (idMs) {
                            if (auto* m = M.FindMethod(kNU, "MarkUnlockedSilently", 1)) {
                                void* a[1] = { idMs };
                                M.Invoke(m, nullptr, a, nullptr);
                            }
                        }
                    }
                }
                toast(T(L"已解锁四大财团股东", L"已解鎖四大財團股東", L"4x Shareholders unlocked"));
            }
            break;

        // ---- Schedule & Env ----
        case ACT_OPEN_SHUTTER:
            if (ps) { if (auto* m = M.FindMethod(M.GameClass("PlayerStore"), "OpenShutter", 0)) M.Invoke(m, ps, nullptr, nullptr); toast(T(L"已拉闸开店", L"已拉閘開店", L"Shutter opened")); }
            break;
        case ACT_END_DAY:
            if (ps) { if (auto* m = M.FindMethod(M.GameClass("PlayerStore"), "EndDay", 0)) M.Invoke(m, ps, nullptr, nullptr); toast(T(L"已结束当天", L"已結束當天", L"Day ended")); }
            break;
        case ACT_ADVANCE_DAY:
            if (auto* kD = M.GameClass("StoreDate")) {
                if (auto* m = M.FindMethod(kD, "AdvanceDay", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
                toast(T(L"日期已推进 +1 天", L"日期已推進 +1 天", L"Date +1 day"));
            }
            break;
        case ACT_SET_DATE:
            if (auto* kD = M.GameClass("StoreDate")) {
                if (auto* mG = M.FindMethod(kD, "GetDateToday", 0)) {
                    if (auto* d = M.Invoke(mG, nullptr, nullptr, nullptr)) {
                        M.SetFieldVal<int32_t>(d, "day", std::max(1, std::min(30, (int)C.targetDateDay)));
                        M.SetFieldVal<int32_t>(d, "month", std::max(1, std::min(12, (int)C.targetDateMonth)));
                        toast(T(L"日期已修改", L"日期已修改", L"Date updated"));
                    }
                }
            }
            break;
        case ACT_APPLY_TIMESCALE:
            if (!ctx.pausedByMenu) SetUnityTimeScale(M, C.timeScale);
            break;
        case ACT_CLEAR_TRASH:
            if (ps) {
                if (auto* m = M.FindMethod(M.GameClass("PlayerStore"), "ClearTrash", 0)) M.Invoke(m, ps, nullptr, nullptr);
                M.SetFieldVal<int32_t>(ps, "garbageLevel", 0);
                toast(T(L"店铺垃圾已清空", L"店鋪垃圾已清空", L"Trash cleared"));
            }
            break;
        case ACT_FORCE_POWER_ON:
            if (ps) {
                M.SetFieldVal<uint8_t>(ps, "isPowerOn", 1);
                if (auto* m = M.FindMethod(M.GameClass("PlayerStore"), "UpdatePowerState", 0)) M.Invoke(m, ps, nullptr, nullptr);
                toast(T(L"已恢复满电供电", L"已恢復滿電供電", L"Power restored"));
            }
            break;
        case ACT_BOOST_ATTRACT:
            if (ps) { M.SetFieldVal<int32_t>(ps, "baseStoreAttractiveness", (int32_t)C.targetAttract); toast(T(L"店铺吸引力已提升", L"店鋪吸引力已提升", L"Attractiveness boosted")); }
            break;
        case ACT_CLEAR_VANDALISM:
            if (ps) { M.SetFieldVal<uint8_t>(ps, "isVandalized", 0); toast(T(L"涂鸦破坏已清除", L"塗鴉破壞已清除", L"Vandalism cleared")); }
            break;
        case ACT_REFRESH_AMENITIES:
            if (auto* kA = M.GameClass("AmenitiesManager")) {
                if (auto* mI = M.FindMethod(kA, "get_Instance", 0)) {
                    if (auto* am = M.Invoke(mI, nullptr, nullptr, nullptr)) {
                        if (auto* mU = M.FindMethod(kA, "UpdateDisplay", 0)) M.Invoke(mU, am, nullptr, nullptr);
                    }
                }
                toast(T(L"舒适度已刷新", L"舒適度已刷新", L"Amenities refreshed"));
            }
            break;
        case ACT_RENAME_STORE:
            if (ps && !act.sArg.empty()) { M.SetFieldStr(ps, "storeName", act.sArg.c_str()); toast(T(L"店名已实时更新", L"店名已即時更新", L"Store renamed")); }
            break;
        case ACT_RENAME_PLAYER:
            if (ps && !act.sArg.empty()) { M.SetFieldStr(ps, "playerName", act.sArg.c_str()); toast(T(L"老板名已实时更新", L"老闆名已即時更新", L"Player renamed")); }
            break;

        // ---- Upgrades & Permits ----
        case ACT_UNLOCK_PERMITS:
            if (ps) {
                M.SetFieldVal<uint8_t>(ps, "hasBusinessPermit", 1);
                M.SetFieldVal<uint8_t>(ps, "isVendingMachineUnlocked", 1);
                M.SetFieldVal<uint8_t>(ps, "isVendingFountainUnlocked", 1);
                M.SetFieldVal<uint8_t>(ps, "isShootingUnlocked", 1);
                M.SetFieldVal<uint8_t>(ps, "endlessMode", 1);
                if (auto* ex = M.GetFieldObj(ps, "exchangeManager")) M.SetFieldVal<uint8_t>(ex, "isExchangeUnlocked", 1);
                toast(T(L"执照与全部设施已解锁", L"執照與全部設施已解鎖", L"All permits & facilities unlocked"));
            }
            break;
        case ACT_UNLOCK_EXCHANGE:
            if (ps) {
                if (auto* ex = M.GetFieldObj(ps, "exchangeManager")) {
                    M.SetFieldVal<uint8_t>(ex, "isExchangeUnlocked", 1);
                    if (auto* mR = M.FindMethod(M.object_get_class(ex), "ResetPromotional", 0)) M.Invoke(mR, ex, nullptr, nullptr);
                    toast(T(L"地下交易所已解锁并刷新", L"地下交易所已解鎖並刷新", L"Exchange unlocked & refreshed"));
                }
            }
            break;
        case ACT_UNLOCK_ALL_NET_UPG:
            if (auto* kNU = M.GameClass("NetworkUpgrade")) {
                if (auto* mAll = M.FindMethod(kNU, "GetDefinitionsInOrder", 0)) {
                    auto* listObj = M.Invoke(mAll, nullptr, nullptr, nullptr);
                    std::vector<sk_mono::MonoObject*> defs;
                    if (listObj && M.ReadListObjects(listObj, defs)) {
                        int cnt = 0;
                        auto* mMark = M.FindMethod(kNU, "MarkUnlockedSilently", 1);
                        for (auto* d : defs) {
                            if (!d) continue;
                            auto* idObj = M.GetFieldObj(d, "id");
                            if (idObj && mMark) {
                                void* a[1] = { idObj };
                                M.Invoke(mMark, nullptr, a, nullptr);
                                cnt++;
                            }
                        }
                        wchar_t b[96]; swprintf(b, 96, T(L"已解锁 %d 项暗网升级", L"已解鎖 %d 項暗網升級", L"Unlocked %d network upgrades"), cnt);
                        toast(b);
                    }
                }
            }
            break;
        case ACT_UNLOCK_ONE_NET_UPG:
            if (!act.sArg.empty()) {
                if (auto* kNU = M.GameClass("NetworkUpgrade")) {
                    if (auto* mMark = M.FindMethod(kNU, "MarkUnlockedSilently", 1)) {
                        auto* ms = M.NewString(act.sArg.c_str());
                        void* a[1] = { ms };
                        M.Invoke(mMark, nullptr, a, nullptr);
                        toast(T(L"已解锁选定升级", L"已解鎖選定升級", L"Upgrade unlocked"));
                    }
                }
            }
            break;
        case ACT_LOCK_ALL_NET_UPG:
            if (auto* kNU = M.GameClass("NetworkUpgrade")) {
                if (auto* mAll = M.FindMethod(kNU, "GetDefinitionsInOrder", 0)) {
                    auto* listObj = M.Invoke(mAll, nullptr, nullptr, nullptr);
                    std::vector<sk_mono::MonoObject*> defs;
                    if (listObj && M.ReadListObjects(listObj, defs)) {
                        int cnt = 0;
                        auto* mIsU = M.FindMethod(kNU, "IsUnlocked", 1);
                        for (auto* d : defs) {
                            if (!d) continue;
                            std::string id = M.GetFieldStr(d, "id");
                            if (id.empty()) continue;
                            bool unlocked = true;
                            if (mIsU) {
                                auto* ms = M.NewString(id.c_str()); void* a[1] = { ms };
                                UnboxRet(M, M.Invoke(mIsU, nullptr, a, nullptr), unlocked);
                            }
                            if (unlocked && SetNetworkUpgradeLocked(M, id)) cnt++;
                        }
                        wchar_t b[96]; swprintf(b, 96, T(L"已关闭 %d 项暗网升级", L"已關閉 %d 項暗網升級", L"Closed %d network upgrades"), cnt);
                        toast(b);
                    }
                }
            }
            break;
        case ACT_LOCK_ONE_NET_UPG:
            if (!act.sArg.empty()) {
                if (SetNetworkUpgradeLocked(M, act.sArg)) {
                    toast(T(L"已关闭选定暗网升级", L"已關閉選定暗網升級", L"Upgrade closed/locked"));
                } else {
                    toast(T(L"未找到对应运行时升级项", L"未找到對應執行期升級項", L"Upgrade runtime entry not found"));
                }
            }
            break;
        case ACT_ADD_REACTOR_PTS:
            if (ps) {
                auto* kR = M.GameClass("ReactorUpgradeGraph");
                std::vector<sk_mono::MonoObject*> items;
                CollectAllOwnedItems(M, ps, items);
                int hit = 0;
                for (auto* it : items) {
                    if (!it) continue;
                    std::string id = M.GetFieldStr(it, "<identifier>k__BackingField");
                    if (id.find("reactor") != std::string::npos || id.find("Reactor") != std::string::npos) {
                        if (kR) {
                            if (auto* mS = M.FindMethod(kR, "SetPoints", 2)) {
                                int32_t pts = 20;
                                void* a[2] = { it, &pts };
                                M.Invoke(mS, nullptr, a, nullptr);
                                hit++;
                            }
                        }
                    }
                }
                wchar_t b[96]; swprintf(b, 96, T(L"已为 %d 个反应堆增加升级点", L"已為 %d 個反應爐增加升級點", L"Added points to %d reactors"), hit);
                toast(b);
            }
            break;
        case ACT_FREE_SERVICES:
            if (ps) {
                if (auto* sl = M.GetFieldObj(ps, "storeService")) {
                    std::vector<sk_mono::MonoObject*> svcs;
                    if (M.ReadListObjects(sl, svcs)) {
                        for (auto* s : svcs) {
                            if (!s) continue;
                            M.SetFieldVal<uint8_t>(s, "unlocked", 1);
                            M.SetFieldVal<uint8_t>(s, "introduced", 1);
                            M.SetFieldVal<int32_t>(s, "currentCooldown", 0);
                            M.SetFieldVal<int32_t>(s, "cost", 0);
                        }
                        toast(T(L"全部店铺服务已解锁免冷却免费", L"全部店鋪服務已解鎖免冷卻免費", L"All services unlocked & free"));
                    }
                }
            }
            break;
        case ACT_MAX_VENDING:
            if (ps) {
                M.SetFieldVal<uint8_t>(ps, "isVendingMachineUnlocked", 1);
                M.SetFieldVal<uint8_t>(ps, "isVendingFountainUnlocked", 1);
                std::vector<sk_mono::MonoObject*> items;
                CollectAllOwnedItems(M, ps, items);
                for (auto* it : items) {
                    if (!it) continue;
                    std::string id = M.GetFieldStr(it, "<identifier>k__BackingField");
                    if (id.find("vending") != std::string::npos || id.find("Vending") != std::string::npos) {
                        if (auto* m = M.FindMethod(M.object_get_class(it), "Validate", 0)) M.Invoke(m, it, nullptr, nullptr);
                    }
                }
                toast(T(L"自动售货机/售水机已解锁", L"自動售貨機/售水機已解鎖", L"Vending unlocked"));
            }
            break;
        case ACT_MAX_OUTINGS_SCAV:
            if (ps) {
                M.SetFieldVal<int32_t>(ps, "visitLeftTonight", 99);
                M.SetFieldVal<int32_t>(ps, "scavengingAttempts", 99);
                M.SetFieldVal<int32_t>(ps, "dumpingGroundMajorWoundImmunitySearchesLeft", 99);
                M.SetFieldVal<int32_t>(ps, "dumpingGroundMinorWoundImmunitySearchesLeft", 99);
                toast(T(L"外出/拾荒次数与伤病免疫已拉满", L"外出/拾荒次數與傷病免疫已拉滿", L"Outings & scavenging maxed"));
            }
            break;
        case ACT_RESTOCK_COMMISSARY:
            if (ps) {
                if (auto* cm = M.GetFieldObj(ps, "commissaryData")) {
                    M.SetFieldVal<int32_t>(cm, "redeemedCredit", 99999);
                    if (auto* mR = M.FindMethod(M.object_get_class(cm), "RestockTypes", 0)) M.Invoke(mR, cm, nullptr, nullptr);
                    if (auto* dl = M.GetFieldObj(cm, "commissaryItemDatas")) {
                        std::vector<sk_mono::MonoObject*> ds;
                        if (M.ReadListObjects(dl, ds)) {
                            for (auto* d : ds) {
                                if (!d) continue;
                                int32_t ms = 0; M.GetFieldVal<int32_t>(d, "maxStock", ms);
                                M.SetFieldVal<int32_t>(d, "StockCount", std::max<int32_t>(ms, 99));
                            }
                        }
                    }
                    toast(T(L"黑市配给已补满库存(99+)并加满额度", L"黑市配給已補滿庫存(99+)並加滿額度", L"Commissary maxed (99+) & funded"));
                }
            }
            break;
        case ACT_APPLY_EASY_DIFF:
            if (auto* kD = M.GameClass("Difficulty")) {
                if (auto* mR = M.FindMethod(kD, "get_Rules", 0)) {
                    if (auto* r = M.Invoke(mR, nullptr, nullptr, nullptr)) {
                        M.SetFieldVal<float>(r, "rentIncreaseMultiplier", 0.f);
                        M.SetFieldVal<int32_t>(r, "powerCostMultiplier", 0);
                        M.SetFieldVal<int32_t>(r, "insuranceCostMultiplier", 0);
                        M.SetFieldVal<float>(r, "upgradePriceMultiplier", 0.25f);
                        M.SetFieldVal<float>(r, "supplierMarkupMultiplier", 0.5f);
                        M.SetFieldVal<float>(r, "reputationGainMultiplier", 3.0f);
                        M.SetFieldVal<float>(r, "reputationLossMultiplier", 0.f);
                        M.SetFieldVal<float>(r, "crimeGainMultiplier", 0.f);
                        M.SetFieldVal<float>(r, "evidenceGainMultiplier", 0.f);
                        M.SetFieldVal<float>(r, "serviceCostMultiplier", 0.f);
                        toast(T(L"难度规则已切至超级轻松", L"難度規則已切至超級輕鬆", L"Difficulty set to Cozy+"));
                    }
                }
            }
            break;
        case ACT_APPLY_FREE_DIFF:
            if (auto* kD = M.GameClass("Difficulty")) {
                if (auto* mR = M.FindMethod(kD, "get_Rules", 0)) {
                    if (auto* r = M.Invoke(mR, nullptr, nullptr, nullptr)) {
                        M.SetFieldVal<int32_t>(r, "propertyBasePrice", 100);
                        M.SetFieldVal<int32_t>(r, "propertyPriceIncreasePerDay", 0);
                        M.SetFieldVal<int32_t>(r, "mortgageInterestRate", 0);
                        M.SetFieldVal<int32_t>(r, "vendorPermitFee", 0);
                        M.SetFieldVal<int32_t>(r, "appraisalJoinCostMultiplier", 0);
                        M.SetFieldVal<int32_t>(r, "startingRent", 0);
                        toast(T(L"物业与办证费用已几乎归零", L"物業與辦證費用已幾乎歸零", L"Property & fees minimized"));
                    }
                }
            }
            break;

        // ---- Clients & Bargain ----
        case ACT_BUY_ALL_DEAL:
            if (auto* kN = M.GameClass("NegociationUIManager")) {
                auto* mI = M.FindMethod(kN, "get_Instance", 0);
                if (auto* inst = M.Invoke(mI, nullptr, nullptr, nullptr)) {
                    if (auto* m = M.FindMethod(kN, "OnBuyAllClick", 0)) M.Invoke(m, inst, nullptr, nullptr);
                    toast(T(L"已执行一键全买", L"已執行一鍵全買", L"Buy All triggered"));
                }
            }
            break;
        case ACT_SELL_ALL_DEAL:
            if (auto* kN = M.GameClass("NegociationUIManager")) {
                auto* mI = M.FindMethod(kN, "get_Instance", 0);
                if (auto* inst = M.Invoke(mI, nullptr, nullptr, nullptr)) {
                    if (auto* m = M.FindMethod(kN, "OnSellAllClick", 0)) M.Invoke(m, inst, nullptr, nullptr);
                    toast(T(L"已执行一键全卖", L"已執行一鍵全賣", L"Sell All triggered"));
                }
            }
            break;
        case ACT_NEXT_CLIENT:
            if (ps) {
                if (auto* m = M.FindMethod(M.GameClass("PlayerStore"), "TryCallNextClient", 0)) M.Invoke(m, ps, nullptr, nullptr);
                toast(T(L"已呼叫下一位顾客", L"已呼叫下一位顧客", L"Next client called"));
            }
            break;
        case ACT_DISMISS_CLIENT:
            if (ps) {
                if (auto* sc = GetCurrentClient(M, ps)) M.SetFieldVal<uint8_t>(sc, "dismissable", 1);
                if (auto* m = M.FindMethod(M.GameClass("PlayerStore"), "DismissCurrentClient", 3)) {
                    uint8_t a0 = 1, a1 = 0, a2 = 1;
                    void* args[3] = { &a0, &a1, &a2 };
                    M.Invoke(m, ps, args, nullptr);
                }
                toast(T(L"已请走当前顾客", L"已請走當前顧客", L"Client dismissed"));
            }
            break;
        case ACT_MAX_CLIENT_CASH:
            if (auto* sc = GetCurrentClient(M, ps)) {
                M.SetFieldVal<int32_t>(sc, "clientCash", 999999);
                M.SetFieldVal<int32_t>(sc, "clientBudget", 999999);
                M.SetFieldVal<uint8_t>(sc, "useClientBudget", 0);
                RefreshNegUI(M);
                toast(T(L"当前顾客现金已拉满", L"當前顧客現金已拉滿", L"Client cash maxed"));
            }
            break;
        case ACT_MARK_AUG_SCANNED:
            if (auto* sc = GetCurrentClient(M, ps)) {
                M.SetFieldVal<uint8_t>(sc, "isAugScanned", 1);
                toast(T(L"已标记义体扫描完成", L"已標記義體掃描完成", L"Aug scan marked"));
            }
            break;
        case ACT_OPEN_CUSTOMER_DICT:
            if (auto* k = M.GameClass("CustomUIDebugWindows")) {
                if (auto* m = M.FindMethod(k, "OpenCustomerDictViewer", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            }
            break;

        // ---- Items Batch ----
        case ACT_APPRAISE_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            for (auto* it : items) AppraiseItem(M, it);
            RefreshNegUI(M);
            wchar_t b[96]; swprintf(b, 96, T(L"已鉴定 %zu 件物品", L"已鑑定 %zu 件物品", L"Appraised %zu items"), items.size());
            toast(b);
            break;
        }
        case ACT_LAUNDER_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            for (auto* it : items) LaunderItem(M, it);
            RefreshNegUI(M);
            wchar_t b[96]; swprintf(b, 96, T(L"已洗白 %zu 件物品", L"已洗白 %zu 件物品", L"Laundered %zu items"), items.size());
            toast(b);
            break;
        }
        case ACT_STRIP_CONTRABAND_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            for (auto* it : items) StripItemContraband(M, it);
            RefreshNegUI(M);
            toast(T(L"已清除全店违禁/限制标", L"已清除全店違禁/限制標", L"Stripped contraband tags"));
            break;
        }
        case ACT_MAX_DURABILITY_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            for (auto* it : items) MaxItemDurabilityAndUses(M, it);
            toast(T(L"全店耐久与使用次数已补满", L"全店耐久與使用次數已補滿", L"Durability & uses maxed"));
            break;
        }
        case ACT_JACKPOT_SCRATCHERS_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            for (auto* it : items) {
                std::string id = M.GetFieldStr(it, "<identifier>k__BackingField");
                if (id.find("scratch") != std::string::npos || id.find("Scratch") != std::string::npos) JackpotScratcher(M, it);
            }
            toast(T(L"全店刮刮乐已改三连大奖", L"全店刮刮樂已改三連大獎", L"Scratchers set to jackpot"));
            break;
        }
        case ACT_WIN_LOTTERY_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            for (auto* it : items) WinLotteryTicket(M, ps, it);
            toast(T(L"已尝试将彩票改写为头奖号", L"已嘗試將彩券改寫為頭獎號", L"Lottery tickets updated"));
            break;
        }
        case ACT_GENUINE_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            for (auto* it : items) SetItemGenuine(M, it);
            toast(T(L"已将香烟/邮票/针剂洗为正品", L"已將香菸/郵票/針劑洗為正品", L"All inspectables set genuine"));
            break;
        }
        case ACT_AGE_ALL: {
            if (auto* kA = M.GameClass("AgableHelper")) {
                std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
                auto* mIs = M.FindMethod(kA, "IsAgable", 1);
                auto* mOn = M.FindMethod(kA, "OnAge", 1);
                for (auto* it : items) {
                    if (!it) continue;
                    bool ag = false;
                    void* a[1] = { it };
                    if (mIs && UnboxRet(M, M.Invoke(mIs, nullptr, a, nullptr), ag) && ag && mOn) {
                        for (int k = 0; k < 10; ++k) M.Invoke(mOn, nullptr, a, nullptr);
                    }
                }
                toast(T(L"已为可陈化物品瞬间陈化 +10 天", L"已為可陳化物品瞬間陳化 +10 天", L"Aged items +10 days"));
            }
            break;
        }
        case ACT_SORT_INV:
            if (ps) {
                auto* mInv = M.FindMethod(M.GameClass("PlayerStore"), "GetStoreInventory", 0);
                auto* inv = M.Invoke(mInv, ps, nullptr, nullptr);
                if (inv) {
                    if (auto* kS = M.GameClass("InventorySortHelper")) {
                        if (auto* m = M.FindMethod(kS, "Sort", 3)) {
                            uint8_t b1 = 1, b2 = 0;
                            void* a[3] = { inv, &b1, &b2 };
                            M.Invoke(m, nullptr, a, nullptr);
                            toast(T(L"主背包已自动排序", L"主背包已自動排序", L"Inventory sorted"));
                        }
                    }
                }
            }
            break;
        case ACT_UNLOCK_CONTAINERS: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            if (auto* kL = M.GameClass("LockHelper")) {
                auto* mChk = M.FindMethod(kL, "IsCurrentlyLocked", 1);
                auto* mU = M.FindMethod(kL, "UnlockContainer", 2);
                int cnt = 0;
                for (auto* it : items) {
                    if (!it) continue;
                    bool locked = false; void* a1[1] = { it };
                    if (mChk && UnboxRet(M, M.Invoke(mChk, nullptr, a1, nullptr), locked) && locked && mU) {
                        uint8_t silent = 1; void* a2[2] = { it, &silent };
                        M.Invoke(mU, nullptr, a2, nullptr);
                        cnt++;
                    }
                }
                wchar_t b[96]; swprintf(b, 96, T(L"已解锁 %d 个上锁容器", L"已解鎖 %d 個上鎖容器", L"Unlocked %d container(s)"), cnt);
                toast(b);
            }
            break;
        }
        case ACT_EXPAND_MAIN_INV:
            if (ps) {
                auto* mInv = M.FindMethod(M.GameClass("PlayerStore"), "GetStoreInventory", 0);
                auto* inv = M.Invoke(mInv, ps, nullptr, nullptr);
                if (inv) {
                    const int k2[2] = { sk_mono::MONO_TYPE_I4, sk_mono::MONO_TYPE_I4 };
                    if (auto* mS = M.FindMethodExact(M.object_get_class(inv), "SetShape", 2, k2)) {
                        int32_t w = 24, h = 14; void* a[2] = { &w, &h };
                        std::string err;
                        M.Invoke(mS, inv, a, &err);
                        toast(err.empty() ? T(L"主背包已扩容至 24×14", L"主背包已擴容至 24×14", L"Inventory expanded 24x14")
                                          : T(L"扩容失败，详见日志", L"擴容失敗，詳見日誌", L"Expand failed"));
                    }
                }
            }
            break;

        // ---- Live Tracked Item ----
        case ACT_PIN_TOGGLE:
            if (ctx.pinnedItem.Valid()) {
                ctx.pinnedItem.Reset();
                toast(T(L"已取消锁定物品", L"已取消鎖定物品", L"Item unpinned"));
            } else if (auto* cur = GetLiveHoveredOrSelectedItem(M)) {
                ctx.pinnedItem.Reset(&M, cur);
                toast(T(L"已锁定当前物品", L"已鎖定當前物品", L"Item pinned"));
            }
            break;
        case ACT_ITEM_SET_VALUE:
            if (auto* it = GetTargetItem(ctx)) {
                int64_t v = (int64_t)C.itemEditValue;
                const int k1[1] = { sk_mono::MONO_TYPE_I8 };
                if (auto* m = M.FindMethodExact(M.object_get_class(it), "SetValue", 1, k1)) {
                    void* a[1] = { &v };
                    M.Invoke(m, it, a, nullptr);
                }
                M.SetFieldVal<int64_t>(it, "<unitValue>k__BackingField", v);
                M.SetFieldVal<int64_t>(it, "<unitBaseValue>k__BackingField", v);
                RefreshNegUI(M);
                toast(T(L"单件价格已修改", L"單件價格已修改", L"Item value updated"));
            }
            break;
        case ACT_ITEM_SET_COUNT:
            if (auto* it = GetTargetItem(ctx)) {
                int32_t cnt = std::max(1, (int32_t)C.itemEditCount);
                if (auto* m = M.FindMethod(M.object_get_class(it), "SetUnitCount", 1)) {
                    void* a[1] = { &cnt };
                    M.Invoke(m, it, a, nullptr);
                }
                RefreshNegUI(M);
                toast(T(L"单件数量已修改", L"單件數量已修改", L"Item count updated"));
            }
            break;
        case ACT_ITEM_SHRINK_1X1:
            if (auto* it = GetTargetItem(ctx)) { ShrinkItem1x1(M, it); toast(T(L"物品已缩为 1×1 迷你格!", L"物品已縮為 1×1 迷你格!", L"Shrunk to 1x1!")); }
            break;
        case ACT_ITEM_CLONE:
            if (auto* it = GetTargetItem(ctx)) {
                if (auto* m = M.FindMethod(M.object_get_class(it), "CloneLinked", 0)) {
                    if (auto* dup = M.Invoke(m, it, nullptr, nullptr)) {
                        bool ok = TryPlaceItemInStore(M, ps, dup);
                        toast(ok ? T(L"已复制物品进背包", L"已複製物品進背包", L"Item cloned into inventory")
                                 : T(L"已创建副本(背包满或无空位)", L"已建立副本(背包滿或無空位)", L"Cloned (inventory full)"));
                    }
                }
            }
            break;
        case ACT_ITEM_RENAME:
            if (auto* it = GetTargetItem(ctx); it && !act.sArg.empty()) {
                if (auto* m = M.FindMethod(M.object_get_class(it), "SetName", 1)) {
                    auto* ms = M.NewString(act.sArg.c_str());
                    void* a[1] = { ms };
                    M.Invoke(m, it, a, nullptr);
                    toast(T(L"物品已重命名", L"物品已重命名", L"Item renamed"));
                }
            }
            break;
        case ACT_ITEM_APPRAISE: if (auto* it = GetTargetItem(ctx)) { AppraiseItem(M, it); RefreshNegUI(M); toast(T(L"已鉴定", L"已鑑定", L"Appraised")); } break;
        case ACT_ITEM_LAUNDER:  if (auto* it = GetTargetItem(ctx)) { LaunderItem(M, it); RefreshNegUI(M); toast(T(L"已洗白", L"已洗白", L"Laundered")); } break;
        case ACT_ITEM_STRIP_TAGS: if (auto* it = GetTargetItem(ctx)) { StripItemContraband(M, it); RefreshNegUI(M); toast(T(L"已去违禁/限制", L"已去違禁/限制", L"Tags stripped")); } break;
        case ACT_ITEM_GENUINE:  if (auto* it = GetTargetItem(ctx)) { SetItemGenuine(M, it); toast(T(L"已洗为正品", L"已洗為正品", L"Set genuine")); } break;
        case ACT_ITEM_MAX_DUR:  if (auto* it = GetTargetItem(ctx)) { MaxItemDurabilityAndUses(M, it); toast(T(L"已满耐久/次数", L"已滿耐久/次數", L"Durability maxed")); } break;
        case ACT_ITEM_PURE_WATER: if (auto* it = GetTargetItem(ctx)) { PurifyWaterItem(M, it); toast(T(L"已灌满 100% 纯水", L"已灌滿 100% 純水", L"Filled pure water")); } break;
        case ACT_ITEM_LAB_CHEM: if (auto* it = GetTargetItem(ctx)) { LabPureChemItem(M, it); toast(T(L"已提纯实验室级", L"已提純實驗室級", L"Set Lab-Pure")); } break;
        case ACT_ITEM_CLEAR_SEED_HEAT:
            if (auto* it = GetTargetItem(ctx)) {
                std::string sTag = GetStaticConstStr(M, "HydroponicHelper", "SEED_ITEM_TAG");
                if (!sTag.empty() && ItemHasTagStr(M, it, sTag)) {
                    if (auto* kP = M.GameClass("PlantGeneticsHelper")) {
                        if (auto* m = M.FindMethod(kP, "ClearHeat", 1)) { void* a[1] = { it }; M.Invoke(m, nullptr, a, nullptr); }
                    }
                    toast(T(L"种子基因热值已归零", L"種子基因熱值已歸零", L"Seed heat cleared"));
                } else toast(T(L"当前物品不是种子", L"當前物品不是種子", L"Not a seed item"));
            }
            break;
        case ACT_ITEM_MAX_DNA_DISK:
            if (auto* it = GetTargetItem(ctx)) {
                std::string dTag = GetStaticConstStr(M, "PlantGeneticsHelper", "DNA_DISK_TAG");
                if (!dTag.empty() && ItemHasTagStr(M, it, dTag)) {
                    if (auto* kP = M.GameClass("PlantGeneticsHelper")) {
                        if (auto* m = M.FindMethod(kP, "AddDiskUses", 2)) { int32_t amt = 50; void* a[2] = { it, &amt }; M.Invoke(m, nullptr, a, nullptr); }
                    }
                    toast(T(L"DNA 磁盘次数已 +50", L"DNA 磁碟次數已 +50", L"DNA disk +50 uses"));
                } else toast(T(L"当前物品不是 DNA 磁盘", L"當前物品不是 DNA 磁碟", L"Not a DNA disk"));
            }
            break;
        case ACT_ITEM_PERFECT_INGOT:
            if (auto* it = GetTargetItem(ctx)) {
                std::string iTag = GetStaticConstStr(M, "IngotPurityHelper", "INGOT_PURITY_TAG");
                if (!iTag.empty() && ItemHasTagStr(M, it, iTag)) {
                    std::string perf = GetStaticConstStr(M, "IngotPurityHelper", "INGOT_PURITY_PERFECT", "INGOT_PURITY_PERFECT");
                    if (auto* kI = M.GameClass("IngotPurityHelper")) {
                        if (auto* m = M.FindMethod(kI, "SetPurity", 2)) {
                            auto* ts = M.NewString(perf.c_str()); void* a[2] = { it, ts }; M.Invoke(m, nullptr, a, nullptr);
                        }
                    }
                    toast(T(L"金属锭已升至完美纯度", L"金屬錠已升至完美純度", L"Ingot set to perfect"));
                } else toast(T(L"当前物品不是金属锭", L"當前物品不是金屬錠", L"Not an ingot"));
            }
            break;
        case ACT_ITEM_MAX_WINE:
            if (auto* it = GetTargetItem(ctx)) {
                if (auto* kW = M.GameClass("WineHelper")) {
                    bool isWine = false; void* a[1] = { it };
                    if (auto* mChk = M.FindMethod(kW, "IsFermentingOrFinished", 1)) UnboxRet(M, M.Invoke(mChk, nullptr, a, nullptr), isWine);
                    if (isWine) {
                        if (auto* mF = M.FindMethod(kW, "FinishFermentation", 1)) M.Invoke(mF, nullptr, a, nullptr);
                        std::string scKey = GetStaticConstStr(M, "WineHelper", "WINE_SCORE_INT");
                        if (!scKey.empty()) SetItemTagInt(M, it, scKey, 100, false);
                        toast(T(L"酒液已发酵完成并满评分", L"酒液已發酵完成並滿評分", L"Wine finished & maxed"));
                    } else toast(T(L"当前物品不是发酵酒液", L"當前物品不是發酵酒液", L"Not a wine bottle"));
                }
            }
            break;
        case ACT_ITEM_JACKPOT_SCRATCHER: if (auto* it = GetTargetItem(ctx)) { toast(JackpotScratcher(M, it) ? T(L"刮刮乐已改三连大奖", L"刮刮樂已改三連大獎", L"Scratcher jackpot set") : T(L"当前物品不是刮刮乐", L"當前物品不是刮刮樂", L"Not a scratcher")); } break;
        case ACT_ITEM_WIN_LOTTERY:       if (auto* it = GetTargetItem(ctx)) { toast(WinLotteryTicket(M, ps, it) ? T(L"彩票已改头奖号", L"彩券已改頭獎號", L"Ticket updated") : T(L"当前物品不是彩票", L"當前物品不是彩券", L"Not a lottery ticket")); } break;
        case ACT_ITEM_CHARGE_KEYCARD:
            if (auto* it = GetTargetItem(ctx)) {
                if (auto* kH = M.GameClass("HackedKeycardHelper")) {
                    bool isKC = false; void* a1[1] = { it };
                    if (auto* mChk = M.FindMethod(kH, "IsHackedKeycard", 1)) UnboxRet(M, M.Invoke(mChk, nullptr, a1, nullptr), isKC);
                    if (isKC) {
                        if (auto* m = M.FindMethod(kH, "AddCharges", 3)) {
                            int32_t amt = 10; auto* lock = M.NewString("SECURITY"); void* a[3] = { it, lock, &amt }; M.Invoke(m, nullptr, a, nullptr);
                        }
                        toast(T(L"黑客密钥卡已充能", L"駭客密鑰卡已充能", L"Keycard charged"));
                    } else toast(T(L"当前物品不是黑客密钥卡", L"當前物品不是駭客密鑰卡", L"Not a hacked keycard"));
                }
            }
            break;
        case ACT_ITEM_BOOST_MODULE:
            if (auto* it = GetTargetItem(ctx)) {
                std::string mTag = GetStaticConstStr(M, "ModuleHelper", "MODULE_TAG");
                if (!mTag.empty() && ItemHasTagStr(M, it, mTag)) {
                    if (auto* kM = M.GameClass("ModuleHelper")) {
                        const int k3[3] = { -1, sk_mono::MONO_TYPE_R4, sk_mono::MONO_TYPE_R4 };
                        if (auto* m = M.FindMethodExact(kM, "SetBaseStatMult", 3, k3)) {
                            float mult = 3.0f; void* a[3] = { it, &mult, &mult }; M.Invoke(m, nullptr, a, nullptr);
                        }
                    }
                    toast(T(L"模块芯片加成已增强 ×3", L"模組晶片加成已增強 ×3", L"Module boosted x3"));
                } else toast(T(L"当前物品不是模块芯片", L"當前物品不是模組晶片", L"Not a module chip"));
            }
            break;

        // ---- Spawner ----
        case ACT_REFRESH_CATALOG:
            ctx.netTitleCache.clear();
            LoadItemCatalog(M);
            toast(T(L"图鉴目录与升级名称已刷新", L"圖鑑目錄與升級名稱已刷新", L"Catalog & titles refreshed"));
            break;
        case ACT_SPAWN_ITEM:
            if (!act.sArg.empty()) {
                int qty = std::max(1, std::min(99, act.iArg > 0 ? act.iArg : (int)C.spawnQty));
                int placed = 0;
                auto* kIS = M.GameClass("ItemSpawner");
                auto* mIS = kIS ? M.FindMethod(kIS, "Spawn", 1) : nullptr;
                for (int i = 0; i < qty; ++i) {
                    if (!mIS) break;
                    auto* idStr = M.NewString(act.sArg.c_str());
                    void* a[1] = { idStr };
                    if (auto* item = M.Invoke(mIS, nullptr, a, nullptr)) {
                        ApplyItemBestQuality(M, item, C.spawnQuality);
                        if (C.spawnAutoAppraise) AppraiseItem(M, item);
                        if (C.spawnAutoLaunder) LaunderItem(M, item);
                        if (TryPlaceItemSmart(M, ps, item, C.spawnTarget, true)) placed++;
                    }
                }
                wchar_t b[96];
                swprintf(b, 96, T(L"已生成并放入 %d / %d 件物品", L"已生成並放入 %d / %d 件物品", L"Spawned & placed %d / %d"), placed, qty);
                toast(b);
            }
            break;

        // ---- Security & Events ----
        case ACT_CLEAR_CRIME:
            if (ps) {
                if (auto* sd = M.GetFieldObj(ps, "secData")) {
                    auto* sk = M.object_get_class(sd);
                    if (auto* m = M.FindMethod(sk, "ResetCrime", 0)) M.Invoke(m, sd, nullptr, nullptr);
                    if (auto* m = M.FindMethod(sk, "OnFixerUsed", 0)) M.Invoke(m, sd, nullptr, nullptr);
                    M.SetFieldVal<int32_t>(sd, "evidenceLevel", 0);
                    M.SetFieldVal<int32_t>(sd, "dirtyWaterTracker", 0);
                    M.SetFieldVal<int32_t>(sd, "mislabeledWaterTracker", 0);
                    M.SetFieldVal<int32_t>(sd, "badChemTrackerFraud", 0);
                    M.SetFieldVal<int32_t>(sd, "badChemTrackerEndangerment", 0);
                    M.SetFieldVal<int32_t>(sd, "bribeTracker", 0);
                    M.SetFieldVal<int32_t>(sd, "badAmmoTracker", 0);
                    M.SetFieldVal<int32_t>(sd, "endangermentItemTracker", 0);
                }
                M.SetFieldVal<uint8_t>(ps, "isSecurityAlarmActive", 0);
                M.SetFieldVal<int32_t>(ps, "wrongfulReportCount", 0);
                toast(T(L"全部犯罪记录与证据已清空", L"全部犯罪記錄與證據已清空", L"Crime & evidence cleared"));
            }
            break;
        case ACT_CLEAR_MISLABELS:
            if (ps) {
                M.SetFieldVal<int32_t>(ps, "vendingMislabelCount", 0);
                M.SetFieldVal<int32_t>(ps, "vendingMislabelFraudValue", 0);
                M.SetFieldVal<int32_t>(ps, "requestMislabelCount", 0);
                M.SetFieldVal<double>(ps, "fountainMislabelRepLossLL", 0.0);
                M.SetFieldVal<double>(ps, "fountainMislabelRepLossUL", 0.0);
                toast(T(L"错标欺诈惩罚已清零", L"錯標欺詐懲罰已清零", L"Mislabel penalties cleared"));
            }
            break;
        case ACT_DISARM_BOMBS:
            if (ps) {
                if (auto* kB = M.GameClass("LouBombHelper")) {
                    std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
                    int cnt = 0;
                    auto* mD = M.FindMethod(kB, "Disarm", 1);
                    for (auto* it : items) {
                        std::string id = M.GetFieldStr(it, "<identifier>k__BackingField");
                        if (id.find("bomb") != std::string::npos || id.find("Bomb") != std::string::npos) {
                            if (mD) { void* a[1] = { it }; M.Invoke(mD, nullptr, a, nullptr); cnt++; }
                        }
                    }
                    wchar_t b[96]; swprintf(b, 96, T(L"已拆除 %d 处炸弹", L"已拆除 %d 處炸彈", L"Disarmed %d bomb(s)"), cnt);
                    toast(b);
                }
            }
            break;
        case ACT_CLEAR_EVENTS: {
            int cleared = 0;
            if (auto* st = GetStoreStation(M)) {
                if (auto* sem = M.GetFieldObj(st, "storeEventManager")) {
                    if (auto* ae = M.GetFieldObj(sem, "activeEvents")) {
                        std::vector<sk_mono::MonoObject*> evs;
                        if (M.ReadListObjects(ae, evs)) {
                            cleared = (int)evs.size();
                            auto* mDe = M.FindMethod(M.object_get_class(sem), "DeactivateEvent", 1);
                            for (auto* ev : evs) {
                                if (ev && mDe) { void* a[1] = { ev }; M.Invoke(mDe, sem, a, nullptr); }
                            }
                        }
                        M.ClearList(ae);
                    }
                    if (auto* pe = M.GetFieldObj(sem, "pricingEvents")) M.ClearList(pe);
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已清除 %d 个星站活跃事件", L"已清除 %d 個星站活躍事件", L"Cleared %d active event(s)"), cleared);
            toast(b);
            break;
        }
        case ACT_TRIGGER_SHORTAGE:
            if (auto* st = GetStoreStation(M)) {
                if (auto* sem = M.GetFieldObj(st, "storeEventManager")) {
                    if (auto* mPick = M.FindMethod(M.object_get_class(sem), "HandleNewEventNormale", 0)) {
                        M.Invoke(mPick, sem, nullptr, nullptr);
                        toast(T(L"已触发新市场事件", L"已觸發新市場事件", L"Market event triggered"));
                    }
                }
            }
            break;
        case ACT_APPLY_OPS:
            toast(T(L"派系暗战参数已应用", L"派系暗戰參數已應用", L"Operations updated"));
            break;

        // ---- v1.1.0 Fun Sandbox Actions ----
        case ACT_SUMMON_CLIENT:
            if (ps && !act.sArg.empty()) {
                size_t sep = act.sArg.find(':');
                if (sep != std::string::npos) {
                    std::string cls = act.sArg.substr(0, sep);
                    std::string mth = act.sArg.substr(sep + 1);
                    auto* kC = M.GameClass(cls.c_str());
                    auto* mF = kC ? M.FindMethod(kC, mth.c_str(), 0) : nullptr;
                    if (mF) {
                        std::string err;
                        if (auto* cli = M.Invoke(mF, nullptr, nullptr, &err)) {
                            if (auto* scm = M.GetFieldObj(ps, "storeClientManager")) {
                                auto* sck = M.object_get_class(scm);
                                if (auto* mAdd = M.FindMethod(sck, "AddNextClient", 1)) {
                                    void* a[1] = { cli };
                                    M.Invoke(mAdd, scm, a, &err);
                                }
                                if (!GetCurrentClient(M, ps)) {
                                    if (auto* mCall = M.FindMethod(M.GameClass("PlayerStore"), "TryCallNextClient", 0)) {
                                        M.Invoke(mCall, ps, nullptr, nullptr);
                                    }
                                }
                                toast(err.empty() ? T(L"已插队召唤顾客!", L"已插隊召喚顧客!", L"Client summoned to front!")
                                                  : T(L"召唤出错，详见日志", L"召喚出錯，詳見日誌", L"Summon error (see log)"));
                            }
                        } else {
                            toast(T(L"未创建出顾客对象", L"未建立出顧客物件", L"Client factory returned null"));
                        }
                    } else {
                        toast(T(L"未找到顾客工厂方法", L"未找到顧客工廠方法", L"Factory method missing"));
                    }
                }
            }
            break;

        case ACT_TRIGGER_STATION_EVENT:
            if (!act.sArg.empty()) {
                size_t sep = act.sArg.find(':');
                if (sep != std::string::npos) {
                    std::string cls = act.sArg.substr(0, sep);
                    std::string mth = act.sArg.substr(sep + 1);
                    auto* st = GetStoreStation(M);
                    auto* sem = st ? M.GetFieldObj(st, "storeEventManager") : nullptr;
                    auto* kE = M.GameClass(cls.c_str());
                    auto* mF = kE ? M.FindMethod(kE, mth.c_str(), 0) : nullptr;
                    if (sem && mF) {
                        std::string err;
                        if (auto* ev = M.Invoke(mF, nullptr, nullptr, &err)) {
                            if (auto* mAct = M.FindMethod(M.object_get_class(sem), "ActivateEvent", 3)) {
                                uint8_t dbg = 0, frc = 1;
                                void* a[3] = { ev, &dbg, &frc };
                                M.Invoke(mAct, sem, a, &err);
                                toast(err.empty() ? T(L"星站大事件已立即激活!", L"星站大事件已立即啟動!", L"Station event activated!")
                                                  : T(L"事件激活出错", L"事件啟動出錯", L"Event activation error"));
                            }
                        }
                    } else {
                        toast(T(L"星站事件管理器未就绪", L"星站事件管理器未就緒", L"Event manager not ready"));
                    }
                }
            }
            break;

        case ACT_INSPECT_CONFRONT_WIN:
            if (auto* kI = M.GameClass("InspectionUIManager")) {
                if (auto* ui = M.Invoke(M.FindMethod(kI, "get_Instance", 0), nullptr, nullptr, nullptr)) {
                    if (auto* m = M.FindMethod(kI, "OnConfrontSuccess", 0)) {
                        M.Invoke(m, ui, nullptr, nullptr);
                        toast(T(L"已直接判定拆穿假货成功!", L"已直接判定拆穿假貨成功!", L"Confront win triggered!"));
                    }
                }
            }
            break;

        case ACT_GIFT_GAMBLING_PACK:
            if (ps) {
                if (auto* kL = M.GameClass("LotteryHelper")) {
                    if (auto* mC = M.FindMethod(kL, "GiveStartingGamblersCoin", 0)) M.Invoke(mC, nullptr, nullptr, nullptr);
                    if (auto* mD = M.FindMethod(kL, "OnDrawWiningNumber", 0)) M.Invoke(mD, nullptr, nullptr, nullptr);
                }
                if (auto* kLL = M.GameClass("LiquidLuckHelper")) {
                    if (auto* mCr = M.FindMethod(kLL, "CreateLiquidLuck", 0)) {
                        if (auto* luckIt = M.Invoke(mCr, nullptr, nullptr, nullptr)) {
                            TryPlaceItemInStore(M, ps, luckIt);
                        }
                    }
                }
                if (auto* hd = M.GetFieldObj(ps, "healthData")) {
                    M.SetFieldVal<int32_t>(hd, "luck", 100);
                    M.SetFieldVal<int32_t>(hd, "liquidLuckDaysLeft", 30);
                }
                toast(T(L"博彩暴富礼包已发(硬币+幸运药水+开奖)", L"博彩暴富禮包已發(硬幣+幸運藥水+開獎)", L"Gambler's Pack granted!"));
            }
            break;

        case ACT_GIFT_CASSETTE:
            if (ps) {
                if (auto* kCas = M.GameClass("CassetteHelper")) {
                    if (auto* mCr = M.FindMethod(kCas, "CreateUnownedCassette", 1)) {
                        int32_t state = 0; // STATE_PRISTINE
                        void* a[1] = { &state };
                        if (auto* it = M.Invoke(mCr, nullptr, a, nullptr)) {
                            bool ok = TryPlaceItemInStore(M, ps, it);
                            toast(ok ? T(L"绝版满品磁带已放入背包!", L"絕版滿品磁帶已放入背包!", L"Pristine cassette added!")
                                     : T(L"已创建磁带(背包满)", L"已建立磁帶(背包滿)", L"Cassette created (bag full)"));
                        } else {
                            toast(T(L"你已集齐全部磁带!", L"你已集齊全部磁帶!", L"All cassettes already owned!"));
                        }
                    }
                }
            }
            break;

        case ACT_ANIMALS_SUPER_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            int hit = 0;
            for (auto* it : items) {
                if (BoostAnimalGenetics(M, it, true)) hit++;
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已催熟并强化 %d 只动物优良基因", L"已催熟並強化 %d 隻動物優良基因", L"Matured & maxed %d animal(s)"), hit);
            toast(b);
            break;
        }

        case ACT_STATION_MAX_HARMONY:
            if (auto* st = GetStoreStation(M)) {
                M.SetFieldVal<int32_t>(st, "order", 100);
                M.SetFieldVal<int32_t>(st, "traffic", 100);
                M.SetFieldVal<int32_t>(st, "happiness", 100);
                if (auto* om = M.GetFieldObj(st, "storeOperationManager")) {
                    M.SetFieldVal<int32_t>(om, "lowerLevelUnrest", 0);
                    M.SetFieldVal<int32_t>(om, "upperLevelFriendliness", 100);
                }
                toast(T(L"星站秩序/客流/幸福已拉满，动荡归零!", L"星站秩序/客流/幸福已拉滿，動盪歸零!", L"Station harmony maxed!"));
            }
            break;

        case ACT_STATION_APPLY_OPS:
            if (auto* st = GetStoreStation(M)) {
                M.SetFieldVal<int32_t>(st, "order", (int32_t)C.targetStationOrder);
                M.SetFieldVal<int32_t>(st, "traffic", (int32_t)C.targetStationTraffic);
                M.SetFieldVal<int32_t>(st, "happiness", (int32_t)C.targetStationHappiness);
                if (auto* om = M.GetFieldObj(st, "storeOperationManager")) {
                    M.SetFieldVal<int32_t>(om, "lowerLevelUnrest", (int32_t)C.opUnrest);
                    M.SetFieldVal<int32_t>(om, "upperLevelFriendliness", (int32_t)C.opFriendliness);
                    M.SetFieldVal<int32_t>(om, "revPower", (int32_t)C.opPower);
                    M.SetFieldVal<int32_t>(om, "secPower", (int32_t)C.opPower);
                    M.SetFieldVal<int32_t>(om, "blackMarketPower", (int32_t)C.opPower);
                }
                toast(T(L"星站与派系暗战数值已应用", L"星站與派系暗戰數值已應用", L"Station & ops updated"));
            }
            break;

        // ---- Factions & Perks ----
        case ACT_SET_FACTION_REP:
            if (ps && !act.sArg.empty()) {
                if (auto* kR = M.GameClass("StoreReputation")) {
                    auto* idMs = M.NewString(act.sArg.c_str());
                    void* a[1] = { idMs };
                    auto* mGet = M.FindMethod(kR, "GetStoreReputation", 1);
                    if (auto* rep = M.Invoke(mGet, nullptr, a, nullptr)) {
                        double dv = (double)act.fArg;
                        const int kD1[1] = { sk_mono::MONO_TYPE_R8 };
                        if (auto* mS = M.FindMethodExact(kR, "SetReputation", 1, kD1)) {
                            void* sa[1] = { &dv }; M.Invoke(mS, rep, sa, nullptr);
                        } else {
                            M.SetFieldVal<double>(rep, "amount", dv);
                        }
                        if (auto* mU = M.FindMethod(kR, "UpdateReputation", 0)) M.Invoke(mU, nullptr, nullptr, nullptr);
                        toast(T(L"派系声望已更新", L"派系聲望已更新", L"Reputation updated"));
                    }
                }
            }
            break;
        case ACT_MAX_ALL_REPS:
            if (ps) {
                if (auto* rl = M.GetFieldObj(ps, "storeReputations")) {
                    std::vector<sk_mono::MonoObject*> reps;
                    if (M.ReadListObjects(rl, reps)) {
                        auto* kR = M.GameClass("StoreReputation");
                        const int kD1[1] = { sk_mono::MONO_TYPE_R8 };
                        auto* mS = M.FindMethodExact(kR, "SetReputation", 1, kD1);
                        double val = (double)C.targetRepVal;
                        for (auto* rep : reps) {
                            if (!rep) continue;
                            if (mS) { void* a[1] = { &val }; M.Invoke(mS, rep, a, nullptr); }
                            else M.SetFieldVal<double>(rep, "amount", val);
                        }
                        if (auto* mU = M.FindMethod(kR, "UpdateReputation", 0)) M.Invoke(mU, nullptr, nullptr, nullptr);
                        toast(T(L"全部派系声望已拉满", L"全部派系聲望已拉滿", L"All factions maxed"));
                    }
                }
            }
            break;
        case ACT_UNLOCK_ALL_REP_PERKS:
            if (ps) {
                if (auto* rl = M.GetFieldObj(ps, "storeReputations")) {
                    std::vector<sk_mono::MonoObject*> reps;
                    if (M.ReadListObjects(rl, reps)) {
                        int cnt = 0;
                        for (auto* rep : reps) {
                            if (!rep) continue;
                            if (auto* pl = M.GetFieldObj(rep, "perks")) {
                                std::vector<sk_mono::MonoObject*> perks;
                                if (M.ReadListObjects(pl, perks)) {
                                    for (auto* pk : perks) {
                                        if (!pk) continue;
                                        M.SetFieldVal<uint8_t>(pk, "isUnlocked", 1);
                                        cnt++;
                                    }
                                }
                            }
                        }
                        wchar_t b[96]; swprintf(b, 96, T(L"已解锁 %d 项派系专长", L"已解鎖 %d 項派系專長", L"Unlocked %d faction perks"), cnt);
                        toast(b);
                    }
                }
            }
            break;
        case ACT_SET_APPRAISER_MAX:
            if (ps) {
                M.SetFieldVal<int32_t>(ps, "appraiserLevel", (int32_t)C.targetAppraiserLvl);
                M.SetFieldVal<double>(ps, "appraisalProgress", 100.0);
                if (auto* bl = M.GetFieldObj(ps, "appraisalBlacklist")) M.ClearList(bl);
                toast(T(L"鉴定师已满级且清除黑名单", L"鑑定師已滿級且清除黑名單", L"Appraiser maxed & cleared"));
            }
            break;
        case ACT_EXIT_CARTEL:
            if (ps) {
                M.SetFieldVal<uint8_t>(ps, "isCartelExited", 1);
                M.SetFieldVal<int32_t>(ps, "cartelExitStage", 99);
                toast(T(L"已解绑卡特尔主线供货", L"已解綁卡特爾主線供貨", L"Cartel storyline exited"));
            }
            break;
        case ACT_OPEN_MIND_REPROG:
            if (auto* kM = M.GameClass("MindReprogrammerHelper")) {
                if (auto* m = M.FindMethod(kM, "OpenWindow", 1)) {
                    sk_mono::MonoObject* nullIt = nullptr;
                    void* a[1] = { nullIt };
                    M.Invoke(m, nullptr, a, nullptr);
                }
                toast(T(L"已尝试打开思维重编程仪", L"已嘗試打開思維重編程儀", L"Mind Reprogrammer opened"));
            }
            break;

        // ---- Production Lines ----
        case ACT_WATER_ALL_PURE: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            for (auto* it : items) PurifyWaterItem(M, it);
            toast(T(L"全店储水已灌满 100% 纯水", L"全店儲水已灌滿 100% 純水", L"All water filled pure"));
            break;
        }
        case ACT_UPGRADE_TANKS: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            auto* kT = M.GameClass("WaterTankHelper");
            auto* mIs = kT ? M.FindMethod(kT, "IsTank", 1) : nullptr;
            int cnt = 0;
            for (auto* it : items) {
                if (!it) continue;
                bool isT = false; void* a[1] = { it };
                if (mIs && UnboxRet(M, M.Invoke(mIs, nullptr, a, nullptr), isT) && isT) {
                    PurifyWaterItem(M, it);
                    cnt++;
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已净化灌满 %d 个水箱", L"已淨化灌滿 %d 個水箱", L"Filled %d water tank(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_CROPS_MATURE_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            std::string gTag = GetStaticConstStr(M, "HydroponicHelper", "GROWING_TAG");
            std::string pKey = GetStaticConstStr(M, "HydroponicHelper", "GROWING_PROGRESS_INT");
            std::string rKey = GetStaticConstStr(M, "HydroponicHelper", "REQUIRED_PROGRESS_INT");
            std::string hKey = GetStaticConstStr(M, "HydroponicHelper", "PLANT_HEALTH_INT");
            int cnt = 0;
            for (auto* it : items) {
                if (!it) continue;
                if (!gTag.empty() && ItemHasTagStr(M, it, gTag)) {
                    int32_t req = ReadItemTagInt(M, it, rKey, 100);
                    if (req <= 0) req = 100;
                    if (!pKey.empty()) SetItemTagInt(M, it, pKey, req, false);
                    if (!hKey.empty()) SetItemTagInt(M, it, hKey, 100, false);
                    cnt++;
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已秒熟 %d 株水培作物", L"已秒熟 %d 株水培作物", L"Matured %d crop(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_SEEDS_CLEAR_HEAT_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            std::string sTag = GetStaticConstStr(M, "HydroponicHelper", "SEED_ITEM_TAG");
            int cnt = 0;
            if (auto* kP = M.GameClass("PlantGeneticsHelper")) {
                auto* m = M.FindMethod(kP, "ClearHeat", 1);
                for (auto* it : items) {
                    if (it && !sTag.empty() && ItemHasTagStr(M, it, sTag) && m) {
                        void* a[1] = { it }; M.Invoke(m, nullptr, a, nullptr); cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已清除 %d 颗种子热值", L"已清除 %d 顆種子熱值", L"Cleared heat on %d seed(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_DNA_DISKS_MAX_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            std::string dTag = GetStaticConstStr(M, "PlantGeneticsHelper", "DNA_DISK_TAG");
            int cnt = 0;
            if (auto* kP = M.GameClass("PlantGeneticsHelper")) {
                auto* m = M.FindMethod(kP, "AddDiskUses", 2);
                int32_t add = 50;
                for (auto* it : items) {
                    if (it && !dTag.empty() && ItemHasTagStr(M, it, dTag) && m) {
                        void* a[2] = { it, &add }; M.Invoke(m, nullptr, a, nullptr); cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已补充 %d 张 DNA 磁盘", L"已補充 %d 張 DNA 磁碟", L"Refilled %d DNA disk(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_FISH_MAX_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            int cnt = 0;
            if (auto* kA = M.GameClass("AquacultureHelper")) {
                auto* mIs = M.FindMethod(kA, "IsFish", 1);
                const int kMF[2] = { -1, sk_mono::MONO_TYPE_R4 };
                auto* mH = M.FindMethodExact(kA, "ModifyHealth", 2, kMF);
                auto* mF = M.FindMethod(kA, "SetFertilized", 1);
                for (auto* it : items) {
                    if (!it) continue;
                    bool isF = false; void* a1[1] = { it };
                    if (mIs && UnboxRet(M, M.Invoke(mIs, nullptr, a1, nullptr), isF) && isF) {
                        float heal = 100.f; void* a2[2] = { it, &heal };
                        if (mH) M.Invoke(mH, nullptr, a2, nullptr);
                        if (mF) M.Invoke(mF, nullptr, a1, nullptr);
                        cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已治疗/受精 %d 条鱼", L"已治療/受精 %d 條魚", L"Healed %d fish"), cnt);
            toast(b);
            break;
        }
        case ACT_CAGES_MAX_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            std::string cTag = GetStaticConstStr(M, "AnimalCage", "CAGE_TAG");
            std::string hKey = GetStaticConstStr(M, "AnimalCage", "CAGE_HEALTH_TAG");
            std::string mhKey = GetStaticConstStr(M, "AnimalCage", "CAGE_MAX_HEALTH_TAG");
            int cnt = 0;
            for (auto* it : items) {
                if (it && !cTag.empty() && ItemHasTagStr(M, it, cTag)) {
                    int32_t mh = ReadItemTagInt(M, it, mhKey, 100);
                    if (mh <= 0) mh = 100;
                    if (!hKey.empty()) SetItemTagInt(M, it, hKey, mh, false);
                    cnt++;
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已修复 %d 个动物笼", L"已修復 %d 個動物籠", L"Repaired %d cage(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_WINE_MAX_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            int cnt = 0;
            if (auto* kW = M.GameClass("WineHelper")) {
                auto* mChk = M.FindMethod(kW, "IsFermentingOrFinished", 1);
                auto* mF = M.FindMethod(kW, "FinishFermentation", 1);
                std::string scKey = GetStaticConstStr(M, "WineHelper", "WINE_SCORE_INT");
                for (auto* it : items) {
                    if (!it) continue;
                    bool isW = false; void* a[1] = { it };
                    if (mChk && UnboxRet(M, M.Invoke(mChk, nullptr, a, nullptr), isW) && isW) {
                        if (mF) M.Invoke(mF, nullptr, a, nullptr);
                        if (!scKey.empty()) SetItemTagInt(M, it, scKey, 100, false);
                        cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已完成 %d 瓶酿酒发酵", L"已完成 %d 瓶釀酒發酵", L"Finished %d wine(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_CHEM_LAB_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            int cnt = 0;
            for (auto* it : items) if (LabPureChemItem(M, it)) cnt++;
            wchar_t b[96]; swprintf(b, 96, T(L"已提纯 %d 件化学品", L"已提純 %d 件化學品", L"Purified %d chem item(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_INGOT_PERFECT_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            std::string iTag = GetStaticConstStr(M, "IngotPurityHelper", "INGOT_PURITY_TAG");
            std::string perf = GetStaticConstStr(M, "IngotPurityHelper", "INGOT_PURITY_PERFECT", "INGOT_PURITY_PERFECT");
            int cnt = 0;
            if (auto* kI = M.GameClass("IngotPurityHelper")) {
                auto* m = M.FindMethod(kI, "SetPurity", 2);
                auto* ts = M.NewString(perf.c_str());
                for (auto* it : items) {
                    if (it && !iTag.empty() && ItemHasTagStr(M, it, iTag) && m) {
                        void* a[2] = { it, ts }; M.Invoke(m, nullptr, a, nullptr); cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已完美提纯 %d 块金属锭", L"已完美提純 %d 塊金屬錠", L"Perfected %d ingot(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_MACHINES_FINISH_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            std::string mTag = GetStaticConstStr(M, "MachineProgressHelper", "PROGRESS_TYPE_MACHINE_TAG");
            int cnt = 0;
            if (auto* kMP = M.GameClass("MachineProgressHelper")) {
                auto* mF = M.FindMethod(kMP, "FinishProgressTypeMachine", 1);
                for (auto* it : items) {
                    if (it && !mTag.empty() && ItemHasTagStr(M, it, mTag) && mF) {
                        void* a[1] = { it }; M.Invoke(mF, nullptr, a, nullptr); cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已完成 %d 台加工机器", L"已完成 %d 台加工機器", L"Finished %d machine(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_BATTERIES_FULL_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            std::string pTag = GetStaticConstStr(M, "PowerHelper", "POWER_SOURCE_ITEM_TAG");
            std::string maxKey = GetStaticConstStr(M, "PowerHelper", "POWER_SOURCE_ITEM_MAX_ENERGY");
            int cnt = 0;
            if (auto* kP = M.GameClass("PowerHelper")) {
                const int k2[2] = { -1, sk_mono::MONO_TYPE_I4 };
                auto* mS = M.FindMethodExact(kP, "SetPowerSourceAt", 2, k2);
                for (auto* it : items) {
                    if (it && !pTag.empty() && ItemHasTagStr(M, it, pTag) && mS) {
                        int32_t maxE = ReadItemTagInt(M, it, maxKey, 100);
                        if (maxE <= 0) maxE = 100;
                        void* a[2] = { it, &maxE }; M.Invoke(mS, nullptr, a, nullptr); cnt++;
                    }
                }
            }
            if (auto* kH = M.GameClass("HypertechBatteryHelper")) {
                auto* mIs = M.FindMethod(kH, "IsHypertechBattery", 1);
                auto* mS = M.FindMethod(kH, "SetOutput", 2);
                int32_t hi = 100;
                for (auto* it : items) {
                    if (!it) continue;
                    bool isH = false; void* a1[1] = { it };
                    if (mIs && UnboxRet(M, M.Invoke(mIs, nullptr, a1, nullptr), isH) && isH && mS) {
                        void* a2[2] = { it, &hi }; M.Invoke(mS, nullptr, a2, nullptr); cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已充满 %d 个电池", L"已充滿 %d 個電池", L"Charged %d battery(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_TURBO_MAX_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            int cnt = 0;
            if (auto* kT = M.GameClass("MachineTurboBoosterAdv")) {
                auto* mIs = M.FindMethod(kT, "IsTurboBooster", 1);
                auto* mR = M.FindMethod(kT, "RefreshHypertechReady", 1);
                for (auto* it : items) {
                    if (!it) continue;
                    bool isT = false; void* a[1] = { it };
                    if (mIs && UnboxRet(M, M.Invoke(mIs, nullptr, a, nullptr), isT) && isT && mR) {
                        M.Invoke(mR, nullptr, a, nullptr); cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已就绪 %d 台涡轮超频器", L"已就緒 %d 台渦輪超頻器", L"Readied %d turbo(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_FRIDGE_MAX_CHILL_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            int cnt = 0;
            if (auto* kF = M.GameClass("MachineFridge")) {
                auto* mIs = M.FindMethod(kF, "IsChillable", 1);
                auto* mC = M.FindMethod(kF, "ChillItem", 1);
                for (auto* it : items) {
                    if (!it) continue;
                    bool isCh = false; void* a[1] = { it };
                    if (mIs && UnboxRet(M, M.Invoke(mIs, nullptr, a, nullptr), isCh) && isCh && mC) {
                        M.Invoke(mC, nullptr, a, nullptr); cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已冰镇 %d 件饮品", L"已冰鎮 %d 件飲品", L"Chilled %d drink(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_MODULES_BOOST_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            std::string mTag = GetStaticConstStr(M, "ModuleHelper", "MODULE_TAG");
            int cnt = 0;
            if (auto* kM = M.GameClass("ModuleHelper")) {
                const int k3[3] = { -1, sk_mono::MONO_TYPE_R4, sk_mono::MONO_TYPE_R4 };
                auto* mS = M.FindMethodExact(kM, "SetBaseStatMult", 3, k3);
                float mult = 3.0f;
                for (auto* it : items) {
                    if (it && !mTag.empty() && ItemHasTagStr(M, it, mTag) && mS) {
                        void* a[3] = { it, &mult, &mult }; M.Invoke(mS, nullptr, a, nullptr); cnt++;
                    }
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已增强 %d 个模块芯片 ×3", L"已增強 %d 個模組晶片 ×3", L"Boosted %d module(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_GUNS_REPAIR_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            std::string gTag = GetStaticConstStr(M, "GunHelper", "SERVICE_GUN_TAG");
            std::string rKey = GetStaticConstStr(M, "GunHelper", "SERVICE_GUN_REPAIR_VALUE_INT");
            std::string relKey = GetStaticConstStr(M, "GunHelper", "GUN_CURRENT_RELIABILITY_TAG");
            std::string baseRelKey = GetStaticConstStr(M, "GunHelper", "GUN_RELIABILITY_TAG");
            int cnt = 0;
            for (auto* it : items) {
                if (it && !gTag.empty() && ItemHasTagStr(M, it, gTag)) {
                    int32_t maxR = ReadItemTagInt(M, it, baseRelKey, 100);
                    if (!relKey.empty()) SetItemTagInt(M, it, relKey, maxR > 0 ? maxR : 100, false);
                    if (!rKey.empty()) SetItemTagInt(M, it, rKey, 100, false);
                    cnt++;
                }
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已修复 %d 把维修枪械", L"已修復 %d 把維修槍械", L"Repaired %d service gun(s)"), cnt);
            toast(b);
            break;
        }
        case ACT_RUINED_DISARM_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            if (auto* kR = M.GameClass("RuinedMachineHelper")) {
                auto* mM = M.FindMethod(kR, "MarkRemoved", 1);
                for (auto* it : items) {
                    std::string id = M.GetFieldStr(it, "<identifier>k__BackingField");
                    if (id.find("anti_tamper") != std::string::npos || id.find("tamper") != std::string::npos) {
                        if (mM) { void* a[1] = { it }; M.Invoke(mM, nullptr, a, nullptr); }
                    }
                }
            }
            toast(T(L"已尝试解除防拆锁", L"已嘗試解除防拆鎖", L"Anti-tamper disarmed"));
            break;
        }

        // ---- Health / Hirelings / Combat / Ship ----
        case ACT_HEAL_PLAYER_ALL:
            if (ps) {
                if (auto* hd = M.GetFieldObj(ps, "healthData")) {
                    M.SetFieldVal<int32_t>(hd, "woundState", 0);
                    M.SetFieldVal<uint8_t>(hd, "isWoundStable", 1);
                    M.SetFieldVal<uint8_t>(hd, "isWoundedFresh", 0);
                    M.SetFieldVal<int32_t>(hd, "daysSinceNicotineConsumption", 999);
                    M.SetFieldVal<int32_t>(hd, "daysSinceAlcoholConsumption", 999);
                    M.SetFieldVal<int32_t>(hd, "daysSinceNarcoticConsumption", 999);
                    M.SetFieldVal<int32_t>(hd, "daysSinceNarcoticRelief", 0);
                    M.SetFieldVal<int32_t>(hd, "daysSinceSentinelInjection", 0);
                    M.SetFieldVal<int32_t>(hd, "sentinelPool", 0);
                    if (auto* m = M.FindMethod(M.object_get_class(hd), "RefreshAddictionPenaltyFeatures", 0)) M.Invoke(m, hd, nullptr, nullptr);
                    toast(T(L"主角外伤/成瘾/哨兵病毒已全愈", L"主角外傷/成癮/哨兵病毒已全癒", L"Player fully healed & cured"));
                }
            }
            break;
        case ACT_MAX_LUCK:
            if (ps) {
                if (auto* hd = M.GetFieldObj(ps, "healthData")) {
                    M.SetFieldVal<int32_t>(hd, "luck", 100);
                    M.SetFieldVal<int32_t>(hd, "liquidLuckDaysLeft", 30);
                    toast(T(L"幸运值与幸运药水已拉满", L"幸運值與幸運藥水已拉滿", L"Luck & Liquid Luck maxed"));
                }
            }
            break;
        case ACT_HIRELINGS_REVIVE_ALL:
            if (ps) {
                if (auto* ed = M.GetFieldObj(ps, "expeditionData")) {
                    if (auto* hl = M.GetFieldObj(ed, "hirelings")) {
                        std::vector<sk_mono::MonoObject*> hs;
                        if (M.ReadListObjects(hl, hs)) {
                            for (auto* h : hs) {
                                if (!h) continue;
                                int32_t mh = 100;
                                M.GetFieldVal<int32_t>(h, "maxHealth", mh);
                                M.SetFieldVal<int32_t>(h, "health", mh);
                                M.SetFieldVal<int32_t>(h, "status", 0); // HirelingStatus.Available
                            }
                            toast(T(L"全雇员已复活满血可用", L"全僱員已復活滿血可用", L"All hirelings revived"));
                        }
                    }
                }
            }
            break;
        case ACT_EXPEDITIONS_FINISH_ALL:
            if (ps) {
                if (auto* ed = M.GetFieldObj(ps, "expeditionData")) {
                    if (auto* rl = M.GetFieldObj(ed, "runs")) {
                        std::vector<sk_mono::MonoObject*> runs;
                        if (M.ReadListObjects(rl, runs)) {
                            for (auto* r : runs) {
                                if (!r) continue;
                                int32_t p = 1;
                                M.GetFieldVal<int32_t>(r, "daysPlanned", p);
                                M.SetFieldVal<int32_t>(r, "daysDone", p);
                            }
                            toast(T(L"全部远征进度已满", L"全部遠征進度已滿", L"Expeditions completed"));
                        }
                    }
                }
            }
            break;
        case ACT_COMBAT_KILL_ENEMIES:
            if (auto* kGM = M.GameClass("GameMaster")) {
                if (auto* mC = M.FindMethod(kGM, "get_current", 0)) {
                    if (auto* gm = M.Invoke(mC, nullptr, nullptr, nullptr)) {
                        if (auto* rm = M.Invoke(M.FindMethod(kGM, "get_raidManager", 0), gm, nullptr, nullptr)) {
                            auto* mAll = M.FindMethod(M.object_get_class(rm), "GetAllCharacters", 0);
                            if (auto* cl = M.Invoke(mAll, rm, nullptr, nullptr)) {
                                std::vector<sk_mono::MonoObject*> cs;
                                if (M.ReadListObjects(cl, cs)) {
                                    for (auto* c : cs) {
                                        if (!c) continue;
                                        uint8_t pc = 0; M.GetFieldVal<uint8_t>(c, "<isPlayerControlled>k__BackingField", pc);
                                        if (!pc) {
                                            if (auto* mK = M.FindMethod(M.object_get_class(c), "KillCurrentEntity", 0)) M.Invoke(mK, c, nullptr, nullptr);
                                        }
                                    }
                                    toast(T(L"敌方单位已秒杀", L"敵方單位已秒殺", L"Enemies eliminated"));
                                }
                            }
                        }
                    }
                }
            }
            break;
        case ACT_COMBAT_AP_FULL:
            if (auto* kGM = M.GameClass("GameMaster")) {
                if (auto* mC = M.FindMethod(kGM, "get_current", 0)) {
                    if (auto* gm = M.Invoke(mC, nullptr, nullptr, nullptr)) {
                        if (auto* rm = M.Invoke(M.FindMethod(kGM, "get_raidManager", 0), gm, nullptr, nullptr)) {
                            M.SetFieldVal<int32_t>(rm, "actionPointsRemaining", 99);
                            toast(T(L"行动点已补至 99", L"行動點已補至 99", L"Action points set to 99"));
                        }
                    }
                }
            }
            break;
        case ACT_SHIP_REPAIR_FULL:
            if (auto* kGM = M.GameClass("GameMaster")) {
                if (auto* mC = M.FindMethod(kGM, "get_current", 0)) {
                    if (auto* gm = M.Invoke(mC, nullptr, nullptr, nullptr)) {
                        if (auto* sm = M.Invoke(M.FindMethod(kGM, "get_shipManager", 0), gm, nullptr, nullptr)) {
                            if (auto* mR = M.FindMethod(M.object_get_class(sm), "RepairFullHull", 1)) {
                                uint8_t show = 1; void* a[1] = { &show };
                                M.Invoke(mR, sm, a, nullptr);
                                toast(T(L"飞船船体已满修", L"飛船船體已滿修", L"Ship hull repaired"));
                            }
                        }
                    }
                }
            }
            break;

        // ---- Dev & Sandbox ----
        case ACT_TOGGLE_DEVMODE: {
            bool next = true;
            if (auto* kDM = M.GameClass("DevMode")) {
                if (auto* mI = M.FindMethod(kDM, "get_Instance", 0)) {
                    if (auto* dm = M.Invoke(mI, nullptr, nullptr, nullptr)) {
                        uint8_t cur = 0; M.GetFieldVal<uint8_t>(dm, "<isOn>k__BackingField", cur);
                        next = (cur == 0);
                        M.SetFieldVal<uint8_t>(dm, "<isOn>k__BackingField", next ? 1 : 0);
                    }
                }
            }
            if (ps) M.SetFieldVal<uint8_t>(ps, "devMode", next ? 1 : 0);
            if (auto* kGM = M.GameClass("GameMaster")) {
                if (auto* gm = M.Invoke(M.FindMethod(kGM, "get_current", 0), nullptr, nullptr, nullptr)) {
                    M.SetFieldVal<uint8_t>(gm, "isDebugMode", next ? 1 : 0);
                }
            }
            toast(next ? T(L"原生 DevMode 已开启", L"原生 DevMode 已開啟", L"DevMode ON")
                       : T(L"原生 DevMode 已关闭", L"原生 DevMode 已關閉", L"DevMode OFF"));
            break;
        }
        case ACT_OPEN_DEBUG_PANEL:
            if (auto* k = M.GameClass("CustomUIDebugPanel")) if (auto* m = M.FindMethod(k, "Open", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;
        case ACT_OPEN_DEBUG_STORY:
            if (auto* k = M.GameClass("CustomUIDebugPanel")) if (auto* m = M.FindMethod(k, "OpenStoryPanel", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;
        case ACT_OPEN_DEBUG_MOD:
            if (auto* k = M.GameClass("CustomUIDebugPanel")) if (auto* m = M.FindMethod(k, "OpenModdingPanel", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;
        case ACT_OPEN_NATIVE_SPAWNER:
            if (auto* k = M.GameClass("CustomUIItemSpawner")) if (auto* m = M.FindMethod(k, "Open", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;
        case ACT_OPEN_GUN_MOD_EDITOR:
            if (auto* k = M.GameClass("GunModEditor")) if (auto* m = M.FindMethod(k, "Open", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;
        case ACT_OPEN_SPRITE_DICT:
            if (auto* k = M.GameClass("CustomUIDebugWindows")) if (auto* m = M.FindMethod(k, "OpenSpriteDictViewer", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;
        case ACT_OPEN_AFTERHOUR_PANEL:
            if (auto* k = M.GameClass("CustomUIAfterhourEventsPanel")) if (auto* m = M.FindMethod(k, "Open", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;
        case ACT_OPEN_PAPER_EDITOR:
            if (auto* k = M.GameClass("PaperEditor")) if (auto* m = M.FindMethod(k, "OpenWindow", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;
        case ACT_FIND_HIDDEN_STASH:
            if (auto* k = M.GameClass("CustomUIDebugPanel")) if (auto* m = M.FindMethod(k, "FindHiddenStash", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            toast(T(L"已触发隐藏储藏点", L"已觸發隱藏儲藏點", L"Hidden stash triggered"));
            break;
        case ACT_ENDING_BUYOUT:
            if (auto* k = M.GameClass("CustomUIDebugPanel")) if (auto* m = M.FindMethod(k, "DebugBuyoutEnding", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;
        case ACT_ENDING_ARREST:
            if (auto* k = M.GameClass("CustomUIDebugPanel")) if (auto* m = M.FindMethod(k, "DebugArrestEnding", 0)) M.Invoke(m, nullptr, nullptr, nullptr);
            break;

        // ---- v1.3.0 Trainers Parity, Quality Engine & Kits ----
        case ACT_REVALUE_STORE_ITEMS: {
            int mult = std::max(1, act.iArg > 0 ? act.iArg : 1);
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            int cnt = 0;
            const int kI8[1] = { sk_mono::MONO_TYPE_I8 };
            for (auto* it : items) {
                if (!it) continue;
                auto* ik = M.object_get_class(it);
                int64_t baseV = 0;
                if (auto* mB = M.FindMethod(ik, "GetBaseValue", 0)) UnboxRet(M, M.Invoke(mB, it, nullptr, nullptr), baseV);
                if (baseV <= 0) M.GetFieldVal<int64_t>(it, "<unitBaseValue>k__BackingField", baseV);
                if (baseV <= 0) continue;
                int64_t nv = std::max<int64_t>(1, baseV * (int64_t)mult);
                void* a[1] = { &nv };
                if (auto* m1 = M.FindMethodExact(ik, "set_unitValue", 1, kI8)) M.Invoke(m1, it, a, nullptr);
                if (auto* m2 = M.FindMethodExact(ik, "set_lateUnitValue", 1, kI8)) M.Invoke(m2, it, a, nullptr);
                if (auto* m3 = M.FindMethodExact(ik, "set_backupUnitValue", 1, kI8)) M.Invoke(m3, it, a, nullptr);
                cnt++;
            }
            wchar_t b[96]; swprintf(b, 96, T(L"已按底价 ×%d 重估 %d 件物品", L"已按底價 ×%d 重估 %d 件物品", L"Revalued %d items (x%d)"), cnt, mult);
            toast(b);
            break;
        }
        case ACT_REPAIR_LAUNDER_ALL: {
            std::vector<sk_mono::MonoObject*> items; CollectAllOwnedItems(M, ps, items);
            auto* kCB = M.GameClass("ContrabandHelper");
            auto* mRemCB = kCB ? M.FindMethod(kCB, "RemoveContrabandStatus", 1) : nullptr;
            int rep = 0;
            for (auto* it : items) {
                if (!it) continue;
                rep += ApplyItemBestQuality(M, it, 0);
                AppraiseItem(M, it);
                LaunderItem(M, it);
                if (mRemCB) { void* a[1] = { it }; M.Invoke(mRemCB, nullptr, a, nullptr); }
                StripItemContraband(M, it);
                if (auto* mRC = M.FindMethod(M.object_get_class(it), "RemoveContrabandFeatureFromChildren", 0)) M.Invoke(mRC, it, nullptr, nullptr);
            }
            wchar_t b[112];
            swprintf(b, 112, T(L"全店 %zu 件已鉴定/洗白/去违禁 (品质强化 %d 项)", L"全店 %zu 件已鑑定/洗白/去違禁 (品質強化 %d 項)", L"Processed %zu items (%d upgraded)"), items.size(), rep);
            toast(b);
            break;
        }
        case ACT_ITEM_BEST_QUALITY:
            if (auto* it = GetTargetItem(ctx)) {
                int t = ApplyItemBestQuality(M, it, 0);
                AppraiseItem(M, it);
                LaunderItem(M, it);
                wchar_t b[96]; swprintf(b, 96, T(L"单件极品满配完成 (%d 项强化)", L"單件極品滿配完成 (%d 項強化)", L"Best quality applied (%d)"), t);
                toast(b);
            }
            break;
        case ACT_KIT_APPRAISAL: {
            int n = SpawnAndPlaceKit(M, ps, {
                {"chem_scanner", 1}, {"aug_scanner", 1}, {"uv_filter", 1}, {"gene_scanner", 1}, {"energy_credit_breeder", 1}
            });
            wchar_t b[96]; swprintf(b, 96, T(L"鉴定工具包已发放 %d / 5 件", L"鑑定工具包已發放 %d / 5 件", L"Appraisal kit: %d / 5"), n);
            toast(b);
            break;
        }
        case ACT_KIT_RAT_RANCH: {
            int n = SpawnAndPlaceKit(M, ps, {
                {"animal_cage", 1}, {"auto_butcher", 1}, {"rat", 2}, {"gutterflow_pellet", 2}
            });
            wchar_t b[96]; swprintf(b, 96, T(L"养鼠产线包已发放 %d / 6 件", L"養鼠產線包已發放 %d / 6 件", L"Rat ranch kit: %d / 6"), n);
            toast(b);
            break;
        }
        case ACT_KIT_MACHINES: {
            int n = SpawnAndPlaceKit(M, ps, {
                {"hydroponic", 2}, {"printer", 2}, {"water_purifier", 2}, {"evaporator", 2}, {"chem_finisher", 2}
            });
            wchar_t b[96]; swprintf(b, 96, T(L"10 台机器包已发放 %d / 10 件", L"10 台機器包已發放 %d / 10 件", L"Machines kit: %d / 10"), n);
            toast(b);
            break;
        }
        case ACT_KIT_FOOD_STAMPS: {
            int n = SpawnAndPlaceKit(M, ps, { {"food_stamp", 10} });
            wchar_t b[96]; swprintf(b, 96, T(L"食品券补给包已发放 %d / 10 张", L"食品券補給包已發放 %d / 10 張", L"Food stamps: %d / 10"), n);
            toast(b);
            break;
        }
        case ACT_DOUBLE_CLIENT_BUDGET:
            if (auto* sc = GetCurrentClient(M, ps)) {
                int32_t cc = 0, cb = 0;
                M.GetFieldVal<int32_t>(sc, "clientCash", cc);
                M.GetFieldVal<int32_t>(sc, "clientBudget", cb);
                cc = std::min<int32_t>(999999, std::max<int32_t>(2000, cc * 2));
                cb = std::min<int32_t>(999999, std::max<int32_t>(2000, cb * 2));
                M.SetFieldVal<int32_t>(sc, "clientCash", cc);
                M.SetFieldVal<int32_t>(sc, "clientBudget", cb);
                RefreshNegUI(M);
                wchar_t b[96]; swprintf(b, 96, T(L"顾客现金/预算已翻倍 (%d / %d)", L"顧客現金/預算已翻倍 (%d / %d)", L"Client cash/budget x2 (%d/%d)"), cc, cb);
                toast(b);
            } else toast(T(L"当前柜台无顾客", L"當前櫃台無顧客", L"No client at counter"));
            break;
        case ACT_CLIENT_ACCEPT_MARKUP:
            if (auto* sc = GetCurrentClient(M, ps)) {
                M.SetFieldVal<uint8_t>(sc, "acceptRetailMarkup", 1);
                RefreshNegUI(M);
                toast(T(L"当前顾客已强制接受零售加价", L"當前顧客已強制接受零售加價", L"Client now accepts markup"));
            } else toast(T(L"当前柜台无顾客", L"當前櫃台無顧客", L"No client at counter"));
            break;
        case ACT_SUMMON_WEALTHY_UL:
            if (ps) {
                if (auto* scm = M.GetFieldObj(ps, "storeClientManager")) {
                    auto* sck = M.object_get_class(scm);
                    auto* ul = M.NewString("UL");
                    void* a[1] = { ul };
                    sk_mono::MonoObject* cli = nullptr;
                    if (auto* mP = M.FindMethodStr1(sck, "PickRandomClient")) cli = M.Invoke(mP, scm, a, nullptr);
                    if (!cli) if (auto* mPV = M.FindMethodStr1(sck, "PickRandomValidClient")) cli = M.Invoke(mPV, scm, a, nullptr);
                    if (cli) {
                        uint8_t front = 1;
                        void* aa[2] = { cli, &front };
                        if (auto* mAdd = M.FindMethod(sck, "TryAddClient", 2)) M.Invoke(mAdd, scm, aa, nullptr);
                        if (!GetCurrentClient(M, ps)) {
                            if (auto* mCall = M.FindMethod(M.GameClass("PlayerStore"), "TryCallNextClient", 0)) M.Invoke(mCall, ps, nullptr, nullptr);
                        }
                        toast(T(L"已召来一位上层富裕顾客 (UL)!", L"已召來一位上層富裕顧客 (UL)!", L"Summoned wealthy UL client!"));
                    } else toast(T(L"未能随机出上层顾客", L"未能隨機出上層顧客", L"No UL client returned"));
                }
            }
            break;
        case ACT_ZERO_FINES:
            if (ps) {
                M.SetFieldVal<int32_t>(ps, "foreclosePercentage", 0);
                M.SetFieldVal<int32_t>(ps, "contrabandFinePercentage", 0);
                toast(T(L"违禁罚款与没收比例已归零", L"違禁罰款與沒收比例已歸零", L"Fines & foreclosure zeroed"));
            }
            break;
        case ACT_PURIFY_ALL:
            if (ps) {
                if (auto* hd = M.GetFieldObj(ps, "healthData")) {
                    M.SetFieldVal<int32_t>(hd, "woundState", 0);
                    M.SetFieldVal<uint8_t>(hd, "isWoundStable", 1);
                    M.SetFieldVal<uint8_t>(hd, "isWoundedFresh", 0);
                    M.SetFieldVal<int32_t>(hd, "daysSinceNicotineConsumption", 999);
                    M.SetFieldVal<int32_t>(hd, "daysSinceAlcoholConsumption", 999);
                    M.SetFieldVal<int32_t>(hd, "daysSinceNarcoticConsumption", 999);
                    M.SetFieldVal<int32_t>(hd, "daysSinceSentinelInjection", 0);
                    M.SetFieldVal<int32_t>(hd, "sentinelPool", 0);
                    if (auto* m = M.FindMethod(M.object_get_class(hd), "RefreshAddictionPenaltyFeatures", 0)) M.Invoke(m, hd, nullptr, nullptr);
                }
                if (auto* sd = M.GetFieldObj(ps, "secData")) {
                    auto* sk = M.object_get_class(sd);
                    if (auto* m = M.FindMethod(sk, "ResetCrime", 0)) M.Invoke(m, sd, nullptr, nullptr);
                    M.SetFieldVal<int32_t>(sd, "evidenceLevel", 0);
                }
                M.SetFieldVal<uint8_t>(ps, "isSecurityAlarmActive", 0);
                M.SetFieldVal<int32_t>(ps, "wrongfulReportCount", 0);
                M.SetFieldVal<int32_t>(ps, "garbageLevel", 0);
                M.SetFieldVal<uint8_t>(ps, "isVandalized", 0);
                M.SetFieldVal<int32_t>(ps, "foreclosePercentage", 0);
                M.SetFieldVal<int32_t>(ps, "contrabandFinePercentage", 0);
                M.SetFieldVal<int32_t>(ps, "rentValue", 0);
                M.SetFieldVal<int32_t>(ps, "temporaryRent", 0);
                M.SetFieldVal<int32_t>(ps, "dayUntilRent", 99);
                M.SetFieldVal<int32_t>(ps, "loanValue", 0);
                M.SetFieldVal<int32_t>(ps, "dayUntilLoan", 99);
                toast(T(L"一键净化完成: 治疗/清罪/清垃圾/零罚款/零租贷!", L"一鍵淨化完成: 治療/清罪/清垃圾/零罰款/零租貸!", L"Purified all (heal/crime/trash/bills)!"));
            }
            break;
        case ACT_CLOSE_SHUTTER:
            if (auto* kSh = M.GameClass("StoreShutterButton")) {
                if (auto* sh = M.Invoke(M.FindMethod(kSh, "get_Instance", 0), nullptr, nullptr, nullptr)) {
                    if (M.IsUnityObjAlive(sh)) {
                        if (auto* m = M.FindMethod(kSh, "CloseShutter", 0)) M.Invoke(m, sh, nullptr, nullptr);
                        toast(T(L"已拉下卷帘门闭店", L"已拉下捲簾門閉店", L"Shutter closed"));
                    }
                }
            }
            break;
        case ACT_TOGGLE_PAUSE: {
            float cur = GetUnityTimeScale(M);
            if (cur > 0.05f) {
                SetUnityTimeScale(M, 0.f);
                toast(T(L"营业时间已暂停", L"營業時間已暫停", L"Time paused"));
            } else {
                float restore = (C.timeScale > 0.05f) ? C.timeScale : 1.f;
                SetUnityTimeScale(M, restore);
                toast(T(L"营业时间已恢复", L"營業時間已恢復", L"Time resumed"));
            }
            break;
        }
        case ACT_PRESET_CASUAL:
            C.bargainAlwaysWin = true;
            C.autoCleanTrash = true;
            C.keepPowerOn = true;
            C.autoNoVandalism = true;
            C.lockHealthy = true;
            C.ratRanchGuard = true;
            C.autoRefillUseCount = true;
            C.lockNoRepLoss = true;
            toast(T(L"已应用预设：轻度保肝档", L"已應用預設：輕度保肝檔", L"Preset applied: Cozy Saver"));
            break;
        case ACT_PRESET_TYCOON:
            C.lockCash = true;
            C.lockNoRent = true;
            C.lockNoLoan = true;
            C.bargainAlwaysWin = true;
            C.infiniteClientCash = true;
            C.richWhaleMode = true;
            C.forceAcceptContraband = true;
            C.blockClientExpose = true;
            C.blockClientReport = true;
            C.noInspection = true;
            C.lockNoRepLoss = true;
            C.lockHealthy = true;
            C.lockWealthyTraffic = true;
            C.ratRanchGuard = true;
            C.autoRefillUseCount = true;
            C.autoAppraiseLaunder = true;
            C.autoCareFarmTech = true;
            toast(T(L"已应用预设：全能大亨档", L"已應用預設：全能大亨檔", L"Preset applied: Omni Tycoon"));
            break;
        case ACT_PRESET_RESET_ALL:
            ResetConfigDefaults();
            SetUnityTimeScale(M, 1.f);
            toast(T(L"已关闭全部开关并还原默认流速", L"已關閉全部開關並還原預設流速", L"All toggles OFF & timeScale=1x"));
            break;
        default: break;
    }
}

inline void ApplyInstantTypewriter(MainThreadCtx& ctx, bool wantFast) {
    if (!wantFast && !ctx.fastTypewriterApplied) return;
    auto& M = ctx.M;
    auto* kS = M.GameClass("StoreUIManager");
    if (!kS) return;
    auto* sui = M.Invoke(M.FindMethod(kS, "get_Instance", 0), nullptr, nullptr, nullptr);
    if (!sui || !M.IsUnityObjAlive(sui)) {
        if (!wantFast) ctx.fastTypewriterApplied = false;
        return;
    }
    if (wantFast) {
        float cur = 1.f;
        bool hasField = M.GetFieldVal<float>(sui, "dialogSpeed", cur);
        if (!ctx.fastTypewriterApplied && hasField && cur > 0.01f && cur < 9.5f) {
            ctx.savedDialogSpeed = cur;
        }
        if (!ctx.fastTypewriterApplied || (hasField && cur < 9.5f)) {
            if (hasField) M.SetFieldVal<float>(sui, "dialogSpeed", 10.f);
            if (auto* m0 = M.FindMethod(kS, "SetTypewriterSpeed", 0)) {
                M.Invoke(m0, sui, nullptr, nullptr);
            } else if (auto* m1 = M.FindMethod(kS, "SetTypewriterSpeed", 1)) {
                float fast = 10.f; void* a[1] = { &fast }; M.Invoke(m1, sui, a, nullptr);
            }
            ctx.fastTypewriterApplied = true;
        }
    } else {
        float restore = (ctx.savedDialogSpeed > 0.01f) ? ctx.savedDialogSpeed : 1.f;
        M.SetFieldVal<float>(sui, "dialogSpeed", restore);
        if (auto* m0 = M.FindMethod(kS, "SetTypewriterSpeed", 0)) {
            M.Invoke(m0, sui, nullptr, nullptr);
        } else if (auto* m1 = M.FindMethod(kS, "SetTypewriterSpeed", 1)) {
            void* a[1] = { &restore }; M.Invoke(m1, sui, a, nullptr);
        }
        ctx.fastTypewriterApplied = false;
    }
}

// ---- Per-Frame Continuous Enforcers ----
inline void RunContinuousEnforcers(MainThreadCtx& ctx, sk_mono::MonoObject* ps) {
    auto& M = ctx.M;

    // Auto-pause on menu open
    bool menuOpen = g_menuOpenAtom.load(std::memory_order_relaxed);
    if (C.autoPauseMenu && menuOpen && !ctx.pausedByMenu) {
        ctx.prePauseScale = GetUnityTimeScale(M);
        if (ctx.prePauseScale <= 0.01f) ctx.prePauseScale = 1.f;
        SetUnityTimeScale(M, 0.f);
        ctx.pausedByMenu = true;
    } else if ((!C.autoPauseMenu || !menuOpen) && ctx.pausedByMenu) {
        SetUnityTimeScale(M, ctx.prePauseScale);
        ctx.pausedByMenu = false;
    }

    if (!ps) return;

    if (C.lockCash) M.SetFieldVal<int32_t>(ps, "playerCash", (int32_t)C.targetCash);
    if (C.lockNoRent) { M.SetFieldVal<int32_t>(ps, "rentValue", 0); M.SetFieldVal<int32_t>(ps, "dayUntilRent", 99); }
    if (C.lockNoLoan) { M.SetFieldVal<int32_t>(ps, "loanValue", 0); }
    if (C.autoCleanTrash) M.SetFieldVal<int32_t>(ps, "garbageLevel", 0);
    if (C.keepPowerOn) M.SetFieldVal<uint8_t>(ps, "isPowerOn", 1);
    if (C.autoNoVandalism) M.SetFieldVal<uint8_t>(ps, "isVandalized", 0);
    if (C.lockWealthyTraffic) {
        int32_t att = 0; M.GetFieldVal<int32_t>(ps, "baseStoreAttractiveness", att);
        if (att < 700) M.SetFieldVal<int32_t>(ps, "baseStoreAttractiveness", 700);
    }

    ApplyInstantTypewriter(ctx, C.instantTypewriter);
    if (C.instantClientMove) {
        if (auto* kCM = M.GameClass("StoreClientMono")) {
            if (auto* cm = M.Invoke(M.FindMethod(kCM, "get_Instance", 0), nullptr, nullptr, nullptr)) {
                if (M.IsUnityObjAlive(cm)) {
                    if (auto* m = M.FindMethod(kCM, "SetImmediatlyArrive", 0)) M.Invoke(m, cm, nullptr, nullptr);
                }
            }
        }
    }

    if (C.bargainAlwaysWin) M.SetFieldVal<int32_t>(ps, "dealMakerBargainBonus", 1000);
    if (C.shotgunOutlawMode) M.SetFieldVal<uint8_t>(ps, "isShootingUnlocked", 1);

    if (auto* sc = GetCurrentClient(M, ps)) {
        if (C.bargainAlwaysWin) {
            M.SetFieldVal<int32_t>(sc, "clientImpatience", 0);
            M.SetFieldVal<uint8_t>(sc, "alwaysRejectBadBargain", 0);
            M.SetFieldVal<uint8_t>(sc, "staysAfterFailedBargain", 1);
            M.SetFieldVal<uint8_t>(sc, "isBargainAvailable", 1);
        }
        if (C.infiniteClientCash || C.richWhaleMode) {
            M.SetFieldVal<int32_t>(sc, "clientCash", 999999);
            M.SetFieldVal<int32_t>(sc, "clientBudget", 999999);
            M.SetFieldVal<uint8_t>(sc, "useClientBudget", 0);
        }
        if (C.richWhaleMode) {
            M.SetFieldVal<int32_t>(sc, "buyPriceModifier", 200);
            M.SetFieldVal<int32_t>(sc, "sellPriceModifier", -80);
            M.SetFieldVal<uint8_t>(sc, "isRequireVariety", 0);
            if (auto* bt = M.GetFieldObj(sc, "clientBlackTagList")) M.ClearList(bt);
            if (auto* bi = M.GetFieldObj(sc, "clientBlackIdList")) M.ClearList(bi);
        }
        if (C.forceAcceptContraband) {
            M.SetFieldVal<uint8_t>(sc, "noAcceptingContraband", 0);
            M.SetFieldVal<uint8_t>(sc, "AcceptingContrabandOverride", 1);
        }
        if (C.blockClientExpose) {
            M.SetFieldObj(sc, "canClientExposeFeature", nullptr);
            M.SetFieldVal<uint8_t>(sc, "CanExposeChem", 0);
        }
        if (C.blockClientReport) {
            M.SetFieldVal<uint8_t>(sc, "reported", 0);
            M.SetFieldVal<uint8_t>(sc, "isNoContributeToEvidence", 1);
        }
        if (C.shotgunOutlawMode) {
            M.SetFieldVal<uint8_t>(sc, "nonShootable", 0);
            M.SetFieldVal<uint8_t>(sc, "forceShootable", 1);
            if (C.shotCountsCapture) M.SetFieldVal<uint8_t>(sc, "shotCountsAsCapture", 1);
        }
    }

    if (C.noInspection) {
        if (auto* scm = M.GetFieldObj(ps, "storeClientManager")) {
            M.SetFieldVal<int32_t>(scm, "dayUntilInspection", 999);
        }
        M.SetFieldVal<uint8_t>(ps, "isSecurityAlarmActive", 0);
        M.SetFieldVal<int32_t>(ps, "wrongfulReportCount", 0);
    }

    if (C.lockNoRepLoss) {
        if (auto* rl = M.GetFieldObj(ps, "storeReputations")) {
            std::vector<sk_mono::MonoObject*> reps;
            if (M.ReadListObjects(rl, reps)) {
                for (auto* r : reps) if (r) M.SetFieldVal<float>(r, "repLossMultiplier", 0.f);
            }
        }
    }

    if (C.lockHealthy) {
        if (auto* hd = M.GetFieldObj(ps, "healthData")) {
            M.SetFieldVal<int32_t>(hd, "woundState", 0);
            M.SetFieldVal<int32_t>(hd, "sentinelPool", 0);
            M.SetFieldVal<int32_t>(hd, "daysSinceSentinelInjection", 0);
        }
    }

    // Autopilot: Auto-appraise & launder store items every 2.5s
    ULONGLONG nowTick = GetTickCount64();
    if (C.autoAppraiseLaunder && nowTick - ctx.lastAutoAppraiseTick >= 2500) {
        ctx.lastAutoAppraiseTick = nowTick;
        std::vector<sk_mono::MonoObject*> items;
        CollectAllOwnedItems(M, ps, items);
        for (auto* it : items) {
            if (!it) continue;
            AppraiseItem(M, it);
            LaunderItem(M, it);
        }
    }
    // Autopilot: Auto-finish machines & charge batteries every 3.5s (tag-guarded!)
    if (C.autoCareFarmTech && nowTick - ctx.lastAutoFarmTick >= 3500) {
        ctx.lastAutoFarmTick = nowTick;
        std::vector<sk_mono::MonoObject*> items;
        CollectAllOwnedItems(M, ps, items);
        std::string mTag = GetStaticConstStr(M, "MachineProgressHelper", "PROGRESS_TYPE_MACHINE_TAG");
        std::string pTag = GetStaticConstStr(M, "PowerHelper", "POWER_SOURCE_ITEM_TAG");
        std::string maxKey = GetStaticConstStr(M, "PowerHelper", "POWER_SOURCE_ITEM_MAX_ENERGY");
        auto* kMP = M.GameClass("MachineProgressHelper");
        auto* mF = kMP ? M.FindMethod(kMP, "FinishProgressTypeMachine", 1) : nullptr;
        auto* kP = M.GameClass("PowerHelper");
        const int k2[2] = { -1, sk_mono::MONO_TYPE_I4 };
        auto* mS = kP ? M.FindMethodExact(kP, "SetPowerSourceAt", 2, k2) : nullptr;
        for (auto* it : items) {
            if (!it) continue;
            if (mF && !mTag.empty() && ItemHasTagStr(M, it, mTag)) {
                void* a[1] = { it }; M.Invoke(mF, nullptr, a, nullptr);
            }
            if (mS && !pTag.empty() && ItemHasTagStr(M, it, pTag)) {
                int32_t maxE = ReadItemTagInt(M, it, maxKey, 100);
                if (maxE <= 0) maxE = 100;
                void* a[2] = { it, &maxE }; M.Invoke(mS, nullptr, a, nullptr);
            }
        }
    }
    // Rat ranch health / prion immunity guard (every 3.5s)
    if (C.ratRanchGuard && nowTick - ctx.lastRatGuardTick >= 3500) {
        ctx.lastRatGuardTick = nowTick;
        std::vector<sk_mono::MonoObject*> items;
        CollectAllOwnedItems(M, ps, items);
        for (auto* it : items) {
            if (it) BoostAnimalGenetics(M, it, false);
        }
    }
    // Limited-use item auto-refill guard (every 3.0s)
    if (C.autoRefillUseCount && nowTick - ctx.lastUseCountTick >= 3000) {
        ctx.lastUseCountTick = nowTick;
        std::vector<sk_mono::MonoObject*> items;
        CollectAllOwnedItems(M, ps, items);
        std::string uTag = GetStaticConstStr(M, "UseCountHelper", "USE_COUNT_ITEM_TAG");
        std::string maxKey = GetStaticConstStr(M, "UseCountHelper", "MAX_USE_COUNT_INT");
        auto* kU = M.GameClass("UseCountHelper");
        const int k2[2] = { -1, sk_mono::MONO_TYPE_I4 };
        auto* mSet = kU ? M.FindMethodExact(kU, "SetCurrentUseCount", 2, k2) : nullptr;
        if (mSet && !uTag.empty()) {
            for (auto* it : items) {
                if (it && ItemHasTagStr(M, it, uTag)) {
                    int32_t maxU = ReadItemTagInt(M, it, maxKey, 1);
                    if (maxU > 0) {
                        void* a[2] = { it, &maxU };
                        M.Invoke(mSet, nullptr, a, nullptr);
                    }
                }
            }
        }
    }

    if (C.combatGodMode || C.combatInfAP) {
        if (auto* kGM = M.GameClass("GameMaster")) {
            if (auto* gm = M.Invoke(M.FindMethod(kGM, "get_current", 0), nullptr, nullptr, nullptr)) {
                if (auto* rm = M.Invoke(M.FindMethod(kGM, "get_raidManager", 0), gm, nullptr, nullptr)) {
                    if (C.combatInfAP) M.SetFieldVal<int32_t>(rm, "actionPointsRemaining", 99);
                    if (C.combatGodMode) {
                        if (auto* cl = M.Invoke(M.FindMethod(M.object_get_class(rm), "GetAllPlayerCharacters", 0), rm, nullptr, nullptr)) {
                            std::vector<sk_mono::MonoObject*> cs;
                            if (M.ReadListObjects(cl, cs)) {
                                for (auto* c : cs) {
                                    if (!c) continue;
                                    auto* ck = M.object_get_class(c);
                                    int32_t mh = 100;
                                    if (auto* mMH = M.FindMethod(ck, "get_maxHealth", 0)) UnboxRet(M, M.Invoke(mMH, c, nullptr, nullptr), mh);
                                    if (auto* mSH = M.FindMethod(ck, "set_health", 1)) { void* a[1] = { &mh }; M.Invoke(mSH, c, a, nullptr); }
                                    if (auto* mSM = M.FindMethod(ck, "set_currentMorale", 1)) { int32_t m = 100; void* a[1] = { &m }; M.Invoke(mSM, c, a, nullptr); }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

// ---- Snapshot Publisher (~10Hz) ----
inline void PublishSnapshot(MainThreadCtx& ctx, sk_mono::MonoObject* ps) {
    auto& M = ctx.M;
    GameSnapshot s;
    s.monoReady = M.ready;
    s.inGame = (ps != nullptr);
    s.mtTicks = g_mtTicks.load(std::memory_order_relaxed);
    s.excCount = M.excCount;
    s.statusMsg = ctx.lastStatus;
    s.timeScale = GetUnityTimeScale(M);

    if (auto* kDM = M.GameClass("DevMode")) {
        if (auto* dm = M.Invoke(M.FindMethod(kDM, "get_Instance", 0), nullptr, nullptr, nullptr)) {
            uint8_t on = 0; M.GetFieldVal<uint8_t>(dm, "<isOn>k__BackingField", on);
            s.devModeOn = (on != 0);
        }
    }

    if (ps) {
        s.storeName = sk_mono::MonoApi::Utf8ToWide(M.GetFieldStr(ps, "storeName"));
        s.playerName = sk_mono::MonoApi::Utf8ToWide(M.GetFieldStr(ps, "playerName"));
        M.GetFieldVal<int32_t>(ps, "playerCash", s.cash);
        M.GetFieldVal<int32_t>(ps, "wildFavor", s.wildFavor);
        M.GetFieldVal<int32_t>(ps, "rentValue", s.rentVal);
        M.GetFieldVal<int32_t>(ps, "dayUntilRent", s.rentDays);
        M.GetFieldVal<int32_t>(ps, "loanValue", s.loanVal);
        M.GetFieldVal<int32_t>(ps, "dayUntilLoan", s.loanDays);
        uint8_t b = 0;
        if (M.GetFieldVal<uint8_t>(ps, "IsPropertyPaid", b)) s.propertyPaid = (b != 0);
        M.GetFieldVal<int32_t>(ps, "garbageLevel", s.garbage);
        if (M.GetFieldVal<uint8_t>(ps, "isPowerOn", b)) s.powerOn = (b != 0);
        M.GetFieldVal<int32_t>(ps, "baseStoreAttractiveness", s.attract);
        if (M.GetFieldVal<uint8_t>(ps, "isVandalized", b)) s.vandalized = (b != 0);
        s.lotteryWin = sk_mono::MonoApi::Utf8ToWide(M.GetFieldStr(ps, "currentWinningLotteryNumber"));
        M.GetFieldVal<int32_t>(ps, "cartelExitStage", s.cartelStage);
        if (M.GetFieldVal<uint8_t>(ps, "isCartelExited", b)) s.cartelExited = (b != 0);
        M.GetFieldVal<int32_t>(ps, "visitLeftTonight", s.visitLeft);
        M.GetFieldVal<int32_t>(ps, "scavengingAttempts", s.scavLeft);
        M.GetFieldVal<int32_t>(ps, "appraiserLevel", s.appraiserLvl);
        M.GetFieldVal<double>(ps, "appraisalProgress", s.appraiserProg);
        if (M.GetFieldVal<uint8_t>(ps, "hasBusinessPermit", b)) s.permit = (b != 0);
        if (M.GetFieldVal<uint8_t>(ps, "isVendingMachineUnlocked", b)) s.vendingOn = (b != 0);
        if (M.GetFieldVal<uint8_t>(ps, "isVendingFountainUnlocked", b)) s.fountainOn = (b != 0);
        if (M.GetFieldVal<uint8_t>(ps, "isShootingUnlocked", b)) s.shootOn = (b != 0);
        if (M.GetFieldVal<uint8_t>(ps, "isSecurityAlarmActive", b)) s.alarmActive = (b != 0);
        M.GetFieldVal<int32_t>(ps, "wrongfulReportCount", s.wrongfulReports);
        M.GetFieldVal<int32_t>(ps, "storeState", s.storeState);

        if (auto* kD = M.GameClass("StoreDate")) {
            if (auto* td = M.Invoke(M.FindMethod(kD, "GetDateToday", 0), nullptr, nullptr, nullptr)) {
                M.GetFieldVal<int32_t>(td, "day", s.dateDay);
                M.GetFieldVal<int32_t>(td, "month", s.dateMonth);
                M.GetFieldVal<int32_t>(td, "year", s.dateYear);
            }
        }
        if (auto* scm = M.GetFieldObj(ps, "storeClientManager")) {
            M.GetFieldVal<int32_t>(scm, "dayUntilInspection", s.inspectDays);
            if (auto* cs = M.GetFieldObj(scm, "clientStack")) {
                std::vector<sk_mono::MonoObject*> q; M.ReadListObjects(cs, q);
                s.queueCount = (int)q.size();
            }
        }
        if (auto* sc = GetCurrentClient(M, ps)) {
            s.hasClient = true;
            s.cliName = sk_mono::MonoApi::Utf8ToWide(M.GetFieldStr(sc, "displayName"));
            s.cliRealName = sk_mono::MonoApi::Utf8ToWide(M.GetFieldStr(sc, "realName"));
            {
                std::string rawFac = M.GetFieldStr(sc, "clientFaction");
                std::string facDisp = rawFac;
                if (!rawFac.empty()) {
                    if (auto* kSR = M.GameClass("StoreReputation")) {
                        if (auto* mFN = M.FindMethodStr1(kSR, "GetFactionNameByID")) {
                            auto* idMs = M.NewString(rawFac.c_str()); void* a[1] = { idMs };
                            if (auto* nmObj = M.Invoke(mFN, nullptr, a, nullptr)) {
                                std::string loc = StripUnityRichText(M.GetString(reinterpret_cast<sk_mono::MonoString*>(nmObj)));
                                if (!loc.empty()) facDisp = loc;
                            }
                        }
                    }
                }
                if ((facDisp.empty() || facDisp == rawFac) && C.uiLang != 2) {
                    if (const wchar_t* fb = TranslateFactionFallback(rawFac)) s.cliFaction = fb;
                }
                if (s.cliFaction.empty()) s.cliFaction = sk_mono::MonoApi::Utf8ToWide(facDisp.empty() ? rawFac : facDisp);
            }
            M.GetFieldVal<int32_t>(sc, "clientCash", s.cliCash);
            M.GetFieldVal<int32_t>(sc, "clientBudget", s.cliBudget);
            if (M.GetFieldVal<uint8_t>(sc, "isWanted", b)) s.cliWanted = (b != 0);
            if (M.GetFieldVal<uint8_t>(sc, "isStealthWanted", b)) s.cliStealthWanted = (b != 0);
            if (M.GetFieldVal<uint8_t>(sc, "isSecurity", b)) s.cliSecurity = (b != 0);
            if (M.GetFieldVal<uint8_t>(sc, "isAug", b)) s.cliAug = (b != 0);
            M.GetFieldVal<int32_t>(sc, "augTier", s.cliAugTier);
            if (M.GetFieldVal<uint8_t>(sc, "isAugScanned", b)) s.cliAugScanned = (b != 0);
            M.GetFieldVal<int32_t>(sc, "clientIntent", s.cliIntent);
            M.GetFieldVal<int32_t>(sc, "reportReward", s.cliReward);
            if (M.GetFieldVal<uint8_t>(sc, "acceptRetailMarkup", b)) s.cliAcceptMarkup = (b != 0);
        }
        if (auto* sd = M.GetFieldObj(ps, "secData")) {
            M.GetFieldVal<int32_t>(sd, "evidenceLevel", s.evidenceLvl);
            if (auto* m = M.FindMethod(M.object_get_class(sd), "GetTotalCrimeValue", 0)) {
                UnboxRet(M, M.Invoke(m, sd, nullptr, nullptr), s.crimeTotal);
            }
        }
        if (auto* st = GetStoreStation(M)) {
            M.GetFieldVal<int32_t>(st, "order", s.stationOrder);
            M.GetFieldVal<int32_t>(st, "traffic", s.stationTraffic);
            M.GetFieldVal<int32_t>(st, "happiness", s.stationHappiness);
            if (auto* sem = M.GetFieldObj(st, "storeEventManager")) {
                if (auto* ae = M.GetFieldObj(sem, "activeEvents")) {
                    std::vector<sk_mono::MonoObject*> evs; M.ReadListObjects(ae, evs);
                    s.activeEvents = (int)evs.size();
                }
            }
            if (auto* om = M.GetFieldObj(st, "storeOperationManager")) {
                M.GetFieldVal<int32_t>(om, "lowerLevelUnrest", s.opUnrest);
                M.GetFieldVal<int32_t>(om, "upperLevelFriendliness", s.opFriendly);
                M.GetFieldVal<int32_t>(om, "revPower", s.opRev);
                M.GetFieldVal<int32_t>(om, "secPower", s.opSec);
                M.GetFieldVal<int32_t>(om, "blackMarketPower", s.opBm);
            }
        }
        // Magnifier / Inspection X-Ray
        if (auto* kIU = M.GameClass("InspectionUIManager")) {
            if (auto* ui = M.Invoke(M.FindMethod(kIU, "get_Instance", 0), nullptr, nullptr, nullptr)) {
                if (M.IsUnityObjAlive(ui)) {
                    if (auto* ii = M.GetFieldObj(ui, "currentInspectingItem")) {
                        s.inspectValid = true;
                        s.inspectName = sk_mono::MonoApi::Utf8ToWide(M.GetFieldStr(ii, "<name>k__BackingField"));
                        if (s.inspectName.empty()) s.inspectName = sk_mono::MonoApi::Utf8ToWide(M.GetFieldStr(ii, "<identifier>k__BackingField"));
                        auto* ik = M.object_get_class(ii);
                        auto* mIsT = M.FindMethodStr1(ik, "IsTag");
                        std::string clues;
                        auto checkTag = [&](const char* tagName, const char* label) {
                            if (!mIsT) return;
                            auto* ts = M.NewString(tagName); void* a[1] = { ts };
                            bool has = false;
                            if (UnboxRet(M, M.Invoke(mIsT, ii, a, nullptr), has) && has) {
                                if (!clues.empty()) clues += ", ";
                                clues += label;
                            }
                        };
                        checkTag("CIGARETTE_LETTERING_ISSUE", "字体破绽");
                        checkTag("CIGARETTE_COLOR_ISSUE", "色差破绽");
                        checkTag("CIGARETTE_SEAL_ISSUE", "封口破绽");
                        checkTag("CIGARETTE_LOGO_ISSUE", "Logo破绽");
                        checkTag("CIGARETTE_BOX_ISSUE", "盒身破绽");
                        checkTag("STAMP_SEAL_ISSUE", "邮票封标");
                        checkTag("STAMP_LOGO_ISSUE", "邮票Logo");
                        checkTag("STAMP_CHIP_ISSUE", "邮票芯片");
                        checkTag("STAMP_LETTERING_ISSUE", "邮票字迹");
                        checkTag("STAMP_AMOUNT_ISSUE", "邮票面额");
                        checkTag("ISSUE_INDICATOR", "指示灯异常");
                        checkTag("ISSUE_LABEL", "标签异常");
                        checkTag("ISSUE_COLOR", "颜色异常");
                        checkTag("ISSUE_SERIAL", "序列号异常");
                        checkTag("ISSUE_BODY", "管身异常");
                        if (clues.empty()) {
                            s.inspectVerdict = T(L"未检出造假标签 (正品或非检测类)", L"未檢出造假標籤 (正品或非檢測類)", L"Clean / No issue tags");
                            s.inspectClues = L"-";
                        } else {
                            s.inspectVerdict = T(L"发现假货破绽!", L"發現假貨破綻!", L"COUNTERFEIT DETECTED!");
                            s.inspectClues = sk_mono::MonoApi::Utf8ToWide(clues);
                        }
                        if (auto* kAH = M.GameClass("AppHandHelper")) {
                            int32_t v = 0; void* a[1] = { ii };
                            if (auto* m = M.FindMethod(kAH, "GetCorrectValue", 1)) if (UnboxRet(M, M.Invoke(m, nullptr, a, nullptr), v) && v > 0) s.inspectTrueVal = v;
                        }
                        if (s.inspectTrueVal == 0) {
                            if (auto* kAN = M.GameClass("AppNavHelper")) {
                                int32_t v = 0; void* a[1] = { ii };
                                if (auto* m = M.FindMethod(kAN, "GetCorrectValue", 1)) if (UnboxRet(M, M.Invoke(m, nullptr, a, nullptr), v) && v > 0) s.inspectTrueVal = v;
                            }
                        }
                    }
                }
            }
        }
        if (auto* hd = M.GetFieldObj(ps, "healthData")) {
            M.GetFieldVal<int32_t>(hd, "woundState", s.woundState);
            M.GetFieldVal<int32_t>(hd, "sentinelPool", s.sentinelPool);
            M.GetFieldVal<int32_t>(hd, "luck", s.luck);
            M.GetFieldVal<int32_t>(hd, "liquidLuckDaysLeft", s.liquidLuckDays);
            int32_t n = 999, al = 999, na = 999;
            M.GetFieldVal<int32_t>(hd, "daysSinceNicotineConsumption", n);
            M.GetFieldVal<int32_t>(hd, "daysSinceAlcoholConsumption", al);
            M.GetFieldVal<int32_t>(hd, "daysSinceNarcoticConsumption", na);
            s.hasAddiction = (n < 7 || al < 7 || na < 7);
        }
        if (auto* ed = M.GetFieldObj(ps, "expeditionData")) {
            if (auto* hl = M.GetFieldObj(ed, "hirelings")) {
                std::vector<sk_mono::MonoObject*> hs; M.ReadListObjects(hl, hs);
                s.hirelingTotal = (int)hs.size();
                for (auto* h : hs) {
                    int32_t st = 0; if (h && M.GetFieldVal<int32_t>(h, "status", st) && (st == 2 || st == 4)) s.hirelingDown++;
                }
            }
            if (auto* rl = M.GetFieldObj(ed, "runs")) {
                std::vector<sk_mono::MonoObject*> rs; M.ReadListObjects(rl, rs);
                for (auto* r : rs) {
                    int32_t outc = 0; if (r && M.GetFieldVal<int32_t>(r, "outcome", outc) && outc == 0) s.expActive++;
                }
            }
        }
        if (auto* kGM = M.GameClass("GameMaster")) {
            if (auto* gm = M.Invoke(M.FindMethod(kGM, "get_current", 0), nullptr, nullptr, nullptr)) {
                bool ir = false, ic = false;
                if (auto* m = M.FindMethod(kGM, "InRaid", 0)) UnboxRet(M, M.Invoke(m, gm, nullptr, nullptr), ir);
                if (auto* m = M.FindMethod(kGM, "InCombat", 0)) UnboxRet(M, M.Invoke(m, gm, nullptr, nullptr), ic);
                s.inRaid = ir; s.inCombat = ic;
            }
        }
        if (auto* rl = M.GetFieldObj(ps, "storeReputations")) {
            std::vector<sk_mono::MonoObject*> reps;
            if (M.ReadListObjects(rl, reps)) {
                auto* kSR = M.GameClass("StoreReputation");
                auto* mFN = kSR ? M.FindMethodStr1(kSR, "GetFactionNameByID") : nullptr;
                for (auto* r : reps) {
                    if (!r) continue;
                    FactionSnap fs;
                    fs.id = M.GetFieldStr(r, "factionId");
                    std::string disp = StripUnityRichText(M.GetFieldStr(r, "factionDisplay"));
                    if ((disp.empty() || disp == fs.id) && mFN) {
                        auto* idMs = M.NewString(fs.id.c_str()); void* a[1] = { idMs };
                        if (auto* nmObj = M.Invoke(mFN, nullptr, a, nullptr)) {
                            std::string loc = StripUnityRichText(M.GetString(reinterpret_cast<sk_mono::MonoString*>(nmObj)));
                            if (!loc.empty()) disp = loc;
                        }
                    }
                    if ((disp.empty() || disp == fs.id) && C.uiLang != 2) {
                        if (const wchar_t* fb = TranslateFactionFallback(fs.id)) fs.display = fb;
                    }
                    if (fs.display.empty()) fs.display = sk_mono::MonoApi::Utf8ToWide(disp.empty() ? fs.id : disp);
                    M.GetFieldVal<double>(r, "amount", fs.rep);
                    if (auto* pl = M.GetFieldObj(r, "perks")) {
                        std::vector<sk_mono::MonoObject*> perks; M.ReadListObjects(pl, perks);
                        fs.perkCount = (int)perks.size();
                        for (auto* pk : perks) {
                            uint8_t u = 0; if (pk && M.GetFieldVal<uint8_t>(pk, "isUnlocked", u) && u) fs.unlockedPerks++;
                        }
                    }
                    s.factions.push_back(std::move(fs));
                }
            }
        }
        if (ctx.lastNetCacheLang != C.uiLang) {
            ctx.netTitleCache.clear();
            ctx.lastNetCacheLang = C.uiLang;
        }
        if (auto* kNU = M.GameClass("NetworkUpgrade")) {
            if (auto* listObj = M.Invoke(M.FindMethod(kNU, "GetDefinitionsInOrder", 0), nullptr, nullptr, nullptr)) {
                std::vector<sk_mono::MonoObject*> defs;
                if (M.ReadListObjects(listObj, defs)) {
                    auto* mIsU = M.FindMethod(kNU, "IsUnlocked", 1);
                    auto* mLocT = M.FindMethod(kNU, "GetLocalizedTitle", 0);
                    for (auto* d : defs) {
                        if (!d) continue;
                        NetUpgSnap nu;
                        nu.id = M.GetFieldStr(d, "id");
                        auto cit = ctx.netTitleCache.find(nu.id);
                        if (cit != ctx.netTitleCache.end()) {
                            nu.title = cit->second;
                        } else {
                            std::wstring title;
                            if (mLocT) {
                                if (auto* tObj = M.Invoke(mLocT, d, nullptr, nullptr)) {
                                    std::string lt = StripUnityRichText(M.GetString(reinterpret_cast<sk_mono::MonoString*>(tObj)));
                                    if (!lt.empty() && lt != nu.id) title = sk_mono::MonoApi::Utf8ToWide(lt);
                                }
                            }
                            bool hasCjk = false;
                            for (wchar_t ch : title) if (ch >= 0x4E00 && ch <= 0x9FFF) { hasCjk = true; break; }
                            if ((!hasCjk || title.empty()) && C.uiLang != 2) {
                                if (const wchar_t* fb = TranslateNetUpgradeFallback(nu.id)) title = fb;
                            }
                            if (title.empty()) title = sk_mono::MonoApi::Utf8ToWide(nu.id);
                            ctx.netTitleCache[nu.id] = title;
                            nu.title = std::move(title);
                        }
                        M.GetFieldVal<int32_t>(d, "cost", nu.cost);
                        if (mIsU) {
                            auto* ms = M.NewString(nu.id.c_str()); void* a[1] = { ms };
                            bool u = false; UnboxRet(M, M.Invoke(mIsU, nullptr, a, nullptr), u);
                            nu.unlocked = u;
                        }
                        s.netUpgrades.push_back(std::move(nu));
                    }
                }
            }
        }
        // Tracked item
        if (auto* it = GetTargetItem(ctx)) {
            TrackedItemSnap ti;
            ti.valid = true;
            ti.pinned = ctx.pinnedItem.Valid();
            ti.id = M.GetFieldStr(it, "<identifier>k__BackingField");
            ti.name = sk_mono::MonoApi::Utf8ToWide(M.GetFieldStr(it, "<name>k__BackingField"));
            if (ti.name.empty()) ti.name = sk_mono::MonoApi::Utf8ToWide(ti.id);
            M.GetFieldVal<int32_t>(it, "<unitCount>k__BackingField", ti.count);
            M.GetFieldVal<int64_t>(it, "<unitBaseValue>k__BackingField", ti.baseVal);
            M.GetFieldVal<int64_t>(it, "<unitValue>k__BackingField", ti.curVal);
            if (auto* kA = M.GameClass("AppraisalHelper")) {
                if (auto* m = M.FindMethod(kA, "GetCorrectBaseValue", 1)) {
                    void* a[1] = { it };
                    int32_t tv = 0;
                    if (UnboxRet(M, M.Invoke(m, nullptr, a, nullptr), tv)) ti.trueVal = tv;
                }
            }
            if (auto* kS = M.GameClass("StolenHelper")) {
                bool st = false; void* a[1] = { it };
                if (auto* m = M.FindMethod(kS, "IsStolenItem", 1)) UnboxRet(M, M.Invoke(m, nullptr, a, nullptr), st);
                ti.isStolen = st;
            }
            if (auto* fl = M.GetFieldObj(it, "itemFeatures")) {
                std::vector<sk_mono::MonoObject*> feats; M.ReadListObjects(fl, feats);
                ti.featTotal = (int)feats.size();
                for (auto* f : feats) {
                    if (!f) continue;
                    uint8_t ex = 0; M.GetFieldVal<uint8_t>(f, "isFeatureExposed", ex);
                    if (!ex) ti.featHidden++;
                }
            }
            s.tracked = std::move(ti);
        }
        // Lazy-load item catalog once in-game
        if (!ctx.catalogLoaded) {
            LoadItemCatalog(M);
        }
    } else {
        // Safely release pinned item when back on Main Menu
        if (ctx.pinnedItem.Valid()) ctx.pinnedItem.Reset();
    }

    std::lock_guard<std::mutex> lk(g_snapMtx);
    s.catalogTotal = (int)g_catalog.size();
    int locCnt = 0;
    for (const auto& ci : g_catalog) if (ci.localized) locCnt++;
    s.catalogLocalized = locCnt;
    g_snap = std::move(s);
}

// ---- Main-Thread Tick Entry Point ----
inline void TickMainThread() {
    if (g_mt.reentrant) return;
    g_mt.reentrant = true;

    if (!g_mt.M.ready) {
        if (!g_mt.M.Init()) {
            g_mt.reentrant = false;
            return;
        }
    }
    if (!g_mt.M.thread_current()) {
        g_mt.M.thread_attach(g_mt.M.domain);
    }

    g_mtTicks.fetch_add(1, std::memory_order_relaxed);

    if (g_unloadRequested.load(std::memory_order_relaxed)) {
        ApplyInstantTypewriter(g_mt, false);
        if (g_mt.pausedByMenu) {
            SetUnityTimeScale(g_mt.M, g_mt.prePauseScale);
            g_mt.pausedByMenu = false;
        } else if (C.timeScale != 1.f) {
            SetUnityTimeScale(g_mt.M, 1.f);
        }
        g_mt.pinnedItem.Reset();
        g_unloadDone.store(true, std::memory_order_release);
        g_mt.reentrant = false;
        return;
    }

    auto* ps = GetPlayerStore(g_mt.M);

    // Drain queued actions
    std::vector<ModAction> batch;
    {
        std::lock_guard<std::mutex> lk(g_actMtx);
        while (!g_actQueue.empty()) {
            batch.push_back(std::move(g_actQueue.front()));
            g_actQueue.pop();
        }
    }
    for (auto& a : batch) ExecuteAction(g_mt, a);

    ULONGLONG now = GetTickCount64();
    if (now - g_mt.lastEnforceTick >= 50) {
        g_mt.lastEnforceTick = now;
        RunContinuousEnforcers(g_mt, ps);
    }
    if (ps && g_mt.catalogLoaded) {
        StepCatalogLocalization(g_mt, 40);
    }
    if (now - g_mt.lastSnapTick >= 150 || !batch.empty()) {
        g_mt.lastSnapTick = now;
        PublishSnapshot(g_mt, ps);
    }

    g_mt.reentrant = false;
}

} // namespace sk_mod
