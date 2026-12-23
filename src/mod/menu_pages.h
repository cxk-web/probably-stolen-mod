#pragma once
// 6-Category × 17-SubTab dark-glass menu layout for ProbablyStolenMod v1.4.3.
#include "ui_widgets.h"
#include "game_actions.h"
#include "feature_search.h"

namespace sk_mod {

enum PageId : int {
    PAGE_ECON_CASH = 0,
    PAGE_ECON_ENV,
    PAGE_ECON_UPG,
    PAGE_CLI_BARGAIN,
    PAGE_CLI_RADAR,
    PAGE_CLI_SUMMON,
    PAGE_ITEM_BATCH,
    PAGE_ITEM_EDIT,
    PAGE_ITEM_SPAWN,
    PAGE_SEC_OPS,
    PAGE_SEC_FACTION,
    PAGE_PROD_BIO,
    PAGE_PROD_TECH,
    PAGE_PROD_COMBAT,
    PAGE_DEV_SANDBOX,
    PAGE_DEV_HOTKEYS,
    PAGE_DEV_CONFIG,
};

struct SubDef { const wchar_t* sc; const wchar_t* tc; const wchar_t* en; int pageId; };
struct CatDef { const wchar_t* sc; const wchar_t* tc; const wchar_t* en; int subCnt; SubDef subs[3]; };

inline const CatDef kNav[6] = {
    { L"店铺经营", L"店鋪經營", L"Store", 3, {
        { L"资金债务", L"資金債務", L"Cash & Debt", PAGE_ECON_CASH },
        { L"日程环境", L"日程環境", L"Time & Env",  PAGE_ECON_ENV  },
        { L"升级许可", L"升級許可", L"Upgrades",    PAGE_ECON_UPG  },
    }},
    { L"议价顾客", L"議價顧客", L"Clients", 3, {
        { L"议价操控", L"議價操控", L"Bargain",     PAGE_CLI_BARGAIN },
        { L"顾客执法", L"顧客執法", L"Radar & Law", PAGE_CLI_RADAR   },
        { L"定向召唤", L"定向召喚", L"Summon VIP",  PAGE_CLI_SUMMON  },
    }},
    { L"物品工坊", L"物品工坊", L"Items", 3, {
        { L"全店批量", L"全店批量", L"Store Batch", PAGE_ITEM_BATCH },
        { L"单件精编", L"單件精編", L"Live Editor", PAGE_ITEM_EDIT  },
        { L"全图鉴刷物", L"全圖鑑刷物", L"Spawner", PAGE_ITEM_SPAWN },
    }},
    { L"治安派系", L"治安派系", L"Factions", 2, {
        { L"治安事件", L"治安事件", L"Security",    PAGE_SEC_OPS     },
        { L"派系声望", L"派系聲望", L"Reputation",  PAGE_SEC_FACTION },
    }},
    { L"生产战斗", L"生產戰鬥", L"Prod & RPG", 3, {
        { L"水农牧酿", L"水農牧釀", L"Bio & Farm",  PAGE_PROD_BIO    },
        { L"化冶枪械", L"化冶槍械", L"Tech & Gun",  PAGE_PROD_TECH   },
        { L"健康战斗", L"健康戰鬥", L"Health/Raid", PAGE_PROD_COMBAT },
    }},
    { L"调试系统", L"調試系統", L"System", 3, {
        { L"沙盒调试", L"沙盒調試", L"Dev & Fun",   PAGE_DEV_SANDBOX },
        { L"全局热键", L"全域熱鍵", L"Hotkeys",     PAGE_DEV_HOTKEYS },
        { L"配置信息", L"設定資訊", L"Config",      PAGE_DEV_CONFIG  },
    }},
};

inline void DrawInMenuBanner(Graphics& g, float cx, float cy, float cw, const GameSnapshot& s) {
    if (!s.monoReady) {
        FillRound(g, RectF(cx, cy, cw, 30.f), 7.f, Color(230, 88, 32, 42));
        Text(g, T(L"正在连接 Unity Mono 运行时...", L"正在連線 Unity Mono 執行階段...", L"Attaching to Unity Mono..."),
             RectF(cx + 12.f, cy, cw - 24.f, 30.f), WarnC(), g_fontS);
    } else if (!s.inGame) {
        FillRound(g, RectF(cx, cy, cw, 30.f), 7.f, Color(230, 52, 44, 22));
        Text(g, T(L"当前在主菜单：请读取或新建存档进入店铺后使用实时修改",
                  L"當前在主選單：請讀取或新建存檔進入店鋪後使用即時修改",
                  L"Main Menu detected: load a save to enable live store editing"),
             RectF(cx + 12.f, cy, cw - 24.f, 30.f), WarnC(), g_fontS);
    }
}

// ---- Page 0: Cash & Debt ----
inline void DrawEconCash(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 330.f, T(L"信用点与好感", L"信用點與好感", L"Credits & Favor"));
    float y = cy + 36.f;
    NumericInputReset(g, cx + 10.f, y, colW - 20.f, T(L"目标信用点", L"目標信用點", L"Target Cash"), &C.targetCash, 0.f, 99999999.f, 99999.f);
    y += 40.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"立即设定", L"立即設定", L"Set Now"), 32.f, true, false, off)) QueueAction(ACT_SET_CASH);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"+100,000", L"+100,000", L"+100,000"), 32.f, false, false, off)) QueueAction(ACT_ADD_CASH, 100000);
    y += 38.f;
    NumericInputReset(g, cx + 10.f, y, colW - 20.f, T(L"快捷增减额", L"快捷增減額", L"Quick Delta"), &C.cashDelta, 100.f, 10000000.f, 10000.f);
    y += 40.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"增加 +", L"增加 +", L"Add +"), 30.f, false, false, off)) QueueAction(ACT_ADD_CASH);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"减少 -", L"減少 -", L"Sub -"), 30.f, false, false, off)) QueueAction(ACT_SUB_CASH);
    y += 38.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"锁定信用点", L"鎖定信用點", L"Lock Credits"), &C.lockCash);
    y += 42.f;
    NumericInputReset(g, cx + 10.f, y, colW - 20.f, T(L"荒野好感", L"荒野好感", L"Wild Favor"), &C.targetWildFavor, -100.f, 99999.f, 100.f);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"应用荒野好感", L"應用荒野好感", L"Apply Wild Favor"), 30.f, false, false, off)) QueueAction(ACT_SET_WILD_FAVOR);

    Card(g, cx, cy + 344.f, colW, 180.f, T(L"定价倍率与股东", L"定價倍率與股東", L"Markup & Shareholders"));
    y = cy + 380.f;
    SliderReset(g, cx + 10.f, y, colW - 20.f, T(L"零售/违禁加价%", L"零售/違禁加價%", L"Markup %"), &C.retailMarkup, 0.f, 500.f, L"%.0f%%", 100.f); y += 48.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"应用全部加价倍率", L"應用全部加價倍率", L"Apply Markups"), 32.f, false, false, off)) QueueAction(ACT_SET_MARKUP);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"一键成为四大财团股东", L"一鍵成為四大財團股東", L"Unlock 4x Shareholders"), 32.f, true, false, off)) QueueAction(ACT_UNLOCK_SHAREHOLDERS);

    Card(g, rx, cy, colW, 330.f, T(L"房租 / 贷款 / 产权", L"房租 / 貸款 / 產權", L"Rent, Loan & Deed"));
    y = cy + 36.f;
    NumericInputReset(g, rx + 10.f, y, colW - 20.f, T(L"目标房租", L"目標房租", L"Target Rent"), &C.targetRent, 0.f, 999999.f, 0.f);
    y += 40.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"修改房租金额", L"修改房租金額", L"Set Rent Value"), 30.f, false, false, off)) QueueAction(ACT_SET_RENT);
    y += 38.f;
    NumericInputReset(g, rx + 10.f, y, colW - 20.f, T(L"交租倒计时", L"交租倒數", L"Rent Days"), &C.targetRentDays, 1.f, 999.f, 30.f);
    y += 40.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"设定距交租天数", L"設定距交租天數", L"Set Rent Countdown"), 30.f, false, false, off)) QueueAction(ACT_SET_RENT_DAYS);
    y += 38.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"永久免房租", L"永久免房租", L"No Rent Lock"), &C.lockNoRent);
    y += 40.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"锁定零贷款", L"鎖定零貸款", L"Zero Loan Lock"), &C.lockNoLoan);
    y += 42.f;
    if (Button(g, rx + 10.f, y, (colW - 26.f) * 0.5f, T(L"一键还贷款", L"一鍵還貸款", L"Pay Loan"), 32.f, true, false, off)) QueueAction(ACT_PAY_LOAN);
    if (Button(g, rx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"买断产权", L"買斷產權", L"Buyout Deed"), 32.f, true, false, off)) QueueAction(ACT_BUYOUT_STORE);

    Card(g, rx, cy + 344.f, colW, 180.f, T(L"实时财务概览", L"即時財務概覽", L"Live Telemetry"));
    y = cy + 382.f;
    wchar_t b[96];
    swprintf(b, 96, L"%d", s.cash); KvLine(g, rx + 14.f, y, colW - 28.f, T(L"当前信用点", L"當前信用點", L"Cash"), b); y += 24.f;
    swprintf(b, 96, L"%d", s.wildFavor); KvLine(g, rx + 14.f, y, colW - 28.f, T(L"荒野好感", L"荒野好感", L"Wild Favor"), b); y += 24.f;
    swprintf(b, 96, T(L"%d (%d天)", L"%d (%d天)", L"%d (%dd)"), s.rentVal, s.rentDays); KvLine(g, rx + 14.f, y, colW - 28.f, T(L"当前房租", L"當前房租", L"Rent"), b); y += 24.f;
    swprintf(b, 96, T(L"%d (%d天)", L"%d (%d天)", L"%d (%dd)"), s.loanVal, s.loanDays); KvLine(g, rx + 14.f, y, colW - 28.f, T(L"当前贷款", L"當前貸款", L"Loan"), b); y += 24.f;
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"店铺产权", L"店鋪產權", L"Property"), s.propertyPaid ? T(L"已买断", L"已買斷", L"Owned") : T(L"租赁中", L"租賃中", L"Rented"), s.propertyPaid ? GoodC() : DimC());
}

// ---- Page 1: Schedule & Environment ----
inline void DrawEconEnv(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 342.f, T(L"日程与时间流速", L"日程與時間流速", L"Schedule & Speed"));
    float y = cy + 36.f;
    float bw3 = (colW - 32.f) / 3.f;
    if (Button(g, cx + 10.f, y, bw3, T(L"开店", L"開店", L"Open"), 32.f, true, false, off)) QueueAction(ACT_OPEN_SHUTTER);
    if (Button(g, cx + 16.f + bw3, y, bw3, T(L"闭店", L"閉店", L"Close"), 32.f, false, false, off)) QueueAction(ACT_CLOSE_SHUTTER);
    if (Button(g, cx + 22.f + bw3 * 2.f, y, bw3, T(L"结束当天", L"結束當天", L"End Day"), 32.f, false, false, off)) QueueAction(ACT_END_DAY);
    y += 40.f;
    SliderReset(g, cx + 10.f, y, colW - 20.f, T(L"全局变速", L"全域變速", L"TimeScale"), &C.timeScale, 0.25f, 5.f, L"%.2fx", 1.f);
    if (Button(g, cx + 10.f, y + 48.f, (colW - 26.f) * 0.5f, T(L"应用流速", L"應用流速", L"Apply Speed"), 30.f)) QueueAction(ACT_APPLY_TIMESCALE);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y + 48.f, (colW - 26.f) * 0.5f, T(L"暂停 / 恢复", L"暫停 / 恢復", L"Pause / Resume"), 30.f, s.timeScale < 0.05f)) QueueAction(ACT_TOGGLE_PAUSE);
    y += 86.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"开菜单自动暂停时间", L"開選單自動暫停時間", L"Auto-Pause on Menu"), &C.autoPauseMenu);
    y += 40.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"极速对话出字", L"極速對話出字", L"Instant Typewriter"), &C.instantTypewriter);
    y += 40.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"顾客瞬移进店", L"顧客瞬移進店", L"Instant Client Arrive"), &C.instantClientMove);

    Card(g, cx, cy + 356.f, colW, 186.f, T(L"日期直调", L"日期直調", L"Date Control"));
    y = cy + 392.f;
    NumericInputReset(g, cx + 10.f, y, colW - 20.f, T(L"日期 (日)", L"日期 (日)", L"Day"), &C.targetDateDay, 1.f, 30.f, 1.f);
    y += 40.f;
    NumericInputReset(g, cx + 10.f, y, colW - 20.f, T(L"月份", L"月份", L"Month"), &C.targetDateMonth, 1.f, 12.f, 1.f);
    y += 42.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"应用日期", L"應用日期", L"Set Date"), 32.f, false, false, off)) QueueAction(ACT_SET_DATE);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"推进 +1 天", L"推進 +1 天", L"Advance +1d"), 32.f, true, false, off)) QueueAction(ACT_ADVANCE_DAY);

    Card(g, rx, cy, colW, 342.f, T(L"店铺环境维护", L"店鋪環境維護", L"Shop Environment"));
    y = cy + 36.f;
    if (Button(g, rx + 10.f, y, (colW - 26.f) * 0.5f, T(L"清空垃圾", L"清空垃圾", L"Clear Trash"), 30.f, false, false, off)) QueueAction(ACT_CLEAR_TRASH);
    if (Button(g, rx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"恢复供电", L"恢復供電", L"Power On"), 30.f, false, false, off)) QueueAction(ACT_FORCE_POWER_ON);
    y += 38.f;
    if (Button(g, rx + 10.f, y, (colW - 26.f) * 0.5f, T(L"罚款/没收归零", L"罰款/沒收歸零", L"Zero Fines"), 30.f, false, false, off)) QueueAction(ACT_ZERO_FINES);
    if (Button(g, rx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"一键净化全部", L"一鍵淨化全部", L"Purify All"), 30.f, true, false, off)) QueueAction(ACT_PURIFY_ALL);
    y += 38.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"自动保持洁净", L"自動保持潔淨", L"Auto-Clean Trash"), &C.autoCleanTrash);
    y += 38.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"永久供电防断电", L"永久供電防斷電", L"Keep Power On"), &C.keepPowerOn);
    y += 38.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"防涂鸦破坏", L"防塗鴉破壞", L"No Vandalism"), &C.autoNoVandalism);
    y += 40.f;
    NumericInputReset(g, rx + 10.f, y, colW - 20.f, T(L"基础吸引力", L"基礎吸引力", L"Attractiveness"), &C.targetAttract, 0.f, 5000.f, 200.f);
    y += 38.f;
    if (Button(g, rx + 10.f, y, (colW - 26.f) * 0.5f, T(L"应用吸引力", L"應用吸引力", L"Set Attract"), 30.f, true, false, off)) QueueAction(ACT_BOOST_ATTRACT);
    if (Button(g, rx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"刷新舒适度", L"刷新舒適度", L"Amenities"), 30.f, false, false, off)) QueueAction(ACT_REFRESH_AMENITIES);

    Card(g, rx, cy + 356.f, colW, 186.f, T(L"店名与老板改名", L"店名與老闆改名", L"Rename Shop & Owner"));
    y = cy + 392.f;
    TextInputBox(g, rx + 10.f, y, colW - 96.f, T(L"输入新店名...", L"輸入新店名...", L"New store name..."), &g_renameStoreBuf, 32, 32.f);
    if (Button(g, rx + colW - 80.f, y, 70.f, T(L"改店名", L"改店名", L"Apply"), 32.f, true, false, off || g_renameStoreBuf.empty()))
        QueueAction(ACT_RENAME_STORE, 0, 0.f, sk_mono::MonoApi::WideToUtf8(g_renameStoreBuf));
    y += 42.f;
    TextInputBox(g, rx + 10.f, y, colW - 96.f, T(L"输入新老板名...", L"輸入新老闆名...", L"New owner name..."), &g_renamePlayerBuf, 32, 32.f);
    if (Button(g, rx + colW - 80.f, y, 70.f, T(L"改老板", L"改老闆", L"Apply"), 32.f, true, false, off || g_renamePlayerBuf.empty()))
        QueueAction(ACT_RENAME_PLAYER, 0, 0.f, sk_mono::MonoApi::WideToUtf8(g_renamePlayerBuf));
    y += 44.f;
    wchar_t db[96];
    swprintf(db, 96, L"%d-%02d-%02d  |  %.2fx  |  %ls", s.dateYear, s.dateMonth, s.dateDay, s.timeScale,
             s.lotteryWin.empty() ? L"-" : s.lotteryWin.c_str());
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"日期/流速/彩票", L"日期/流速/彩券", L"Date/Spd/Lotto"), db);
}

// ---- Page 2: Upgrades & Permits ----
inline void DrawEconUpg(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 330.f, T(L"核心许可与设施解锁", L"核心許可與設施解鎖", L"Permits & Facilities"));
    float y = cy + 36.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"一键解锁执照/售货机/售水机/持枪/无尽", L"一鍵解鎖執照/售貨機/售水機/持槍/無盡", L"Unlock Permit/Vending/Gun/Endless"), 34.f, true, false, off)) QueueAction(ACT_UNLOCK_PERMITS);
    y += 42.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"全部解锁暗网升级", L"全部解鎖暗網升級", L"Unlock All Upgrades"), 34.f, true, false, off)) QueueAction(ACT_UNLOCK_ALL_NET_UPG);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"全部关闭暗网升级", L"全部關閉暗網升級", L"Close All Upgrades"), 34.f, false, true, off)) QueueAction(ACT_LOCK_ALL_NET_UPG);
    y += 42.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"反应堆 +20 点", L"反應爐 +20 點", L"Reactor +20 Pts"), 32.f, false, false, off)) QueueAction(ACT_ADD_REACTOR_PTS);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"全部服务免费", L"全部服務免費", L"Free Services"), 32.f, false, false, off)) QueueAction(ACT_FREE_SERVICES);
    y += 40.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"外出/拾荒拉满", L"外出/拾荒拉滿", L"Max Outings/Scav"), 32.f, false, false, off)) QueueAction(ACT_MAX_OUTINGS_SCAV);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"配给商店补货", L"配給商店補貨", L"Restock Commissary"), 32.f, false, false, off)) QueueAction(ACT_RESTOCK_COMMISSARY);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"解锁地下交易所并刷新促销", L"解鎖地下交易所並刷新促銷", L"Unlock Underground Exchange"), 32.f, false, false, off)) QueueAction(ACT_UNLOCK_EXCHANGE);
    y += 44.f;
    SectionTitle(g, cx + 12.f, y, colW - 24.f, T(L"局内实时改写难度规则", L"局內即時改寫難度規則", L"Live Difficulty Rules"));
    TextWrap(g, L"", RectF(0, 0, 0, 0), TextC(), g_fontXS); // keep header spacing clean
    y += 28.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"切至超级轻松+", L"切至超級輕鬆+", L"Set Cozy+ Rules"), 32.f, true, false, off)) QueueAction(ACT_APPLY_EASY_DIFF);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"物业办证近零元", L"物業辦證近零元", L"Near-Free Property"), 32.f, false, false, off)) QueueAction(ACT_APPLY_FREE_DIFF);

    // Right column: scrollable NetworkUpgrade individual list
    Card(g, rx, cy, colW, 500.f, T(L"暗网升级单项开关 (滚轮)", L"暗網升級單項開關 (滾輪)", L"Network Upgrades (Wheel)"));
    if (MouseIn(rx, cy + 32.f, colW, 460.f) && g_frameWheel != 0) {
        g_netScroll -= (g_frameWheel > 0) ? 2 : -2;
        if (g_netScroll < 0) g_netScroll = 0;
    }
    int maxShow = 14;
    int total = (int)s.netUpgrades.size();
    if (g_netScroll > std::max(0, total - maxShow)) g_netScroll = std::max(0, total - maxShow);
    float ly = cy + 36.f;
    if (total == 0) {
        Text(g, T(L"进入存档后自动加载升级项...", L"進入存檔後自動載入升級項...", L"Load a save to list upgrades..."),
             RectF(rx + 14.f, ly + 10.f, colW - 28.f, 24.f), DimC(), g_fontS);
    }
    for (int i = g_netScroll; i < total && i < g_netScroll + maxShow; ++i) {
        const auto& u = s.netUpgrades[i];
        wchar_t lbl[96];
        swprintf(lbl, 96, L"%ls  %ls",
                 u.unlocked ? T(L"[已开]", L"[已開]", L"[ON]") : T(L"[未开]", L"[未開]", L"[  ]"),
                 u.title.c_str());
        Text(g, lbl, RectF(rx + 12.f, ly, colW - 92.f, 28.f), u.unlocked ? GoodC() : DimC(), g_fontXS);
        if (!u.unlocked) {
            if (Button(g, rx + colW - 76.f, ly + 2.f, 64.f, T(L"开启", L"開啟", L"Open"), 24.f, true, false, off))
                QueueAction(ACT_UNLOCK_ONE_NET_UPG, 0, 0.f, u.id);
        } else {
            if (Button(g, rx + colW - 76.f, ly + 2.f, 64.f, T(L"关闭", L"關閉", L"Close"), 24.f, false, true, off))
                QueueAction(ACT_LOCK_ONE_NET_UPG, 0, 0.f, u.id);
        }
        ly += 31.f;
    }
}

// ---- Page 3: Clients Bargain ----
inline void DrawCliBargain(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 434.f, T(L"议价与交易操控", L"議價與交易操控", L"Bargain & Trade"));
    float y = cy + 36.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"议价必成 & 永不翻脸离开", L"議價必成 & 永不翻臉離開", L"Always Win Bargain"), &C.bargainAlwaysWin, 34.f,
           T(L"置高议价加成、零耐心消耗、失败不离店", L"置高議價加成、零耐心消耗、失敗不離店", L"Max bonus, zero impatience, never leaves")); y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"顾客无限现金/预算", L"顧客無限現金/預算", L"Infinite Client Cash"), &C.infiniteClientCash);
    y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"土豪冤大头潮 (3x买/0.1x卖)", L"土豪冤大頭潮 (3x買/0.1x賣)", L"Rich Whale Mode (3x/0.1x)"), &C.richWhaleMode, 34.f,
           T(L"清空拒收黑名单并大幅提高顾客出价", L"清空拒收黑名單並大幅提高顧客出價", L"Clears blacklists + crazy price multipliers")); y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"强制收购违禁品", L"強制收購違禁品", L"Force Accept Contraband"), &C.forceAcceptContraband);
    y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"防揭穿隐藏缺陷/化学欺诈", L"防揭穿隱藏缺陷/化學欺詐", L"Block Feature/Chem Expose"), &C.blockClientExpose);
    y += 48.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"一键全买", L"一鍵全買", L"Buy All"), 34.f, true, false, off)) QueueAction(ACT_BUY_ALL_DEAL);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"一键全卖", L"一鍵全賣", L"Sell All"), 34.f, true, false, off)) QueueAction(ACT_SELL_ALL_DEAL);
    y += 42.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"预算 ×2", L"預算 ×2", L"Budget ×2"), 32.f, false, false, off || !s.hasClient)) QueueAction(ACT_DOUBLE_CLIENT_BUDGET);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"强制接受加价", L"強制接受加價", L"Accept Markup"), 32.f, false, false, off || !s.hasClient)) QueueAction(ACT_CLIENT_ACCEPT_MARKUP);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"立即将当前顾客现金拉至 999,999", L"立即將當前顧客現金拉至 999,999", L"Max Current Client Cash"), 32.f, false, false, off || !s.hasClient)) QueueAction(ACT_MAX_CLIENT_CASH);

    Card(g, rx, cy, colW, 326.f, T(L"当前顾客实时情报", L"當前顧客即時情報", L"Live Client Intel"));
    y = cy + 36.f;
    if (!s.hasClient) {
        Text(g, T(L"当前柜台暂无顾客", L"當前櫃台暫無顧客", L"No client at counter"), RectF(rx + 14.f, y + 10.f, colW - 28.f, 24.f), DimC(), g_fontS);
    } else {
        wchar_t b[96];
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"显示名", L"顯示名", L"Display"), s.cliName.c_str());
        y += 24.f;
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"真实姓名", L"真實姓名", L"Real Name"), s.cliRealName.empty() ? L"-" : s.cliRealName.c_str());
        y += 24.f;
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"派系", L"派系", L"Faction"), s.cliFaction.c_str());
        y += 24.f;
        swprintf(b, 96, L"%d / %d", s.cliCash, s.cliBudget);
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"现金/预算", L"現金/預算", L"Cash/Budget"), b);
        y += 24.f;
        static const wchar_t* kIntentsSC[17] = {
            L"未知", L"买货", L"卖货", L"买卖", L"稽查", L"对话", L"易物", L"收租",
            L"放贷", L"特殊", L"情报", L"采购单", L"收货单", L"批发", L"鉴定", L"枪匠", L"远征"
        };
        static const wchar_t* kIntentsTC[17] = {
            L"未知", L"買貨", L"賣貨", L"買賣", L"稽查", L"對話", L"易物", L"收租",
            L"放貸", L"特殊", L"情報", L"採購單", L"收貨單", L"批發", L"鑑定", L"槍匠", L"遠征"
        };
        static const wchar_t* kIntentsEN[17] = {
            L"?", L"BUY", L"SELL", L"S&B", L"INSPECT", L"TALK", L"BARTER", L"RENT",
            L"LOAN", L"SPEC", L"INTEL", L"PROC+", L"PROC-", L"WHL", L"APPR", L"GUN", L"EXP"
        };
        const wchar_t* intName = (s.cliIntent >= 0 && s.cliIntent < 17)
            ? T(kIntentsSC[s.cliIntent], kIntentsTC[s.cliIntent], kIntentsEN[s.cliIntent])
            : T(L"未知", L"未知", L"?");
        swprintf(b, 96, L"%ls  |  %ls", intName, s.cliAcceptMarkup ? T(L"接受加价", L"接受加價", L"Markup OK") : T(L"拒加价", L"拒加價", L"No Markup"));
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"来意/加价", L"來意/加價", L"Intent/Markup"), b, s.cliAcceptMarkup ? GoodC() : DimC());
        y += 24.f;
        swprintf(b, 96, T(L"%d 信用点", L"%d 信用點", L"%d Cr"), s.cliReward);
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"举报悬赏金", L"舉報懸賞金", L"Report Reward"), b, s.cliReward > 0 ? WarnC() : DimC());
        y += 24.f;
        swprintf(b, 96, T(L"%ls (%d级)", L"%ls (%d級)", L"%ls (T%d)"), s.cliAug ? T(L"伪装义体!", L"偽裝義體!", L"AUG!") : T(L"正常", L"正常", L"Clean"), s.cliAugTier);
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"义体检测", L"義體檢測", L"Aug Radar"), b, s.cliAug ? BadC() : GoodC());
        y += 24.f;
        swprintf(b, 96, L"%ls / %ls", (s.cliWanted || s.cliStealthWanted) ? T(L"通缉!", L"通緝!", L"WANTED") : L"-",
                 s.cliSecurity ? T(L"治安人员", L"治安人員", L"SEC") : L"-");
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"通缉/卧底", L"通緝/臥底", L"Wanted/Sec"), b, (s.cliWanted || s.cliStealthWanted) ? WarnC() : DimC());
    }
}

// ---- Page 4: Clients Radar & Law ----
inline void DrawCliRadar(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 310.f, T(L"队列与执法操控", L"佇列與執法操控", L"Queue & Outlaw Mode"));
    float y = cy + 36.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"唤下一位顾客", L"喚下一位顧客", L"Call Next Client"), 34.f, true, false, off)) QueueAction(ACT_NEXT_CLIENT);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"无条件请走", L"無條件請走", L"Force Dismiss"), 34.f, false, false, off)) QueueAction(ACT_DISMISS_CLIENT);
    y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"屏蔽顾客举报与证据累积", L"屏蔽顧客舉報與證據累積", L"Block Reports & Evidence"), &C.blockClientReport);
    y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"霰弹枪法外狂徒 (全员可开枪)", L"霰彈槍法外狂徒 (全員可開槍)", L"Outlaw Mode (All Shootable)"), &C.shotgunOutlawMode);
    y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"开枪必算活捉领赏金", L"開槍必算活捉領賞金", L"Shot Counts as Capture"), &C.shotCountsCapture);
    y += 46.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"标记当前顾客义体已扫描", L"標記當前顧客義體已掃描", L"Mark Aug Scanned"), 32.f, false, false, off || !s.hasClient)) QueueAction(ACT_MARK_AUG_SCANNED);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"打开顾客字典 / 唤客换皮窗", L"打開顧客字典 / 喚客換皮窗", L"Open Customer Dict Viewer"), 32.f, true, false, off)) QueueAction(ACT_OPEN_CUSTOMER_DICT);

    Card(g, rx, cy, colW, 200.f, T(L"队列统计", L"佇列統計", L"Queue Status"));
    wchar_t b[96];
    swprintf(b, 96, L"%d", s.queueCount); KvLine(g, rx + 14.f, cy + 40.f, colW - 28.f, T(L"排队顾客数", L"排隊顧客數", L"Queued Clients"), b);
    swprintf(b, 96, T(L"%d 天", L"%d 天", L"%d d"), s.inspectDays); KvLine(g, rx + 14.f, cy + 66.f, colW - 28.f, T(L"距下次搜查", L"距下次搜查", L"Next Inspection"), b);
    KvLine(g, rx + 14.f, cy + 92.f, colW - 28.f, T(L"持枪权限", L"持槍權限", L"Shooting"), s.shootOn ? T(L"已解锁", L"已解鎖", L"Unlocked") : T(L"未解锁", L"未解鎖", L"Locked"), s.shootOn ? GoodC() : DimC());
}

// ---- Page: Summon VIP / Wanted / Shortage / Surplus ----
inline void DrawCliSummon(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;
    float bw = (colW - 26.f) * 0.5f;

    Card(g, cx, cy, colW, 250.f, T(L"彩蛋传奇贵宾插队上门", L"彩蛋傳奇貴賓插隊上門", L"Summon Legend / VIP"));
    float y = cy + 36.f;
    auto pair = [&](float x, const wchar_t* l1, const char* s1, const wchar_t* l2, const char* s2, bool acc = false) {
        if (Button(g, x + 10.f, y, bw, l1, 32.f, acc, false, off)) QueueAction(ACT_SUMMON_CLIENT, 0, 0.f, s1);
        if (Button(g, x + 16.f + bw, y, bw, l2, 32.f, acc, false, off)) QueueAction(ACT_SUMMON_CLIENT, 0, 0.f, s2);
        y += 40.f;
    };
    pair(cx, T(L"开箱狂魔 (CSGO)", L"開箱狂魔 (CSGO)", L"Case Enjoyer"), "StoreClientUniqueList:CreateCaseEnjoyer",
             T(L"乔治奥幸运特卖", L"喬治奧幸運特賣", L"Georgio Luck"), "StoreClientUniqueList:CreateGeorgioLuckSale", true);
    pair(cx, T(L"土豪美食游客", L"土豪美食遊客", L"Foodie Tourist"), "StoreClientUniqueList:CreateFoodieTourist",
             T(L"革命军军需官", L"革命軍軍需官", L"Rev Quarterm."), "StoreClientListRev:CreateRevQuartermaster");
    pair(cx, T(L"上层枪械豪客", L"上層槍械豪客", L"UL Gun Buyer"), "StoreClientListGun:CreateULBuyer",
             T(L"雇佣兵枪械单", L"僱傭兵槍械單", L"Merc Gun Buyer"), "StoreClientListGun:CreateMercGunBuyer");

    Card(g, cx, cy + 264.f, colW, 220.f, T(L"5 大赏金通缉犯 (送赏金)", L"5 大賞金通緝犯 (送賞金)", L"Summon Wanted Bounties"));
    y = cy + 300.f;
    pair(cx, T(L"通缉犯 #1", L"通緝犯 #1", L"Wanted #1"), "StoreClientListWanted:CreateWanted1",
             T(L"通缉犯 #2", L"通緝犯 #2", L"Wanted #2"), "StoreClientListWanted:CreateWanted2", true);
    pair(cx, T(L"通缉犯 #3", L"通緝犯 #3", L"Wanted #3"), "StoreClientListWanted:CreateWanted3",
             T(L"通缉犯 #4", L"通緝犯 #4", L"Wanted #4"), "StoreClientListWanted:CreateWanted4");
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"通缉犯 #5 (高额赏金)", L"通緝犯 #5 (高額賞金)", L"Wanted #5 (High Bounty)"), 32.f, false, true, off)) {
        QueueAction(ACT_SUMMON_CLIENT, 0, 0.f, "StoreClientListWanted:CreateWanted5");
    }

    Card(g, rx, cy, colW, 236.f, T(L"5 大紧缺扫货土豪", L"5 大緊缺掃貨土豪", L"Summon Shortage Buyers"));
    y = cy + 36.f;
    pair(rx, T(L"武器护甲扫货", L"武器護甲掃貨", L"Weapon Buyer"), "StoreClientListShortage:CreateWeaponArmorShortageClient",
             T(L"医疗物资扫货", L"醫療物資掃貨", L"Medical Buyer"), "StoreClientListShortage:CreateMedicalShortageClient", true);
    pair(rx, T(L"致幻违禁扫货", L"致幻違禁掃貨", L"Substan. Buyer"), "StoreClientListShortage:CreateSubstanceShortageClient",
             T(L"食品饮水扫货", L"食品飲水掃貨", L"Food Buyer"), "StoreClientListShortage:CreateFoodShortageClient");
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"材料零件扫货土豪", L"材料零件掃貨土豪", L"Material Shortage Buyer"), 32.f, false, false, off)) {
        QueueAction(ACT_SUMMON_CLIENT, 0, 0.f, "StoreClientListShortage:CreateMaterialShortageClient");
    }

    Card(g, rx, cy + 250.f, colW, 234.f, T(L"5 大清仓白菜供应商", L"5 大清倉白菜供應商", L"Summon Surplus Sellers"));
    y = cy + 286.f;
    pair(rx, T(L"低价武器甩卖", L"低價武器甩賣", L"Weapon Seller"), "StoreClientListSurplus:CreateWeaponArmorSurplusClient",
             T(L"低价医疗甩卖", L"低價醫療甩賣", L"Medical Seller"), "StoreClientListSurplus:CreateMedicalSurplusClient");
    pair(rx, T(L"低价违禁甩卖", L"低價違禁甩賣", L"Substan. Seller"), "StoreClientListSurplus:CreateSubstanceSurplusClient",
             T(L"低价食品甩卖", L"低價食品甩賣", L"Food Seller"), "StoreClientListSurplus:CreateFoodSurplusClient");
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"低价材料零件供应商", L"低價材料零件供應商", L"Material Surplus Seller"), 32.f, false, false, off)) {
        QueueAction(ACT_SUMMON_CLIENT, 0, 0.f, "StoreClientListSurplus:CreateMaterialSurplusClient");
    }

    Card(g, cx, cy + 498.f, cw, 82.f, T(L"上层富裕客流操控", L"上層富裕客流操控", L"Wealthy Traffic Control"));
    if (Button(g, cx + 10.f, cy + 534.f, colW - 20.f, T(L"一键随机召来上层富裕土豪", L"一鍵隨機召來上層富裕土豪", L"Summon Random Wealthy UL Client"), 34.f, true, false, off)) {
        QueueAction(ACT_SUMMON_WEALTHY_UL);
    }
    Toggle(g, rx + 10.f, cy + 534.f, colW - 20.f, T(L"强制吸引富裕阶层客流 (锁吸引力≥700)", L"強制吸引富裕階層客流 (鎖吸引力≥700)", L"Lock Wealthy Traffic (Attract>=700)"), &C.lockWealthyTraffic, 34.f);
}

// ---- Page 5: Store Batch Items ----
inline void DrawItemBatch(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 426.f, T(L"全店物品批量净化", L"全店物品批量淨化", L"Batch Purify & Appraise"));
    float y = cy + 36.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"★ 一键极品满修并洗白全店 (全品类)", L"★ 一鍵極品滿修並洗白全店 (全品類)", L"★ Best-Quality Repair & Launder All"), 36.f, true, false, off)) QueueAction(ACT_REPAIR_LAUNDER_ALL);
    y += 44.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"一键全店深度鉴定 (显露隐藏词条)", L"一鍵全店深度鑑定 (顯露隱藏詞條)", L"Appraise All Items"), 32.f, false, false, off)) QueueAction(ACT_APPRAISE_ALL);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"一键全店洗白赃物 (热度归零)", L"一鍵全店洗白贓物 (熱度歸零)", L"Launder All Stolen Items"), 32.f, false, false, off)) QueueAction(ACT_LAUNDER_ALL);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"移除全店违禁/限制品标签", L"移除全店違禁/限制品標籤", L"Strip Contraband/Restricted"), 32.f, false, false, off)) QueueAction(ACT_STRIP_CONTRABAND_ALL);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"全店假烟/邮票/针剂洗为正品", L"全店假菸/郵票/針劑洗為正品", L"Set All Inspectables Genuine"), 32.f, false, false, off)) QueueAction(ACT_GENUINE_ALL);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"全店满耐久 & 工具/耗材满次数", L"全店滿耐久 & 工具/耗材滿次數", L"Max Durability & Uses All"), 32.f, false, false, off)) QueueAction(ACT_MAX_DURABILITY_ALL);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"全店可陈化物品瞬间 +10 天", L"全店可陳化物品瞬間 +10 天", L"Instant Age All (+10d)"), 32.f, false, false, off)) QueueAction(ACT_AGE_ALL);
    y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"全自动管家 (定时鉴定+洗白)", L"全自動管家 (定時鑑定+洗白)", L"Auto Appraise & Launder"), &C.autoAppraiseLaunder);
    y += 38.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"有限使用次数道具自动补满", L"有限使用次數道具自動補滿", L"Auto-Refill Limited Uses"), &C.autoRefillUseCount);

    Card(g, rx, cy, colW, 426.f, T(L"博彩 / 估值 / 背包黑魔法", L"博彩 / 估值 / 背包黑魔法", L"Lottery, Value & Bag"));
    y = cy + 36.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"全店刮刮乐改为三连超级大奖", L"全店刮刮樂改為三連超級大獎", L"All Scratchers -> Jackpot"), 34.f, true, false, off)) QueueAction(ACT_JACKPOT_SCRATCHERS_ALL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"全店彩票改写为当期头奖号", L"全店彩券改寫為當期頭獎號", L"All Lottery -> Winning #"), 34.f, true, false, off)) QueueAction(ACT_WIN_LOTTERY_ALL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"主背包自动网格整理", L"主背包自動網格整理", L"Auto-Sort Inventory"), 32.f, false, false, off)) QueueAction(ACT_SORT_INV);
    y += 40.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"解锁全店加密/上锁容器", L"解鎖全店加密/上鎖容器", L"Unlock All Containers"), 32.f, false, false, off)) QueueAction(ACT_UNLOCK_CONTAINERS);
    y += 40.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"主背包网格扩容至 24×14", L"主背包網格擴容至 24×14", L"Expand Main Bag (24×14)"), 32.f, false, true, off)) QueueAction(ACT_EXPAND_MAIN_INV);
    y += 46.f;
    SectionTitle(g, rx + 12.f, y, colW - 24.f, T(L"按底价无膨胀重估库存价值", L"按底價無膨脹重估庫存價值", L"Revalue From Base Price"));
    y += 28.f;
    float vw = (colW - 38.f) / 4.f;
    if (Button(g, rx + 10.f, y, vw, L"×2", 32.f, false, false, off)) QueueAction(ACT_REVALUE_STORE_ITEMS, 2);
    if (Button(g, rx + 16.f + vw, y, vw, L"×5", 32.f, false, false, off)) QueueAction(ACT_REVALUE_STORE_ITEMS, 5);
    if (Button(g, rx + 22.f + vw * 2.f, y, vw, L"×10", 32.f, true, false, off)) QueueAction(ACT_REVALUE_STORE_ITEMS, 10);
    if (Button(g, rx + 28.f + vw * 3.f, y, vw, T(L"恢复×1", L"恢復×1", L"Base ×1"), 32.f, false, false, off)) QueueAction(ACT_REVALUE_STORE_ITEMS, 1);
    y += 46.f;
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"当期彩票中奖号", L"當期彩券頭獎號", L"Winning Lotto"), s.lotteryWin.empty() ? L"-" : s.lotteryWin.c_str());

    Card(g, cx, cy + 440.f, cw, 118.f, T(L"一键实用开局/产线套装包 (遵循刷物落点与品质设置)", L"一鍵實用開局/產線套裝包", L"One-Click Starter & Utility Kits"));
    float kw = (cw - 38.f) / 4.f, ky = cy + 480.f;
    if (Button(g, cx + 10.f, ky, kw, T(L"全套鉴定工具包 (5件)", L"全套鑑定工具包 (5件)", L"Appraisal Kit (5)"), 36.f, true, false, off)) QueueAction(ACT_KIT_APPRAISAL);
    if (Button(g, cx + 16.f + kw, ky, kw, T(L"全自动养鼠产线 (6件)", L"全自動養鼠產線 (6件)", L"Rat Ranch Kit (6)"), 36.f, true, false, off)) QueueAction(ACT_KIT_RAT_RANCH);
    if (Button(g, cx + 22.f + kw * 2.f, ky, kw, T(L"10 台机器成就包", L"10 台機器成就包", L"10 Machines Kit"), 36.f, false, false, off)) QueueAction(ACT_KIT_MACHINES);
    if (Button(g, cx + 28.f + kw * 3.f, ky, kw, T(L"10 张食品券补给包", L"10 張食品券補給包", L"10 Food Stamps"), 36.f, false, false, off)) QueueAction(ACT_KIT_FOOD_STAMPS);
    Text(g, T(L"提示：套装包自动套用当前品质(默认最佳满电/满份数/满纯水)并优先放入前柜台→后桌面→背包。",
              L"提示：套裝包自動套用當前品質並優先放入前櫃台→後桌面→背包。",
              L"Tip: Kits apply chosen quality and auto-fill Front -> Back -> Bag."),
         RectF(cx + 14.f, ky + 42.f, cw - 28.f, 22.f), DimC(), g_fontXS);
}

// ---- Page 6: Live Single-Item Editor ----
inline void DrawItemEdit(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame || !s.tracked.valid;

    Card(g, cx, cy, colW, 514.f, T(L"实时追踪单件物品", L"即時追蹤單件物品", L"Live Tracked Item"));
    float y = cy + 36.f;
    if (Button(g, cx + 10.f, y, colW - 20.f,
               s.tracked.pinned ? T(L"取消锁定 (已固定对象)", L"取消鎖定 (已固定物件)", L"Unpin Item (GC Pinned)")
                                : T(L"锁定当前悬停/选中物品", L"鎖定當前懸停/選中物品", L"Pin Hovered/Selected Item"),
               32.f, s.tracked.pinned, false, !s.inGame)) QueueAction(ACT_PIN_TOGGLE);
    y += 40.f;
    if (!s.tracked.valid) {
        TextWrap(g, T(L"请将鼠标悬停或单击选中任意物品，\n面板将自动实时锁定并显示属性。",
                      L"請將滑鼠懸停或單擊選中任意物品，\n面板將自動即時鎖定並顯示屬性。",
                      L"Hover or select any item in-game\nto inspect and edit it live."),
                 RectF(cx + 14.f, y + 6.f, colW - 28.f, 54.f), DimC(), g_fontS);
        y += 66.f;
    } else {
        wchar_t b[96];
        KvLine(g, cx + 14.f, y, colW - 28.f, T(L"名称", L"名稱", L"Name"), s.tracked.name.c_str());
        y += 22.f;
        KvLine(g, cx + 14.f, y, colW - 28.f, T(L"物品编号", L"物品編號", L"ID"), sk_mono::MonoApi::Utf8ToWide(s.tracked.id).c_str(), DimC());
        y += 22.f;
        swprintf(b, 96, L"%lld / %lld / %lld", (long long)s.tracked.baseVal, (long long)s.tracked.curVal, (long long)s.tracked.trueVal);
        KvLine(g, cx + 14.f, y, colW - 28.f, T(L"底价/现价/真价", L"底價/現價/真價", L"Base/Cur/True"), b);
        y += 22.f;
        swprintf(b, 96, L"%d  |  %ls  |  %d/%d", s.tracked.count,
                 s.tracked.isStolen ? T(L"赃物!", L"贓物!", L"STOLEN") : T(L"清白", L"清白", L"Clean"),
                 s.tracked.featTotal - s.tracked.featHidden, s.tracked.featTotal);
        KvLine(g, cx + 14.f, y, colW - 28.f, T(L"数量/赃物/词条", L"數量/贓物/詞條", L"Cnt/Stolen/Feat"), b, s.tracked.isStolen ? BadC() : GoodC());
        y += 30.f;
    }

    NumericInputReset(g, cx + 10.f, y, colW - 20.f, T(L"设定单价", L"設定單價", L"Set Value"), &C.itemEditValue, 0.f, 99999999.f, 1000.f);
    y += 38.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"应用价格", L"應用價格", L"Apply Value"), 30.f, true, false, off)) QueueAction(ACT_ITEM_SET_VALUE);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"应用数量", L"應用數量", L"Apply Count"), 30.f, false, false, off)) QueueAction(ACT_ITEM_SET_COUNT);
    y += 38.f;
    NumericInputReset(g, cx + 10.f, y, colW - 20.f, T(L"设定堆叠数", L"設定堆疊數", L"Set Count"), &C.itemEditCount, 1.f, 9999.f, 1.f);
    y += 40.f;
    TextInputBox(g, cx + 10.f, y, colW - 92.f, T(L"物品新名称...", L"物品新名稱...", L"Rename item..."), &g_renameItemBuf, 40, 30.f);
    if (Button(g, cx + colW - 76.f, y, 66.f, T(L"改名", L"改名", L"Rename"), 30.f, false, false, off || g_renameItemBuf.empty()))
        QueueAction(ACT_ITEM_RENAME, 0, 0.f, sk_mono::MonoApi::WideToUtf8(g_renameItemBuf));
    y += 40.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"缩成 1×1 格!", L"縮成 1×1 格!", L"Shrink 1x1!"), 32.f, true, false, off)) QueueAction(ACT_ITEM_SHRINK_1X1);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"原地复制", L"原地複製", L"Clone Item"), 32.f, true, false, off)) QueueAction(ACT_ITEM_CLONE);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"★ 一键极品满配 (全品类自动识别)", L"★ 一鍵極品滿配 (全品類自動識別)", L"★ Apply Best Quality (Auto)"), 34.f, true, false, off)) QueueAction(ACT_ITEM_BEST_QUALITY);

    Card(g, rx, cy, colW, 470.f, T(L"单件专项词条与强化", L"單件專項詞條與強化", L"Item Actions"));
    y = cy + 36.f;
    float bw = (colW - 26.f) * 0.5f;
    auto pair = [&](const wchar_t* l1, ActionId a1, const wchar_t* l2, ActionId a2, bool acc = false) {
        if (Button(g, rx + 10.f, y, bw, l1, 32.f, acc, false, off)) QueueAction(a1);
        if (Button(g, rx + 16.f + bw, y, bw, l2, 32.f, acc, false, off)) QueueAction(a2);
        y += 40.f;
    };
    pair(T(L"深度鉴定", L"深度鑑定", L"Appraise"), ACT_ITEM_APPRAISE, T(L"洗白赃物", L"洗白贓物", L"Launder"), ACT_ITEM_LAUNDER, true);
    pair(T(L"去违禁/限制", L"去違禁/限制", L"Strip Tags"), ACT_ITEM_STRIP_TAGS, T(L"洗为正品", L"洗為正品", L"Set Genuine"), ACT_ITEM_GENUINE);
    pair(T(L"满耐久/次数", L"滿耐久/次數", L"Max Dur/Use"), ACT_ITEM_MAX_DUR, T(L"100% 纯水", L"100% 純水", L"Pure Water"), ACT_ITEM_PURE_WATER);
    pair(T(L"实验室级化学", L"實驗室級化學", L"Lab-Pure Chem"), ACT_ITEM_LAB_CHEM, T(L"完美金属锭", L"完美金屬錠", L"Perfect Ingot"), ACT_ITEM_PERFECT_INGOT);
    pair(T(L"种子去热值", L"種子去熱值", L"Clear Seed Heat"), ACT_ITEM_CLEAR_SEED_HEAT, T(L"DNA盘 +50次", L"DNA盤 +50次", L"DNA Disk +50"), ACT_ITEM_MAX_DNA_DISK);
    pair(T(L"酿酒满评分", L"釀酒滿評分", L"Max Wine"), ACT_ITEM_MAX_WINE, T(L"黑客卡充能", L"駭客卡充能", L"Charge Keycard"), ACT_ITEM_CHARGE_KEYCARD);
    pair(T(L"刮刮乐大奖", L"刮刮樂大獎", L"Scratcher Win"), ACT_ITEM_JACKPOT_SCRATCHER, T(L"彩票头奖号", L"彩券頭獎號", L"Lotto Winner"), ACT_ITEM_WIN_LOTTERY);
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"模块芯片属性 ×3 增强", L"模組晶片屬性 ×3 增強", L"Boost Module Chip ×3"), 32.f, true, false, off)) QueueAction(ACT_ITEM_BOOST_MODULE);
    y += 44.f;
    SectionTitle(g, rx + 12.f, y, colW - 24.f, T(L"放大镜真伪 X 光透视", L"放大鏡真偽 X 光透視", L"Magnifier X-Ray"));
    y += 28.f;
    if (!s.inspectValid) {
        Text(g, T(L"打开放大镜检验香烟/邮票/针剂时自动显示破绽", L"打開放大鏡檢驗時自動顯示破綻", L"Open magnifier to X-ray clues"),
             RectF(rx + 14.f, y, colW - 28.f, 22.f), DimC(), g_fontXS);
    } else {
        KvLine(g, rx + 14.f, y, colW - 28.f, s.inspectName.c_str(), s.inspectVerdict.c_str(),
               s.inspectClues == L"-" ? GoodC() : BadC());
        y += 22.f;
        Text(g, s.inspectClues.c_str(), RectF(rx + 14.f, y, colW - 28.f, 20.f), WarnC(), g_fontXS);
        y += 24.f;
        if (Button(g, rx + 10.f, y, colW - 20.f, T(L"一键直接判定拆穿假货成功!", L"一鍵直接判定拆穿假貨成功!", L"Instant Confront Win"), 28.f, true, false, !s.inGame)) {
            QueueAction(ACT_INSPECT_CONFRONT_WIN);
        }
    }
}

// ---- Page 7: Item Spawner ----
inline void DrawItemSpawn(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    std::vector<CatalogItem> snap;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        snap = g_catalog;
    }

    // Build ranked filtered indices (supports Chinese, English ID, Pinyin, initials & multi-token AND)
    static std::wstring s_lastSpawnQ;
    if (s_lastSpawnQ != g_searchBuf) {
        s_lastSpawnQ = g_searchBuf;
        g_spawnScroll = 0;
    }
    struct SpawnHit { int idx; int score; };
    std::vector<SpawnHit> scored;
    scored.reserve(snap.size());
    bool hasQuery = !g_searchBuf.empty();
    for (int i = 0; i < (int)snap.size(); ++i) {
        const auto& it = snap[i];
        if (!C.spawnShowInternal && it.isInternal) continue;
        if (C.spawnCategory != 0 && it.catIdx != C.spawnCategory) continue;
        if (hasQuery) {
            int sc = ScoreCatalogMatch(g_searchBuf, it.displayName, it.label,
                                       it.pyFull, it.pyInit, it.pySpaced,
                                       it.pyAltFull, it.pyAltInit);
            if (sc <= 0) continue;
            scored.push_back({ i, sc });
        } else {
            scored.push_back({ i, 1 });
        }
    }
    if (hasQuery) {
        std::stable_sort(scored.begin(), scored.end(), [](const SpawnHit& a, const SpawnHit& b) {
            return a.score > b.score;
        });
    }
    std::vector<int> filt;
    filt.reserve(scored.size());
    for (const auto& h : scored) filt.push_back(h.idx);

    wchar_t catHdr[96];
    if (s.catalogTotal > 0 && s.catalogLocalized < s.catalogTotal) {
        swprintf(catHdr, 96, T(L"全图鉴物品 (汉化 %d/%d)", L"全圖鑑物品 (漢化 %d/%d)", L"Catalog (Sync %d/%d)"), s.catalogLocalized, s.catalogTotal);
    } else if (s.catalogTotal > 0) {
        swprintf(catHdr, 96, T(L"全图鉴物品列表 (%d)", L"全圖鑑物品列表 (%d)", L"Item Catalog (%d)"), s.catalogTotal);
    } else {
        swprintf(catHdr, 96, T(L"全图鉴物品列表 (滚轮)", L"全圖鑑物品列表 (滾輪)", L"Item Catalog (Wheel)"));
    }
    Card(g, cx, cy, colW, 500.f, catHdr);
    float y = cy + 34.f;
    TextInputBox(g, cx + 10.f, y, colW - 116.f,
                 T(L"搜索拼音 / 首字母 / 英文编号...", L"搜尋拼音 / 首字母 / 英文編號...", L"Search Pinyin / Initials / ID..."),
                 &g_searchBuf, 40, 30.f);
    if (Button(g, cx + colW - 102.f, y, 26.f, L"×", 30.f, false, false, g_searchBuf.empty())) {
        g_searchBuf.clear();
        g_spawnScroll = 0;
    }
    if (Button(g, cx + colW - 72.f, y, 62.f, T(L"刷新", L"刷新", L"Load"), 30.f, false, false, off)) QueueAction(ACT_REFRESH_CATALOG);
    y += 36.f;

    static const wchar_t* kCatsSC[7] = { L"全部", L"枪械", L"医疗", L"食水", L"农牧", L"工具", L"杂项" };
    static const wchar_t* kCatsTC[7] = { L"全部", L"槍械", L"醫療", L"食水", L"農牧", L"工具", L"雜項" };
    static const wchar_t* kCatsEN[7] = { L"ALL",  L"GUN",  L"MED",  L"FOOD", L"BIO",  L"TOOL", L"MISC" };
    float chipW = (colW - 20.f - 6.f * 3.f) / 7.f;
    for (int i = 0; i < 7; ++i) {
        if (Button(g, cx + 10.f + i * (chipW + 3.f), y, chipW, T(kCatsSC[i], kCatsTC[i], kCatsEN[i]), 24.f, C.spawnCategory == i)) {
            C.spawnCategory = i; g_spawnScroll = 0;
        }
    }
    y += 30.f;

    if (MouseIn(cx, y, colW, 388.f) && g_frameWheel != 0) {
        g_spawnScroll -= (g_frameWheel > 0) ? 3 : -3;
        if (g_spawnScroll < 0) g_spawnScroll = 0;
    }
    int maxShow = 12;
    if (g_spawnScroll > std::max(0, (int)filt.size() - maxShow)) g_spawnScroll = std::max(0, (int)filt.size() - maxShow);
    if (filt.empty()) {
        TextWrap(g, snap.empty() ? T(L"进入存档后点击「刷新」加载图鉴\n也可使用「调试->原生刷物器」", L"進入存檔後點擊「刷新」載入圖鑑", L"Load a save and click Load\nor open Native Spawner in Dev tab")
                                 : T(L"没有匹配的物品", L"沒有匹配的物品", L"No matching items"),
                 RectF(cx + 14.f, y + 14.f, colW - 28.f, 60.f), DimC(), g_fontS);
    } else {
        for (int i = g_spawnScroll; i < (int)filt.size() && i < g_spawnScroll + maxShow; ++i) {
            int realIdx = filt[i];
            const auto& it = snap[realIdx];
            std::wstring primary = (!it.displayName.empty()) ? it.displayName : it.label;
            wchar_t rowBuf[160];
            if (it.baseValue > 0) {
                swprintf(rowBuf, 160, T(L"%ls%ls  ·  %lld点", L"%ls%ls  ·  %lld點", L"%ls%ls  ·  %lldCr"),
                         it.isInternal ? T(L"[内部] ", L"[內部] ", L"[INT] ") : L"",
                         primary.c_str(), (long long)it.baseValue);
            } else {
                swprintf(rowBuf, 160, L"%ls%ls", it.isInternal ? T(L"[内部] ", L"[內部] ", L"[INT] ") : L"", primary.c_str());
            }
            if (SelectButton(g, cx + 10.f, y, colW - 20.f, rowBuf, g_spawnSelIdx == realIdx, 28.f)) {
                g_spawnSelIdx = realIdx;
            }
            y += 31.f;
        }
    }

    Card(g, rx, cy, colW, 408.f, T(L"生成预览与选项", L"生成預覽與選項", L"Spawn Preview"));
    y = cy + 36.f;
    bool hasSel = (g_spawnSelIdx >= 0 && g_spawnSelIdx < (int)snap.size());
    if (hasSel) {
        const auto& sel = snap[g_spawnSelIdx];
        std::wstring selName = !sel.displayName.empty() ? sel.displayName : sel.label;
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"选中物品", L"選中物品", L"Selected"), selName.c_str());
        y += 22.f;
        wchar_t infoBuf[128];
        if (sel.baseValue > 0 || sel.cells > 0) {
            swprintf(infoBuf, 128, T(L"%ls | %lld点 · %d格", L"%ls | %lld點 · %d格", L"%ls | %lldCr · %d cells"), sel.label.c_str(), (long long)sel.baseValue, sel.cells);
        } else {
            swprintf(infoBuf, 128, L"%ls", sel.label.c_str());
        }
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"编号 / 参考价", L"編號 / 參考價", L"ID / Price"), infoBuf, DimC());
        y += 22.f;
        KvLine(g, rx + 14.f, y, colW - 28.f, T(L"类型标记", L"類型標記", L"Tag"),
               sel.isInternal ? T(L"剧情/内部(慎刷)", L"劇情/內部(慎刷)", L"Story/Internal") : T(L"常规物品", L"常規物品", L"Standard"),
               sel.isInternal ? WarnC() : GoodC()); y += 24.f;
    } else {
        Text(g, T(L"请先在左侧点选一件物品", L"請先在左側點選一件物品", L"Select an item from left list"),
             RectF(rx + 14.f, y + 6.f, colW - 28.f, 24.f), DimC(), g_fontS);
        y += 68.f;
    }
    NumericInputReset(g, rx + 10.f, y, colW - 20.f, T(L"生成数量", L"生成數量", L"Quantity"), &C.spawnQty, 1.f, 99.f, 1.f);
    y += 38.f;
    // Placement selector
    {
        float pw = (colW - 38.f) / 4.f;
        static const wchar_t* kTgtSC[4] = { L"自动落点", L"前柜台", L"后桌面", L"主背包" };
        static const wchar_t* kTgtTC[4] = { L"自動落點", L"前櫃台", L"後桌面", L"主背包" };
        static const wchar_t* kTgtEN[4] = { L"Auto",     L"Front",  L"Back",   L"Bag" };
        for (int i = 0; i < 4; ++i) {
            if (Button(g, rx + 10.f + i * (pw + 6.f), y, pw, T(kTgtSC[i], kTgtTC[i], kTgtEN[i]), 26.f, C.spawnTarget == i)) C.spawnTarget = i;
        }
    }
    y += 31.f;
    // Quality selector
    {
        float qw = (colW - 32.f) / 3.f;
        static const wchar_t* kQSC[3] = { L"最佳品质", L"优良品质", L"游戏默认" };
        static const wchar_t* kQTC[3] = { L"最佳品質", L"優良品質", L"遊戲預設" };
        static const wchar_t* kQEN[3] = { L"Best Q",   L"High Q",   L"Default" };
        for (int i = 0; i < 3; ++i) {
            if (Button(g, rx + 10.f + i * (qw + 6.f), y, qw, T(kQSC[i], kQTC[i], kQEN[i]), 26.f, C.spawnQuality == i)) C.spawnQuality = i;
        }
    }
    y += 32.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"生成后自动鉴定", L"生成後自動鑑定", L"Auto-Appraise"), &C.spawnAutoAppraise);
    y += 34.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"生成后自动洗白", L"生成後自動洗白", L"Auto-Launder"), &C.spawnAutoLaunder);
    y += 34.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"显示剧情/内部测试物品", L"顯示劇情/內部測試物品", L"Show Internal/Story"), &C.spawnShowInternal);
    y += 39.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"确认生成并按落点放入", L"確認生成並按落點放入", L"Spawn & Place"), 36.f, true, false, off || !hasSel)) {
        QueueAction(ACT_SPAWN_ITEM, (int)C.spawnQty, 0.f, snap[g_spawnSelIdx].id);
    }

    Card(g, rx, cy + 422.f, colW, 136.f, T(L"彩蛋超级大礼包", L"彩蛋超級大禮包", L"Fun Gift Packs"));
    float gy = cy + 458.f;
    if (Button(g, rx + 10.f, gy, colW - 20.f, T(L"博彩暴富三件套 (硬币+幸运药水+开奖)", L"博彩暴富三件套 (硬幣+幸運藥水+開獎)", L"Gambler's Pack (Coin+Luck)"), 34.f, true, false, off)) {
        QueueAction(ACT_GIFT_GAMBLING_PACK);
    }
    gy += 42.f;
    if (Button(g, rx + 10.f, gy, colW - 20.f, T(L"抽取绝版满品未拥有磁带盲盒", L"抽取絕版滿品未擁有磁帶盲盒", L"Grant Unowned Pristine Cassette"), 34.f, false, false, off)) {
        QueueAction(ACT_GIFT_CASSETTE);
    }
}

// ---- Page 8: Security & Events ----
inline void DrawSecOps(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 330.f, T(L"治安搜查与排爆", L"治安搜查與排爆", L"Security & Inspection"));
    float y = cy + 36.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"一键清空犯罪记录 & 全部证据", L"一鍵清空犯罪記錄 & 全部證據", L"Clear Crime & Evidence"), 34.f, true, false, off)) QueueAction(ACT_CLEAR_CRIME);
    y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"永久免搜查 (锁999天/消警报)", L"永久免搜查 (鎖999天/消警報)", L"Permanent No Inspection"), &C.noInspection);
    y += 42.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"清除错标欺诈", L"清除錯標欺詐", L"Clear Mislabels"), 32.f, false, false, off)) QueueAction(ACT_CLEAR_MISLABELS);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"一键拆除炸弹", L"一鍵拆除炸彈", L"Disarm Bombs"), 32.f, false, true, off)) QueueAction(ACT_DISARM_BOMBS);
    y += 42.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"清除负面/停电", L"清除負面/停電", L"Clear Events"), 32.f, false, false, off)) QueueAction(ACT_CLEAR_EVENTS);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"触发新市场事件", L"觸發新市場事件", L"New Market Event"), 32.f, false, false, off)) QueueAction(ACT_TRIGGER_SHORTAGE);
    y += 46.f;
    wchar_t b[96];
    swprintf(b, 96, T(L"%d  |  %d级", L"%d  |  %d級", L"%d  |  Lv.%d"), s.crimeTotal, s.evidenceLvl);
    KvLine(g, cx + 14.f, y, colW - 28.f, T(L"犯罪总额/证据等级", L"犯罪總額/證據等級", L"Crime / Evidence"), b, s.crimeTotal > 0 ? WarnC() : GoodC());
    y += 24.f;
    swprintf(b, 96, T(L"%d天  |  %ls", L"%d天  |  %ls", L"%d d  |  %ls"), s.inspectDays, s.alarmActive ? T(L"警报中!", L"警報中!", L"ALARM") : T(L"安全", L"安全", L"Safe"));
    KvLine(g, cx + 14.f, y, colW - 28.f, T(L"搜查倒计时/警报", L"搜查倒數/警報", L"Inspect / Alarm"), b);

    Card(g, rx, cy, colW, 470.f, T(L"太空站大事件激活台", L"太空站大事件啟動台", L"Station Event Console"));
    y = cy + 36.f;
    float bw2 = (colW - 26.f) * 0.5f;
    auto evPair = [&](const wchar_t* l1, const char* e1, const wchar_t* l2, const char* e2, bool acc = false) {
        if (Button(g, rx + 10.f, y, bw2, l1, 30.f, acc, false, off)) QueueAction(ACT_TRIGGER_STATION_EVENT, 0, 0.f, e1);
        if (Button(g, rx + 16.f + bw2, y, bw2, l2, 30.f, acc, false, off)) QueueAction(ACT_TRIGGER_STATION_EVENT, 0, 0.f, e2);
        y += 37.f;
    };
    evPair(T(L"立即彩票开奖", L"立即彩券開獎", L"Lottery Draw"), "EventListSpecial:LotteryDraw",
           T(L"净水厂瘫痪(水涨)", L"淨水廠癱瘓(水漲)", L"Water Surge"), "EventListNormal:CreateWaterTreatmentPlantBreakdown", true);
    evPair(T(L"假药危机(药涨)", L"假藥危機(藥漲)", L"Med Crisis"), "EventListNormal:CreateCounterfeitMedicalSuppliesDiscovered",
           T(L"矿工凯旋(豪消费)", L"礦工凱旋(豪消費)", L"Miner Return"), "EventListNormal:CreateMinerReturnFromIceAsteroid", true);
    evPair(T(L"掘出密室宝藏", L"掘出密室寶藏", L"Storeroom Loot"), "EventListNormal:CreateStoreRoomExcavated",
           T(L"作物歉收(粮涨)", L"作物歉收(糧漲)", L"Bad Harvest"), "EventListNormal:CreateBadNutrifruitHarvest");
    evPair(T(L"海盗袭扰", L"海盜襲擾", L"Pirate Raid"), "EventListThreat:PirateRaid",
           T(L"星站全面封锁", L"星站全面封鎖", L"Blockade"), "EventListThreat:StationBlockaded");
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"共和国陆战队降临", L"共和國陸戰隊降臨", L"Republic Marines Arrive"), 30.f, false, true, off)) {
        QueueAction(ACT_TRIGGER_STATION_EVENT, 0, 0.f, "EventListThreat:RepublicMarineArrived");
    }
    y += 38.f;
    SectionTitle(g, rx + 12.f, y, colW - 24.f, T(L"星站指标与派系暗战", L"星站指標與派系暗戰", L"Station & Ops"));
    y += 26.f;
    wchar_t sb[96];
    swprintf(sb, 96, T(L"序:%d 流:%d 幸:%d | 事:%d", L"序:%d 流:%d 幸:%d | 事:%d", L"Ord:%d Trf:%d Hap:%d | Ev:%d"), s.stationOrder, s.stationTraffic, s.stationHappiness, s.activeEvents);
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"秩序/客流/幸福", L"秩序/客流/幸福", L"Ord/Trf/Hap"), sb);
    y += 22.f;
    swprintf(sb, 96, T(L"荡:%d 友:%d | 革:%d 治:%d 黑:%d", L"盪:%d 友:%d | 革:%d 治:%d 黑:%d", L"Unr:%d Frd:%d | R:%d S:%d B:%d"), s.opUnrest, s.opFriendly, s.opRev, s.opSec, s.opBm);
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"动荡/友好/势力", L"動盪/友好/勢力", L"Ops Telemetry"), sb);
    y += 26.f;
    Slider(g, rx + 10.f, y, colW - 20.f, T(L"下层动荡目标", L"下層動盪目標", L"LL Unrest"), &C.opUnrest, 0.f, 100.f, L"%.0f", 38.f);
    y += 42.f;
    Slider(g, rx + 10.f, y, colW - 20.f, T(L"上层友好目标", L"上層友好目標", L"UL Friendly"), &C.opFriendliness, 0.f, 100.f, L"%.0f", 38.f);
    y += 44.f;
    if (Button(g, rx + 10.f, y, bw2, T(L"应用暗战数值", L"應用暗戰數值", L"Apply Ops"), 30.f, false, false, off)) QueueAction(ACT_STATION_APPLY_OPS);
    if (Button(g, rx + 16.f + bw2, y, bw2, T(L"星站全和谐拉满", L"星站全和諧拉滿", L"Max Harmony"), 30.f, true, false, off)) QueueAction(ACT_STATION_MAX_HARMONY);
}

// ---- Page 9: Factions & Perks ----
inline void DrawSecFaction(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 470.f, T(L"8 大派系实时声望", L"8 大派系即時聲望", L"8 Faction Reputations"));
    float y = cy + 36.f;
    NumericInputReset(g, cx + 10.f, y, colW - 20.f, T(L"目标声望值", L"目標聲望值", L"Target Rep"), &C.targetRepVal, -200.f, 200.f, 200.f);
    y += 40.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"全部拉满", L"全部拉滿", L"Max All Reps"), 32.f, true, false, off)) QueueAction(ACT_MAX_ALL_REPS);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"解锁全部专长", L"解鎖全部專長", L"Unlock All Perks"), 32.f, true, false, off)) QueueAction(ACT_UNLOCK_ALL_REP_PERKS);
    y += 40.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"锁声望不掉 (惩罚归零)", L"鎖聲望不掉 (懲罰歸零)", L"No Reputation Loss"), &C.lockNoRepLoss);
    y += 42.f;

    if (s.factions.empty()) {
        Text(g, T(L"进入存档后显示派系列表...", L"進入存檔後顯示派系列表...", L"Load save to view factions..."),
             RectF(cx + 14.f, y + 8.f, colW - 28.f, 24.f), DimC(), g_fontS);
    } else {
        for (const auto& f : s.factions) {
            if (y > cy + 435.f) break;
            wchar_t lbl[96];
            swprintf(lbl, 96, L"%ls: %.0f  (%d/%d)", f.display.c_str(), f.rep, f.unlockedPerks, f.perkCount);
            Text(g, lbl, RectF(cx + 14.f, y, colW - 110.f, 28.f), TextC(), g_fontXS);
            if (Button(g, cx + colW - 88.f, y + 2.f, 76.f, T(L"设为目标", L"設為目標", L"Set"), 24.f, false, false, off))
                QueueAction(ACT_SET_FACTION_REP, 0, C.targetRepVal, f.id);
            y += 33.f;
        }
    }

    Card(g, rx, cy, colW, 280.f, T(L"鉴定师公会 / 卡特尔 / 思维重编程", L"鑑定師公會 / 卡特爾 / 思維重編程", L"Guild, Cartel & Mind"));
    y = cy + 38.f;
    NumericInputReset(g, rx + 10.f, y, colW - 20.f, T(L"鉴定师等级", L"鑑定師等級", L"Appraiser Lv"), &C.targetAppraiserLvl, 1.f, 10.f, 5.f);
    y += 40.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"鉴定师满级 & 清除黑名单", L"鑑定師滿級 & 清除黑名單", L"Max Appraiser & Clear Ban"), 32.f, true, false, off)) QueueAction(ACT_SET_APPRAISER_MAX);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"一键解绑卡特尔供货主线", L"一鍵解綁卡特爾供貨主線", L"Exit Cartel Storyline"), 32.f, false, false, off)) QueueAction(ACT_EXIT_CARTEL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"呼出思维重编程仪 (洗特质)", L"呼出思維重編程儀 (洗特質)", L"Open Mind Reprogrammer"), 32.f, true, false, off)) QueueAction(ACT_OPEN_MIND_REPROG);
    y += 42.f;
    wchar_t b[96];
    swprintf(b, 96, T(L"%d级 (%.0f%%)  |  %ls", L"%d級 (%.0f%%)  |  %ls", L"Lv.%d (%.0f%%)  |  %ls"), s.appraiserLvl, s.appraiserProg, s.cartelExited ? T(L"卡特尔已退", L"卡特爾已退", L"Exited") : T(L"卡特尔绑定中", L"卡特爾綁定中", L"Active"));
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"当前状态", L"當前狀態", L"Status"), b);
}

// ---- Page 10: Bio & Farm Production ----
inline void DrawProdBio(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 290.f, T(L"净水与水培基因", L"淨水與水培基因", L"Water & Hydroponics"));
    float y = cy + 36.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"全店储水去污并灌满 100% 纯水", L"全店儲水去污並灌滿 100% 純水", L"Fill All Pure Water (100%)"), 34.f, true, false, off)) QueueAction(ACT_WATER_ALL_PURE);
    y += 42.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"免费扩容全店水箱", L"免費擴容全店水箱", L"Upgrade Water Tanks"), 32.f, false, false, off)) QueueAction(ACT_UPGRADE_TANKS);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"全店水培作物快进秒熟", L"全店水培作物快進秒熟", L"Instant Mature Crops"), 32.f, true, false, off)) QueueAction(ACT_CROPS_MATURE_ALL);
    y += 40.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"种子去热值", L"種子去熱值", L"Seed Heat 0"), 32.f, false, false, off)) QueueAction(ACT_SEEDS_CLEAR_HEAT_ALL);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"DNA盘 +50次", L"DNA盤 +50次", L"DNA Disk +50"), 32.f, false, false, off)) QueueAction(ACT_DNA_DISKS_MAX_ALL);

    Card(g, rx, cy, colW, 332.f, T(L"水产养殖 / 畜牧 / 酿酒", L"水產養殖 / 畜牧 / 釀酒", L"Aqua, Ranch & Wine"));
    y = cy + 36.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"全店鱼群满健康 & 鱼卵受精", L"全店魚群滿健康 & 魚卵受精", L"Heal & Fertilize All Fish"), 34.f, true, false, off)) QueueAction(ACT_FISH_MAX_ALL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"动物笼满耐久防逃逸 & 扩容", L"動物籠滿耐久防逃逸 & 擴容", L"Repair & Upgrade Cages"), 34.f, false, false, off)) QueueAction(ACT_CAGES_MAX_ALL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"全部酿酒发酵瞬间完成", L"全部釀酒發酵瞬間完成", L"Finish Wine Fermentation"), 34.f, true, false, off)) QueueAction(ACT_WINE_MAX_ALL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"畜牧超级种王 (催熟 + 满基因)", L"畜牧超級種王 (催熟 + 滿基因)", L"Mature & Max Animal Genetics"), 34.f, true, false, off)) QueueAction(ACT_ANIMALS_SUPER_ALL);
    y += 44.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"养鼠健康与免朊病毒守护", L"養鼠健康與免朊病毒守護", L"Rat Ranch & Prion Guard"), &C.ratRanchGuard);
    y += 40.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"全自动产线管家 (定时机器+电池)", L"全自動產線管家 (定時機器+電池)", L"Auto Machines & Batteries"), &C.autoCareFarmTech);
}

// ---- Page 11: Tech, Chem & Gunsmith ----
inline void DrawProdTech(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 330.f, T(L"化学 / 冶炼 / 能源", L"化學 / 冶煉 / 能源", L"Chem, Smelt & Power"));
    float y = cy + 36.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"全店化学品提纯至实验室级", L"全店化學品提純至實驗室級", L"Purify All Chem (Lab Pure)"), 34.f, true, false, off)) QueueAction(ACT_CHEM_LAB_ALL);
    y += 42.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"全店金属锭升至完美纯度", L"全店金屬錠升至完美純度", L"Set All Ingots Perfect"), 34.f, true, false, off)) QueueAction(ACT_INGOT_PERFECT_ALL);
    y += 42.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"全店加工机器一键秒成", L"全店加工機器一鍵秒成", L"Finish All Machines"), 34.f, false, false, off)) QueueAction(ACT_MACHINES_FINISH_ALL);
    y += 42.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"全部电池与超科技电池满电", L"全部電池與超科技電池滿電", L"Charge All Batteries"), 32.f, false, false, off)) QueueAction(ACT_BATTERIES_FULL_ALL);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"涡轮超频器立即就绪", L"渦輪超頻器立即就緒", L"Ready All Turbo Boosters"), 32.f, false, false, off)) QueueAction(ACT_TURBO_MAX_ALL);

    Card(g, rx, cy, colW, 330.f, T(L"冰箱 / 模块 / 枪械改装", L"冰箱 / 模組 / 槍械改裝", L"Fridge, Modules & Guns"));
    y = cy + 36.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"冰箱扩容 & 饮品附加冰镇", L"冰箱擴容 & 飲品附加冰鎮", L"Upgrade Fridge & Chill"), 34.f, false, false, off)) QueueAction(ACT_FRIDGE_MAX_CHILL_ALL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"全店模块芯片属性 ×3", L"全店模組晶片屬性 ×3", L"Boost All Modules ×3"), 34.f, true, false, off)) QueueAction(ACT_MODULES_BOOST_ALL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"一键修好全部维修订单枪械", L"一鍵修好全部維修訂單槍械", L"Repair All Service Guns"), 34.f, false, false, off)) QueueAction(ACT_GUNS_REPAIR_ALL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"解除残破机器防拆装置", L"解除殘破機器防拆裝置", L"Disarm Ruined Anti-Tamper"), 32.f, false, false, off)) QueueAction(ACT_RUINED_DISARM_ALL);
    y += 40.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"打开原生枪械改装编辑器", L"打開原生槍械改裝編輯器", L"Open Native GunModEditor"), 34.f, true, false, off)) QueueAction(ACT_OPEN_GUN_MOD_EDITOR);
}

// ---- Page 12: Health, Hirelings & Combat ----
inline void DrawProdCombat(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;
    bool off = !s.inGame;

    Card(g, cx, cy, colW, 310.f, T(L"主角健康与雇员远征", L"主角健康與僱員遠徵", L"Health & Expeditions"));
    float y = cy + 36.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"一键全愈 (外伤/成瘾/哨兵清零)", L"一鍵全癒 (外傷/成癮/哨兵清零)", L"Heal Wounds/Addict/Sentinel"), 34.f, true, false, off)) QueueAction(ACT_HEAL_PLAYER_ALL);
    y += 42.f;
    Toggle(g, cx + 10.f, y, colW - 20.f, T(L"永久健康锁定", L"永久健康鎖定", L"Lock Healthy State"), &C.lockHealthy);
    y += 42.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"幸运值 & 幸运药水天数拉满", L"幸運值 & 幸運藥水天數拉滿", L"Max Luck & Liquid Luck"), 32.f, false, false, off)) QueueAction(ACT_MAX_LUCK);
    y += 40.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"雇员全复活", L"僱員全復活", L"Revive Hirelings"), 32.f, true, false, off)) QueueAction(ACT_HIRELINGS_REVIVE_ALL);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"远征秒完成", L"遠征秒完成", L"Finish Expeditions"), 32.f, false, false, off)) QueueAction(ACT_EXPEDITIONS_FINISH_ALL);
    y += 46.f;
    wchar_t b[96];
    swprintf(b, 96, T(L"伤:%d 哨:%d 运:%d  |  %ls", L"傷:%d 哨:%d 運:%d  |  %ls", L"W:%d S:%d L:%d  |  %ls"), s.woundState, s.sentinelPool, s.luck, s.hasAddiction ? T(L"有成瘾", L"有成癮", L"Addicted") : T(L"纯净", L"純淨", L"Clean"));
    KvLine(g, cx + 14.f, y, colW - 28.f, T(L"健康状态", L"健康狀態", L"Health"), b);
    y += 22.f;
    swprintf(b, 96, T(L"%d人 (%d倒地) | %d远征", L"%d人 (%d倒地) | %d遠征", L"%d (%d down) | %d exp"), s.hirelingTotal, s.hirelingDown, s.expActive);
    KvLine(g, cx + 14.f, y, colW - 28.f, T(L"雇员/远征", L"僱員/遠征", L"Hirelings/Exp"), b);

    Card(g, rx, cy, colW, 310.f, T(L"战斗与飞船 (突袭/船体)", L"戰鬥與飛船 (突襲/船體)", L"Combat & Ship"));
    y = cy + 36.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"己方全员无敌 (锁满血/士气)", L"己方全員無敵 (鎖滿血/士氣)", L"Party God Mode"), &C.combatGodMode);
    y += 42.f;
    Toggle(g, rx + 10.f, y, colW - 20.f, T(L"战斗无限行动点", L"戰鬥無限行動點", L"Infinite Action Points"), &C.combatInfAP);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"立即补满行动点 (99点)", L"立即補滿行動點 (99點)", L"Set AP = 99"), 32.f, false, false, off)) QueueAction(ACT_COMBAT_AP_FULL);
    y += 40.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"一键秒杀全部敌方单位", L"一鍵秒殺全部敵方單位", L"Kill All Enemies"), 34.f, false, true, off)) QueueAction(ACT_COMBAT_KILL_ENEMIES);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"飞船船体一键满修", L"飛船船體一鍵滿修", L"Full Repair Ship Hull"), 32.f, true, false, off)) QueueAction(ACT_SHIP_REPAIR_FULL);
    y += 44.f;
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"突袭/战斗", L"突襲/戰鬥", L"Raid/Combat"), (s.inCombat ? T(L"战斗中", L"戰鬥中", L"In Combat") : (s.inRaid ? T(L"探索中", L"探索中", L"In Raid") : T(L"店铺中", L"店鋪中", L"In Store"))));
}

// ---- Page 13: Dev & Sandbox Toys ----
inline void DrawDevSandbox(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;

    Card(g, cx, cy, colW, 410.f, T(L"原生开发者工具入口", L"原生開發者工具入口", L"Native Dev Tools"));
    float y = cy + 36.f;
    if (Button(g, cx + 10.f, y, colW - 20.f,
               s.devModeOn ? T(L"原生开发者模式: 已开启 (点击切换)", L"原生開發者模式: 已開啟 (點擊切換)", L"Native DevMode: ON (Toggle)")
                           : T(L"原生开发者模式: 已关闭 (点击切换)", L"原生開發者模式: 已關閉 (點擊切換)", L"Native DevMode: OFF (Toggle)"),
               34.f, s.devModeOn)) QueueAction(ACT_TOGGLE_DEVMODE);
    y += 42.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"打开游戏主调试面板", L"打開遊戲主調試面板", L"Open Debug Panel"), 32.f, true)) QueueAction(ACT_OPEN_DEBUG_PANEL);
    y += 40.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"剧情调试面板", L"劇情調試面板", L"Story Panel"), 32.f)) QueueAction(ACT_OPEN_DEBUG_STORY);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"模组调试面板", L"模組調試面板", L"Mod Panel"), 32.f)) QueueAction(ACT_OPEN_DEBUG_MOD);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"打开游戏原生刷物器 (含图标)", L"打開遊戲原生刷物器 (含圖示)", L"Open Native Item Spawner"), 32.f, true)) QueueAction(ACT_OPEN_NATIVE_SPAWNER);
    y += 40.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"贴图字典窗", L"貼圖字典窗", L"Sprite Dict"), 32.f)) QueueAction(ACT_OPEN_SPRITE_DICT);
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"顾客字典窗", L"顧客字典窗", L"Customer Dict"), 32.f)) QueueAction(ACT_OPEN_CUSTOMER_DICT);
    y += 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"打开原生枪械改装编辑器", L"打開原生槍械改裝編輯器", L"Open GunModEditor"), 32.f)) QueueAction(ACT_OPEN_GUN_MOD_EDITOR);

    Card(g, rx, cy, colW, 410.f, T(L"彩蛋沙盒与结局放映厅", L"彩蛋沙盒與結局放映廳", L"Sandbox & Endings"));
    y = cy + 36.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"夜生活事件沙盒面板", L"夜生活事件沙盒面板", L"Afterhour Events Panel"), 34.f, true)) QueueAction(ACT_OPEN_AFTERHOUR_PANEL);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"假新闻 / 海报编辑器", L"假新聞 / 海報編輯器", L"Paper / Poster Editor"), 34.f, true)) QueueAction(ACT_OPEN_PAPER_EDITOR);
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"触发隐藏储藏点发现", L"觸發隱藏儲藏點發現", L"Find Hidden Stash"), 32.f)) QueueAction(ACT_FIND_HIDDEN_STASH);
    y += 48.f;
    SectionTitle(g, rx + 12.f, y, colW - 24.f, T(L"结局预览 (二次点击防误触)", L"結局預覽 (二次點擊防誤觸)", L"Ending Preview (2-Click)")); y += 30.f;
    if (Button(g, rx + 10.f, y, colW - 20.f,
               g_endingConfirm == 1 ? T(L"再点一次确认触发【买断结局】!", L"再點一次確認觸發【買斷結局】!", L"Click Again: BUYOUT ENDING!")
                                    : T(L"预览：买断店铺结局", L"預覽：買斷店鋪結局", L"Preview Buyout Ending"),
               34.f, false, g_endingConfirm == 1)) {
        if (g_endingConfirm == 1) { g_endingConfirm = 0; QueueAction(ACT_ENDING_BUYOUT); }
        else g_endingConfirm = 1;
    }
    y += 42.f;
    if (Button(g, rx + 10.f, y, colW - 20.f,
               g_endingConfirm == 2 ? T(L"再点一次确认触发【被捕结局】!", L"再點一次確認觸發【被捕結局】!", L"Click Again: ARREST ENDING!")
                                    : T(L"预览：被捕结局", L"預覽：被捕結局", L"Preview Arrest Ending"),
               34.f, false, g_endingConfirm == 2)) {
        if (g_endingConfirm == 2) { g_endingConfirm = 0; QueueAction(ACT_ENDING_ARREST); }
        else g_endingConfirm = 2;
    }
}

// ---- Page 14: Global Custom Hotkeys ----
inline void DrawDevHotkeys(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch; (void)s;
    Card(g, cx, cy, cw, 380.f, T(L"自定义全局快捷键 (关菜单同样生效)", L"自訂全域快捷鍵 (關選單同樣生效)", L"Global Hotkeys (Active When Closed)"));
    float colW = (cw - 36.f) * 0.5f, rx = cx + 18.f + colW;
    float y = cy + 40.f;
    HotkeyRow(g, cx + 12.f, y, colW, T(L"快捷增加信用点", L"快捷增加信用點", L"Add Credits"), &C.hkAddCash);
    HotkeyRow(g, rx,        y, colW, T(L"一键全店鉴定", L"一鍵全店鑑定", L"Appraise All"), &C.hkAppraiseAll); y += 46.f;
    HotkeyRow(g, cx + 12.f, y, colW, T(L"一键全店洗白", L"一鍵全店洗白", L"Launder All"), &C.hkLaunderAll);
    HotkeyRow(g, rx,        y, colW, T(L"一键清罪消证", L"一鍵清罪消證", L"Clear Crime"), &C.hkClearCrime); y += 46.f;
    HotkeyRow(g, cx + 12.f, y, colW, T(L"一键主角全愈", L"一鍵主角全癒", L"Heal Player"), &C.hkHealAll);
    HotkeyRow(g, rx,        y, colW, T(L"暂停/恢复流速", L"暫停/恢復流速", L"Pause Toggle"), &C.hkTogglePause); y += 46.f;
    HotkeyRow(g, cx + 12.f, y, colW, T(L"唤下一位顾客", L"喚下一位顧客", L"Next Client"), &C.hkNextClient);
    HotkeyRow(g, rx,        y, colW, T(L"瞬移顾客切换", L"瞬移顧客切換", L"Instant Arrive"), &C.hkInstantArrive); y += 54.f;
    TextWrap(g, T(L"提示：点击按钮后按下任意键绑定；按 DEL / BACKSPACE 或右侧 X 清除；ESC 取消。",
                  L"提示：點擊按鈕後按下任意鍵綁定；按 DEL / BACKSPACE 或右側 X 清除；ESC 取消。",
                  L"Tip: Click then press any key to bind. DEL / BACKSPACE or X clears. ESC cancels."),
             RectF(cx + 14.f, y, cw - 28.f, 48.f), DimC(), g_fontS);
}

// ---- Page 15: Config & Diagnostics ----
inline void DrawDevConfig(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    (void)ch;
    float colW = (cw - 14.f) * 0.5f, rx = cx + colW + 14.f;

    Card(g, cx, cy, colW, 280.f, T(L"本地配置管理", L"本地設定管理", L"Config Persistence"));
    float y = cy + 40.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"保存当前配置到磁盘", L"儲存當前設定到磁碟", L"Save config.ini"), 34.f, true)) {
        SaveConfig(); ShowToast(T(L"配置已保存", L"設定已儲存", L"Config saved"));
    }
    y += 42.f;
    if (Button(g, cx + 10.f, y, colW - 20.f, T(L"从磁盘重新读取配置", L"從磁碟重新讀取設定", L"Load config.ini"), 34.f)) {
        ShowToast(LoadConfig() ? T(L"配置已读取", L"設定已讀取", L"Config loaded") : T(L"未找到配置文件", L"未找到設定檔", L"Config not found"));
    }
    y += 42.f;
    if (Button(g, cx + 10.f, y, (colW - 26.f) * 0.5f, T(L"重置默认安全态", L"重設預設安全態", L"Reset Defaults"), 32.f)) {
        ResetConfigDefaults(); ShowToast(T(L"已恢复全部默认安全态", L"已恢復全部預設安全態", L"Defaults restored"));
    }
    if (Button(g, cx + 16.f + (colW - 26.f) * 0.5f, y, (colW - 26.f) * 0.5f, T(L"删除配置文件", L"刪除設定檔", L"Delete config.ini"), 32.f, false, true)) {
        ShowToast(DeleteConfig() ? T(L"配置文件已删除", L"設定檔已刪除", L"Config deleted") : T(L"无文件可删", L"無檔可刪", L"Nothing to delete"));
    }
    y += 46.f;
    TextWrap(g, T(L"安全策略：主动改写开关默认全部关闭，重启不会误改存档。",
                  L"安全策略：主動改寫開關預設全部關閉，重啟不會誤改存檔。",
                  L"Safety: active-write toggles default OFF on fresh start."),
             RectF(cx + 14.f, y, colW - 28.f, 44.f), DimC(), g_fontXS);

    Card(g, rx, cy, colW, 280.f, T(L"运行诊断与安全卸载", L"執行診斷與安全卸載", L"Diagnostics & Unload"));
    y = cy + 40.f;
    wchar_t b[128];
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"运行环境", L"執行環境", L"Mono"), s.monoReady ? T(L"已连接", L"已連線", L"Ready") : T(L"等待中", L"等待中", L"Waiting"), s.monoReady ? GoodC() : WarnC());
    y += 24.f;
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"存档状态", L"存檔狀態", L"Save"), s.inGame ? T(L"局内实时", L"局內即時", L"In-Game") : T(L"主菜单", L"主選單", L"Main Menu"), s.inGame ? GoodC() : WarnC());
    y += 24.f;
    swprintf(b, 128, L"%llu", (unsigned long long)s.mtTicks);
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"主线程帧", L"主執行緒幀", L"MT Ticks"), b);
    y += 24.f;
    swprintf(b, 128, L"%llu", (unsigned long long)s.excCount);
    KvLine(g, rx + 14.f, y, colW - 28.f, T(L"托管异常数", L"託管異常數", L"Mono Exc"), b, s.excCount == 0 ? GoodC() : BadC());
    y += 30.f;
    TextWrap(g, T(L"日志: %TEMP%\\shenkong\\ProbablyStolenMod.log", L"日誌: %TEMP%\\shenkong\\ProbablyStolenMod.log", L"Log: %TEMP%\\shenkong\\ProbablyStolenMod.log"), RectF(rx + 14.f, y, colW - 28.f, 34.f), DimC(), g_fontXS); y += 44.f;
    if (Button(g, rx + 10.f, y, colW - 20.f, T(L"安全卸载修改器 (等效 END)", L"安全卸載修改器 (等效 END)", L"Safe Unload Mod (END)"), 36.f, false, true)) {
        g_unloadRequested.store(true);
    }

    Card(g, cx, cy + 296.f, cw, 114.f, T(L"场景一键预设", L"場景一鍵預設", L"Quick Toggle Presets"));
    float pw3 = (cw - 32.f) / 3.f, py3 = cy + 336.f;
    if (Button(g, cx + 10.f, py3, pw3, T(L"轻度保肝档 (推荐)", L"輕度保肝檔 (推薦)", L"Cozy Saver Preset"), 36.f, true)) QueueAction(ACT_PRESET_CASUAL);
    if (Button(g, cx + 16.f + pw3, py3, pw3, T(L"全能大亨档 (全开)", L"全能大亨檔 (全開)", L"Omni Tycoon Preset"), 36.f, true)) QueueAction(ACT_PRESET_TYCOON);
    if (Button(g, cx + 22.f + pw3 * 2.f, py3, pw3, T(L"全部关闭还原 (原速)", L"全部關閉還原 (原速)", L"Reset All OFF (1x)"), 36.f, false, true)) QueueAction(ACT_PRESET_RESET_ALL);
    Text(g, T(L"轻度档：议价必成+洁净供电+健康+养鼠守护+耗材补满+不掉声望；大亨档：在此基础上开启锁钱免租免贷、土豪潮、免搜查与全自动管家。",
              L"輕度檔：議價必成+潔淨供電+健康+養鼠守護+耗材補滿+不掉聲望；大亨檔：在此基礎上開啟鎖錢免租免貸、土豪潮、免搜查與全自動管家。",
              L"Cozy: bargain/clean/power/health/rat/use-refill/no-rep-loss. Tycoon: adds cash/bills/whale/no-inspect/autopilots."),
         RectF(cx + 14.f, py3 + 42.f, cw - 28.f, 26.f), DimC(), g_fontXS);
}

inline void JumpToFeature(const FeatureEntry& e) {
    g_mainCat = std::max(0, std::min(5, e.mainCat));
    g_catSub[g_mainCat] = std::max(0, std::min(kNav[g_mainCat].subCnt - 1, e.subIdx));
    g_tab = e.pageId;
    g_endingConfirm = 0;
    g_globalSearchBuf.clear();
    g_globalSearchScroll = 0;
    g_globalSearchSel = 0;
    g_globalSearchEnter = false;
    if (g_editTextPtr == &g_globalSearchBuf) g_editTextPtr = nullptr;
    const wchar_t* title = FeatureTitle(e, C.uiLang);
    g_highlightTitle = title;
    g_highlightUntil = GetTickCount64() + 4000;
    std::wstring path = std::wstring(T(kNav[g_mainCat].sc, kNav[g_mainCat].tc, kNav[g_mainCat].en))
                      + L" -> "
                      + T(kNav[g_mainCat].subs[g_catSub[g_mainCat]].sc,
                          kNav[g_mainCat].subs[g_catSub[g_mainCat]].tc,
                          kNav[g_mainCat].subs[g_catSub[g_mainCat]].en)
                      + L" · " + title;
    ShowToastStr(path, 3500);
}

inline void DrawMenuContent(Graphics& g, float cx, float cy, float cw, float ch, const GameSnapshot& s) {
    DrawInMenuBanner(g, cx, cy, cw, s);
    float py = (!s.monoReady || !s.inGame) ? cy + 38.f : cy;
    float ph = ch - (py - cy);
    switch (g_tab) {
        case PAGE_ECON_CASH:   DrawEconCash(g, cx, py, cw, ph, s); break;
        case PAGE_ECON_ENV:    DrawEconEnv(g, cx, py, cw, ph, s); break;
        case PAGE_ECON_UPG:    DrawEconUpg(g, cx, py, cw, ph, s); break;
        case PAGE_CLI_BARGAIN: DrawCliBargain(g, cx, py, cw, ph, s); break;
        case PAGE_CLI_RADAR:   DrawCliRadar(g, cx, py, cw, ph, s); break;
        case PAGE_CLI_SUMMON:  DrawCliSummon(g, cx, py, cw, ph, s); break;
        case PAGE_ITEM_BATCH:  DrawItemBatch(g, cx, py, cw, ph, s); break;
        case PAGE_ITEM_EDIT:   DrawItemEdit(g, cx, py, cw, ph, s); break;
        case PAGE_ITEM_SPAWN:  DrawItemSpawn(g, cx, py, cw, ph, s); break;
        case PAGE_SEC_OPS:     DrawSecOps(g, cx, py, cw, ph, s); break;
        case PAGE_SEC_FACTION: DrawSecFaction(g, cx, py, cw, ph, s); break;
        case PAGE_PROD_BIO:    DrawProdBio(g, cx, py, cw, ph, s); break;
        case PAGE_PROD_TECH:   DrawProdTech(g, cx, py, cw, ph, s); break;
        case PAGE_PROD_COMBAT: DrawProdCombat(g, cx, py, cw, ph, s); break;
        case PAGE_DEV_SANDBOX: DrawDevSandbox(g, cx, py, cw, ph, s); break;
        case PAGE_DEV_HOTKEYS: DrawDevHotkeys(g, cx, py, cw, ph, s); break;
        case PAGE_DEV_CONFIG:  DrawDevConfig(g, cx, py, cw, ph, s); break;
        default: break;
    }
}

} // namespace sk_mod
