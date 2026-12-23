#pragma once
// Global Feature Search index & multi-tier ranked matching engine (GDI+-free).
// Supports: exact/prefix/substring, cross-language, Pinyin & initials, synonyms,
// multi-token AND queries, ordered fuzzy subsequence, and ASCII typo tolerance (edit dist <= 1).
#include <string>
#include <vector>
#include <algorithm>
#include <cwctype>

namespace sk_mod {

struct FeatureEntry {
    int mainCat;
    int subIdx;
    int pageId;
    const wchar_t* titleSC;
    const wchar_t* titleTC;
    const wchar_t* titleEN;
    const wchar_t* keywords; // space/slash separated synonyms, pinyin, initials, EN aliases
};

struct FeatureHit {
    const FeatureEntry* entry = nullptr;
    int score = 0;
};

// PageId values match menu_pages.h enum PageId (0..16)
inline constexpr FeatureEntry kFeatureIndex[] = {
    // ---- Cat 0: 店铺经营 (0=Cash & Debt, 1=Time & Env, 2=Upgrades) ----
    {0,0,0, L"信用点设定 / +10万 / 增减",     L"信用點設定 / +10萬 / 增減",     L"Set / Add / Sub Credits",          L"cash money credit xyd qian jinqian 信用点 资金 钱 金钱 余额 +100000"},
    {0,0,0, L"锁定信用点",                   L"鎖定信用點",                   L"Lock Credits",                     L"lock cash freeze money suoding sdxyd 锁钱 无限钱"},
    {0,0,0, L"荒野好感",                     L"荒野好感",                     L"Wild Favor",                       L"wild favor haogan hyhg 荒野 好感 狂野"},
    {0,0,0, L"零售/违禁加价倍率",            L"零售/違禁加價倍率",            L"Retail / Contraband Markup %",     L"markup price jjbl 加价 倍率 溢价 售价"},
    {0,0,0, L"一键成为四大财团股东",         L"一鍵成為四大財團股東",         L"Unlock 4x Shareholders",           L"shareholder gudong gd 股东 财团"},
    {0,0,0, L"房租金额 / 交租倒计时",        L"房租金額 / 交租倒數",          L"Rent Value & Countdown",           L"rent fz 房租 租金 倒计时"},
    {0,0,0, L"永久免房租",                   L"永久免房租",                   L"Permanent No Rent Lock",           L"no rent free rent mfz 免房租 零租金"},
    {0,0,0, L"锁定零贷款 / 一键还贷",        L"鎖定零貸款 / 一鍵還貸",        L"Zero Loan Lock / Pay Loan",        L"loan debt dk 贷款 还贷 债务 零贷款"},
    {0,0,0, L"买断店铺产权",                 L"買斷店鋪產權",                 L"Buyout Store Deed",                L"buyout deed property md cq 买断 产权 买房"},
    {0,0,0, L"实时财务概览",                 L"即時財務概覽",                 L"Live Financial Telemetry",         L"telemetry stats cw 财务 概览 统计"},

    {0,1,1, L"拉闸开店 / 闭店",              L"拉閘開店 / 閉店",              L"Open / Close Shutter",             L"shutter open close kd bd 开店 闭店 关门 卷帘门"},
    {0,1,1, L"结束当天",                     L"結束當天",                     L"End Day",                          L"end day jsdt 结束当天 结日 睡觉"},
    {0,1,1, L"全局时间变速",                 L"全域時間變速",                 L"Global TimeScale",                 L"timescale speed bs sd 变速 倍速 加速 减速 流速"},
    {0,1,1, L"暂停 / 恢复营业时间",          L"暫停 / 恢復營業時間",          L"Pause / Resume Time",              L"pause resume zt hf 暂停 恢复 冻结时间"},
    {0,1,1, L"开菜单自动暂停时间",           L"開選單自動暫停時間",           L"Auto-Pause on Menu Open",          L"autopause menu pause zdzt 自动暂停 菜单暂停"},
    {0,1,1, L"极速对话出字",                 L"極速對話出字",                 L"Instant Typewriter",               L"typewriter dialogue text cz 极速 出字 对话 加速对话"},
    {0,1,1, L"顾客瞬移进店",                 L"顧客瞬移進店",                 L"Instant Client Arrive",            L"instant arrive client sy 瞬移 进店 顾客加速"},
    {0,1,1, L"日期直调 / 推进 +1 天",        L"日期直調 / 推進 +1 天",        L"Date Control / Advance +1d",       L"date day month rq 日期 天数 月份 推进 改日期"},
    {0,1,1, L"清空垃圾 / 自动保持洁净",      L"清空垃圾 / 自動保持潔淨",      L"Clear Trash / Auto-Clean",         L"trash garbage clean lj qj 垃圾 洁净 清理 打扫"},
    {0,1,1, L"恢复供电 / 永久供电防断电",    L"恢復供電 / 永久供電防斷電",    L"Power On / Keep Power On",         L"power electricity gd td 供电 电力 停电 断电"},
    {0,1,1, L"防涂鸦破坏",                   L"防塗鴉破壞",                   L"No Vandalism",                     L"vandalism graffiti ty 涂鸦 破坏 打砸"},
    {0,1,1, L"罚款与没收比例归零",           L"罰款與沒收比例歸零",           L"Zero Fines & Foreclosure",         L"fine foreclose fk ms 罚款 没收 归零"},
    {0,1,1, L"一键净化全部 (治/罪/垃圾/账单)",L"一鍵淨化全部",                L"Purify All (Heal/Crime/Bills)",    L"purify all jhqb 一键净化 大扫除 治疗 清罪 零租贷"},
    {0,1,1, L"基础吸引力 / 刷新舒适度",      L"基礎吸引力 / 刷新舒適度",      L"Attractiveness & Amenities",       L"attractiveness amenities xyl ssd 吸引力 舒适度 客流"},
    {0,1,1, L"改店名 / 改老板名",            L"改店名 / 改老闆名",            L"Rename Store & Owner",             L"rename store player owner gdm glb 改名 店名 老板名"},

    {0,2,2, L"解锁执照/售货机/售水机/持枪/无尽", L"解鎖執照/售貨機/售水機/持槍/無盡", L"Unlock Permit/Vending/Gun/Endless", L"permit vending fountain gun endless zz 执照 营业执照 售货机 售水机 持枪 无尽"},
    {0,2,2, L"解锁 / 关闭全部暗网网络升级",   L"解鎖 / 關閉全部暗網網路升級",   L"Unlock / Close All Net Upgrades",  L"network upgrade close lock aw sj gb 暗网 网络升级 科技树 全解锁 关闭 锁定"},
    {0,2,2, L"暗网升级单项开关列表",         L"暗網升級單項開關列表",         L"Toggle Individual Net Upgrades",   L"upgrade list single close lock dx gb 升级列表 单项 开启 关闭 锁定"},
    {0,2,2, L"反应堆 +20 点",                L"反應爐 +20 點",                L"Reactor +20 Points",               L"reactor points fyd 反应堆 点数"},
    {0,2,2, L"全部服务免费",                 L"全部服務免費",                 L"Free Services",                    L"free service fw 免费 服务 免冷却"},
    {0,2,2, L"夜间外出/拾荒次数与免疫拉满",  L"夜間外出/拾荒次數與免疫拉滿",  L"Max Outings & Scavenging",         L"outing scav night wc sh 外出 拾荒 精力 夜间 废料场"},
    {0,2,2, L"配给商店补货 (99+ 库存/额度)", L"配給商店補貨 (99+ 庫存/額度)", L"Restock Commissary (99+)",         L"commissary restock stock pg 配给 黑市 补货 军需 库存"},
    {0,2,2, L"解锁地下交易所",               L"解鎖地下交易所",               L"Unlock Underground Exchange",      L"exchange underground jys 交易所 地下 促销"},
    {0,2,2, L"局内实时改写难度规则 (轻松/零费)", L"局內即時改寫難度規則",     L"Live Difficulty Rules (Cozy+)",    L"difficulty cozy free rules nd 难度 规则 轻松 物业免费"},

    // ---- Cat 1: 议价顾客 (0=Bargain, 1=Radar & Law, 2=Summon VIP) ----
    {1,0,3, L"议价必成 & 永不翻脸离开",      L"議價必成 & 永不翻臉離開",      L"Always Win Bargain",               L"bargain win patience yjbc 议价 砍价 必成 耐心 翻脸"},
    {1,0,3, L"顾客无限现金 / 预算",          L"顧客無限現金 / 預算",          L"Infinite Client Cash / Budget",    L"client cash budget wxys 顾客 现金 预算 无限"},
    {1,0,3, L"土豪冤大头潮 (3x买/0.1x卖)",   L"土豪冤大頭潮 (3x買/0.1x賣)",   L"Rich Whale Mode",                  L"whale rich multiplier th ydt 土豪 冤大头 黑名单"},
    {1,0,3, L"强制收购违禁品",               L"強制收購違禁品",               L"Force Accept Contraband",          L"contraband accept wjp 违禁品 强制收购"},
    {1,0,3, L"防揭穿隐藏缺陷 / 化学欺诈",    L"防揭穿隱藏缺陷 / 化學欺詐",    L"Block Feature / Chem Expose",      L"expose defect chem cheat jc 防揭穿 缺陷 欺诈 假货"},
    {1,0,3, L"一键全买 / 一键全卖",          L"一鍵全買 / 一鍵全賣",          L"Buy All / Sell All Deal",          L"buy sell all qm qm 全买 全卖 交易"},
    {1,0,3, L"顾客预算 ×2",                  L"顧客預算 ×2",                  L"Double Client Budget (x2)",        L"double budget x2 ys 预算翻倍"},
    {1,0,3, L"强制接受零售加价",             L"強制接受零售加價",             L"Force Accept Retail Markup",       L"accept markup jj 接受加价"},
    {1,0,3, L"当前顾客雷达 (真名/来意/悬赏/义体)", L"當前顧客雷達 (真名/來意/懸賞/義體)", L"Live Client Intel & Radar", L"radar intent reward wanted aug ld 雷达 情报 来意 悬赏 义体 真名 卧底"},

    {1,1,4, L"唤下一位顾客 / 无条件请走",    L"喚下一位顧客 / 無條件請走",    L"Call Next / Force Dismiss Client", L"next dismiss client gk 下一位 请走 赶走 顾客"},
    {1,1,4, L"屏蔽顾客举报与证据累积",       L"屏蔽顧客舉報與證據累積",       L"Block Client Reports",             L"report evidence jb 举报 证据 屏蔽"},
    {1,1,4, L"霰弹枪法外狂徒 (全员可开枪)",  L"霰彈槍法外狂徒 (全員可開槍)",  L"Outlaw Mode (All Shootable)",      L"shotgun outlaw shoot gun kt 霰弹枪 开枪 法外狂徒 持枪"},
    {1,1,4, L"开枪必算活捉领赏金",           L"開槍必算活捉領賞金",           L"Shot Counts as Capture",           L"capture bounty hz 活捉 赏金"},
    {1,1,4, L"标记当前顾客义体已扫描",       L"標記當前顧客義體已掃描",       L"Mark Aug Scanned",                 L"aug scan sm 义体 扫描"},
    {1,1,4, L"顾客字典 / 唤客换皮窗",        L"顧客字典 / 喚客換皮窗",        L"Customer Dict Viewer",             L"customer dict viewer zd 顾客字典 换皮"},

    {1,2,5, L"召唤彩蛋传奇 VIP (CSGO/乔治奥/游客)", L"召喚彩蛋傳奇 VIP",        L"Summon VIP / Legend Clients",      L"summon vip csgo case georgio foodie rev gun zh 召唤 传奇 开箱 乔治奥 游客 军需官 枪械"},
    {1,2,5, L"召唤 5 大赏金通缉犯 (Wanted #1~5)",   L"召喚 5 大賞金通緝犯",     L"Summon Wanted Bounties #1-#5",     L"wanted bounty summon tjf 通缉 通缉犯 赏金 召唤"},
    {1,2,5, L"召唤紧缺扫货土豪 (武器/医疗/食品/材料)", L"召喚緊缺掃貨土豪",       L"Summon Shortage Buyers",           L"shortage buyer jq 紧缺 扫货 武器 医疗 违禁 食品 材料"},
    {1,2,5, L"召唤清仓白菜供应商",           L"召喚清倉白菜供應商",           L"Summon Surplus Sellers",           L"surplus seller qc 清仓 白菜 供应商 低价 甩卖"},
    {1,2,5, L"随机召来上层富裕土豪 (UL)",    L"隨機召來上層富裕土豪 (UL)",    L"Summon Random Wealthy UL Client",  L"wealthy ul upper summon fh 上层 富裕 土豪"},
    {1,2,5, L"强制吸引富裕阶层客流 (≥700)",  L"強制吸引富裕階層客流 (≥700)",  L"Lock Wealthy Traffic (>=700)",     L"wealthy traffic attract kl 富裕客流 高阶 吸引力"},

    // ---- Cat 2: 物品工坊 (0=Store Batch, 1=Live Editor, 2=Spawner) ----
    {2,0,6, L"一键极品满修并洗白全店 (14品类)", L"一鍵極品滿修並洗白全店",     L"Best-Quality Repair & Launder All",L"best quality repair launder all jp mx xb 极品 满修 洗白 全品类"},
    {2,0,6, L"一键全店深度鉴定",             L"一鍵全店深度鑑定",             L"Appraise All Store Items",         L"appraise all jd 鉴定 词条 隐藏"},
    {2,0,6, L"一键全店洗白赃物 (热度归零)",  L"一鍵全店洗白贓物 (熱度歸零)",  L"Launder All Stolen Items",         L"launder stolen heat xb zw 洗白 赃物 热度"},
    {2,0,6, L"移除全店违禁 / 限制品标签",    L"移除全店違禁 / 限制品標籤",    L"Strip Contraband / Restricted",    L"strip contraband restricted wj 移除 违禁 限制"},
    {2,0,6, L"全店假烟/邮票/针剂洗为正品",   L"全店假菸/郵票/針劑洗為正品",   L"Set All Inspectables Genuine",     L"genuine fake cig stamp injector zp 正品 假烟 邮票 针剂 洗真"},
    {2,0,6, L"全店满耐久 & 耗材满次数",      L"全店滿耐久 & 耗材滿次數",      L"Max Durability & Uses All",        L"durability use count nj 耐久 次数 耗材"},
    {2,0,6, L"全店可陈化物品瞬间 +10 天",    L"全店可陳化物品瞬間 +10 天",    L"Instant Age All (+10d)",           L"age wine aging ch 陈化 熟成"},
    {2,0,6, L"全自动管家 (定时鉴定+洗白)",   L"全自動管家 (定時鑑定+洗白)",   L"Auto Appraise & Launder Pilot",    L"auto appraise launder gj 自动 管家 定时"},
    {2,0,6, L"有限使用次数道具自动补满",     L"有限使用次數道具自動補滿",     L"Auto-Refill Limited Uses",         L"use count refill auto bm 自动补满 有限次数 无限次"},
    {2,0,6, L"全店刮刮乐改为三连超级大奖",   L"全店刮刮樂改為三連超級大獎",   L"All Scratchers -> Jackpot",        L"scratcher jackpot ggl 刮刮乐 大奖"},
    {2,0,6, L"全店彩票改写为当期头奖号",     L"全店彩券改寫為當期頭獎號",     L"All Lottery -> Winning #",         L"lottery ticket win cp 彩票 头奖 中奖"},
    {2,0,6, L"主背包自动网格整理",           L"主背包自動網格整理",           L"Auto-Sort Main Inventory",         L"sort inventory bag zl 整理 背包 网格"},
    {2,0,6, L"解锁全店加密 / 上锁容器",      L"解鎖全店加密 / 上鎖容器",      L"Unlock All Containers",            L"unlock container lock js 解锁 容器 加密 箱子"},
    {2,0,6, L"主背包网格扩容至 24×14",       L"主背包網格擴容至 24×14",       L"Expand Main Bag (24x14)",          L"expand inventory bag size kr 扩容 背包 格子 24x14"},
    {2,0,6, L"按底价重估库存 (×2/×5/×10/×1)",L"按底價重估庫存 (×2/×5/×10/×1)",L"Revalue From Base Price",          L"revalue price x2 x5 x10 cg 重估 估值 底价 倍率"},
    {2,0,6, L"全套鉴定工具包 (5件)",         L"全套鑑定工具包 (5件)",         L"Appraisal Tool Kit (5)",           L"kit appraisal scanner tzb 套装 鉴定工具包 扫描仪"},
    {2,0,6, L"全自动养鼠产线包 (6件)",       L"全自動養鼠產線包 (6件)",       L"Rat Ranch Starter Kit (6)",        L"kit rat ranch cage laoshu ys 养鼠 产线包 老鼠 鼠笼 套装"},
    {2,0,6, L"10 台机器成就包",              L"10 台機器成就包",              L"10 Machines Achievement Kit",      L"kit machines achievement jq 机器包 成就 水培 打印机"},
    {2,0,6, L"10 张食品券补给包",            L"10 張食品券補給包",            L"10 Food Stamps Kit",               L"kit food stamp spq 食品券 补给包"},

    {2,1,7, L"锁定单件物品 (GC Pin 追踪编辑)", L"鎖定單件物品 (GC Pin)",       L"Pin & Track Live Single Item",     L"pin track item edit dj 单件 锁定 追踪 编辑 悬停"},
    {2,1,7, L"单件改价 / 改堆叠数量 / 改名", L"單件改價 / 改堆疊數量 / 改名", L"Edit Item Value / Count / Name",   L"value count rename item gj gm 改价 数量 堆叠 改名"},
    {2,1,7, L"物品缩成 1×1 迷你格",          L"物品縮成 1×1 迷你格",          L"Shrink Item to 1x1",               L"shrink 1x1 size mini sx 缩小 1x1 迷你格"},
    {2,1,7, L"原地复制单件物品",             L"原地複製單件物品",             L"Clone / Duplicate Item",           L"clone duplicate copy fz 复制 克隆 原地复制"},
    {2,1,7, L"单件一键极品满配",             L"單件一鍵極品滿配",             L"Apply Best Quality (Single)",      L"best quality single jp 极品 满配 单件"},
    {2,1,7, L"黑客密钥卡充能",               L"駭客密鑰卡充能",               L"Charge Hacked Keycard",            L"keycard hacked charge myk 黑客 密钥卡 充能"},
    {2,1,7, L"放大镜真伪 X 光透视 / 秒拆穿", L"放大鏡真偽 X 光透視 / 秒拆穿", L"Magnifier X-Ray & Confront Win",   L"magnifier xray inspect confront fdj ts 放大镜 透视 X光 破绽 拆穿 假货"},

    {2,2,8, L"全图鉴刷物器 (615+物品搜索)",  L"全圖鑑刷物器 (615+物品搜尋)",  L"Item Spawner (615+ Catalog)",      L"spawn item catalog sw pinyin py 刷物 图鉴 生成 物品 拼音 首字母"},
    {2,2,8, L"刷物落点 / 三档品质选择",      L"刷物落點 / 三檔品質選擇",      L"Spawn Target & Quality Tier",      L"spawn front back bag quality ld pz 落点 前柜台 后桌面 品质"},
    {2,2,8, L"博彩暴富三件套礼包",           L"博彩暴富三件套禮包",           L"Gambler's Pack (Coin + Luck)",     L"gambler pack coin luck bc lb 博彩 暴富 硬币 幸运药水 礼包"},
    {2,2,8, L"绝版满品未拥有磁带盲盒",       L"絕版滿品未擁有磁帶盲盒",       L"Unowned Pristine Cassette",        L"cassette tape cd mh 磁带 盲盒 绝版"},

    // ---- Cat 3: 治安派系 (0=Security, 1=Reputation) ----
    {3,0,9, L"一键清空犯罪记录与全部证据",   L"一鍵清空犯罪記錄與全部證據",   L"Clear Crime & Evidence",           L"crime evidence clear qz 犯罪 证据 清罪"},
    {3,0,9, L"永久免搜查 (锁999天/消警报)",  L"永久免搜查 (鎖999天/消警報)",  L"Permanent No Inspection",          L"inspection alarm sc 免搜查 警报 巡警"},
    {3,0,9, L"清除错标欺诈 / 拆除炸弹",      L"清除錯標欺詐 / 拆除炸彈",      L"Clear Mislabels / Disarm Bombs",   L"mislabel bomb lou zd 错标 欺诈 炸弹 拆弹"},
    {3,0,9, L"太空站大事件激活台 (9大事件)", L"太空站大事件啟動台",           L"Station Event Console (9 Events)", L"event lottery pirate blockade marine sj 事件 彩票 海盗 封锁 陆战队 宝藏 净水 假药"},
    {3,0,9, L"清除活跃事件 / 触发市场事件",  L"清除活躍事件 / 觸發市場事件",  L"Clear / Trigger Market Events",    L"clear events shortage scsj 清除事件 紧缺"},
    {3,0,9, L"星站秩序/客流/幸福拉满",       L"星站秩序/客流/幸福拉滿",       L"Max Station Harmony",              L"station order traffic happiness hx 秩序 客流 幸福 星站"},
    {3,0,9, L"派系暗战指数控制",             L"派系暗戰指數控制",             L"Faction Ops & Unrest Control",     L"ops unrest friendly rev sec bm 暗战 动荡 友好"},

    {3,1,10, L"全派系声望拉满 (200)",        L"全派系聲望拉滿 (200)",         L"Max All Faction Reputation (200)", L"reputation faction max sw px 声望 派系 拉满 200"},
    {3,1,10, L"锁定声望不掉",                L"鎖定聲望不掉",                 L"Lock No Reputation Loss",          L"no rep loss lock sbd 声望不掉 锁声望"},
    {3,1,10, L"解锁全部派系专长 (Perks)",    L"解鎖全部派系專長",             L"Unlock All Faction Perks",         L"perk unlock zc 专长 特权 解锁"},
    {3,1,10, L"鉴定师满级清黑名单",          L"鑑定師滿級清黑名單",           L"Max Appraiser & Clear Blacklist",  L"appraiser blacklist jds 鉴定师 满级 黑名单"},
    {3,1,10, L"退出卡特尔 / 思维重编程",     L"退出卡特爾 / 思維重編程",      L"Exit Cartel / Mind Reprogrammer",  L"cartel mind reprogram kt sw 卡特尔 退出 思维 重编程 特质"},

    // ---- Cat 4: 生产战斗 (0=Bio & Farm, 1=Tech & Gun, 2=Health/Raid) ----
    {4,0,11, L"全店储水去污灌满 100% 纯水",  L"全店儲水去污灌滿 100% 純水",   L"Fill All Pure Water (100%)",       L"water pure tank cs 纯水 净水 去污"},
    {4,0,11, L"免费扩容全店水箱",            L"免費擴容全店水箱",             L"Upgrade Water Tanks",              L"water tank upgrade sx 水箱 扩容"},
    {4,0,11, L"水培作物快进秒熟",            L"水培作物快進秒熟",             L"Instant Mature Hydroponic Crops",  L"hydroponic crop mature sp 水培 作物 秒熟 种植"},
    {4,0,11, L"种子去热值 / DNA盘 +50次",    L"種子去熱值 / DNA盤 +50次",     L"Seed Heat 0 / DNA Disk +50 Uses",  L"seed heat dna disk zz 种子 热值 dna 磁盘"},
    {4,0,11, L"鱼群满健康 & 鱼卵受精",       L"魚群滿健康 & 魚卵受精",        L"Heal & Fertilize All Fish",        L"fish aquaculture egg yq 鱼 水产 鱼卵 受精"},
    {4,0,11, L"动物笼满耐久防逃逸 & 扩容",   L"動物籠滿耐久防逃逸 & 擴容",    L"Repair & Upgrade Animal Cages",    L"cage repair upgrade dwl 动物笼 鼠笼 扩容"},
    {4,0,11, L"全部酿酒发酵瞬间完成",        L"全部釀酒發酵瞬間完成",         L"Finish Wine Fermentation",         L"wine ferment nj 酿酒 发酵 酒液"},
    {4,0,11, L"畜牧超级种王 (催熟+满基因)",  L"畜牧超級種王 (催熟+滿基因)",   L"Mature & Max Animal Genetics",     L"rat animal genetic mature laoshu ys jy 老鼠 养鼠 催熟 基因 种王 畜牧"},
    {4,0,11, L"养鼠健康与免朊病毒守护",      L"養鼠健康與免朊病毒守護",       L"Rat Ranch & Prion Immunity Guard", L"rat prion disease guard laoshu rbd 养鼠 老鼠 朊病毒 疾病 守护"},
    {4,0,11, L"全自动产线管家 (机器+电池)",  L"全自動產線管家 (機器+電池)",   L"Auto Machines & Batteries",        L"auto machine battery cx 自动 产线 管家 机器 电池"},

    {4,1,12, L"化学品提纯至实验室级",        L"化學品提純至實驗室級",         L"Purify All Chem (Lab Pure)",       L"chem purity lab hx 化学 提纯 实验室"},
    {4,1,12, L"金属锭升至完美纯度",          L"金屬錠升至完美純度",           L"Set All Ingots Perfect",           L"ingot purity jsd 金属锭 冶炼 纯度 完美"},
    {4,1,12, L"全店加工机器一键秒成",        L"全店加工機器一鍵秒成",         L"Finish All Processing Machines",   L"machine finish instant jq 机器 秒成 加工"},
    {4,1,12, L"全部电池与超科技电池满电",    L"全部電池與超科技電池滿電",     L"Charge All Batteries Full",        L"battery power charge dc 电池 满电 能量 超科技"},
    {4,1,12, L"涡轮超频器立即就绪",          L"渦輪超頻器立即就緒",           L"Ready All Turbo Boosters",         L"turbo booster wl 涡轮 超频"},
    {4,1,12, L"冰箱扩容 & 饮品附加冰镇",     L"冰箱擴容 & 飲品附加冰鎮",      L"Upgrade Fridge & Chill Drinks",    L"fridge chill bx 冰箱 扩容 冰镇"},
    {4,1,12, L"全店模块芯片属性 ×3",         L"全店模組晶片屬性 ×3",          L"Boost All Modules x3",             L"module chip x3 mk 模块 芯片 增强"},
    {4,1,12, L"修好全部维修订单枪械",        L"修好全部維修訂單槍械",         L"Repair All Service Guns",          L"gun service repair qx 枪械 维修 订单"},
    {4,1,12, L"解除残破机器防拆装置",        L"解除殘破機器防拆裝置",         L"Disarm Ruined Anti-Tamper",        L"ruined tamper disarm fc 残破 机器 防拆"},
    {4,1,12, L"打开原生枪械改装编辑器",      L"打開原生槍械改裝編輯器",       L"Open Native GunModEditor",         L"gun mod editor gq 枪械 改装 编辑器"},

    {4,2,13, L"主角一键全愈 (伤/瘾/哨兵)",   L"主角一鍵全癒 (傷/癮/哨兵)",    L"Heal Wounds / Addiction / Sentinel",L"heal wound addiction sentinel zl 治疗 外伤 成瘾 戒瘾 哨兵"},
    {4,2,13, L"永久健康锁定",                L"永久健康鎖定",                 L"Lock Healthy State",               L"lock healthy jk 健康锁定 永久健康"},
    {4,2,13, L"幸运值 & 幸运药水天数拉满",   L"幸運值 & 幸運藥水天數拉滿",    L"Max Luck & Liquid Luck Days",      L"luck liquid xy 幸运 幸运药水"},
    {4,2,13, L"雇员全复活 / 远征秒完成",     L"僱員全復活 / 遠征秒完成",      L"Revive Hirelings / Finish Exp",    L"hireling revive expedition gy yz 雇员 复活 远征"},
    {4,2,13, L"己方全员无敌 (锁满血/士气)",  L"己方全員無敵 (鎖滿血/士氣)",   L"Party God Mode",                   L"god mode hp morale wd 无敌 满血 士气 战斗"},
    {4,2,13, L"战斗无限行动点 / 补满 99 AP", L"戰鬥無限行動點 / 補滿 99 AP",  L"Infinite Action Points (99 AP)",   L"ap action points xdd 行动点 无限AP"},
    {4,2,13, L"一键秒杀全部敌方单位",        L"一鍵秒殺全部敵方單位",         L"Kill All Enemies",                 L"kill enemy one shot ms 秒杀 敌人 敌方"},
    {4,2,13, L"飞船船体一键满修",            L"飛船船體一鍵滿修",             L"Full Repair Ship Hull",            L"ship hull repair fc 飞船 船体 满修"},

    // ---- Cat 5: 调试系统 (0=Dev & Fun, 1=Hotkeys, 2=Config) ----
    {5,0,14, L"原生 DevMode 开关",           L"原生 DevMode 開關",            L"Toggle Native DevMode",            L"devmode debug dev 开发者 调试模式"},
    {5,0,14, L"游戏主调试 / 剧情 / Mod 面板",L"遊戲主調試 / 劇情 / Mod 面板", L"Debug / Story / Mod Panels",       L"debug panel story mod ts 调试面板 剧情"},
    {5,0,14, L"原生刷物器 (含图标)",         L"原生刷物器 (含圖示)",          L"Open Native Item Spawner",         L"native spawner icon yssw 原生刷物器 图标"},
    {5,0,14, L"贴图字典 / 顾客字典窗",       L"貼圖字典 / 顧客字典窗",        L"Sprite / Customer Dict Viewer",    L"sprite dict viewer tt 贴图 字典"},
    {5,0,14, L"夜生活事件沙盒面板",          L"夜生活事件沙盒面板",           L"Afterhour Events Panel",           L"afterhour night panel ysh 夜生活 沙盒"},
    {5,0,14, L"假新闻 / 海报编辑器",         L"假新聞 / 海報編輯器",          L"Paper / Poster Editor",            L"paper poster editor hb 新闻 海报 编辑器"},
    {5,0,14, L"触发隐藏储藏点发现",          L"觸發隱藏儲藏點發現",           L"Find Hidden Stash",                L"stash hidden yc 隐藏 储藏点 藏匿"},
    {5,0,14, L"结局预览 (买断 / 被捕)",      L"結局預覽 (買斷 / 被捕)",       L"Preview Endings (Buyout/Arrest)",  L"ending buyout arrest jj 结局 预览 买断 被捕"},

    {5,1,15, L"自定义全局快捷键 (8项)",      L"自訂全域快捷鍵 (8項)",         L"Custom Global Hotkeys",            L"hotkey keybind kjj 快捷键 热键 绑定"},

    {5,2,16, L"配置保存/读取/重置/删除",     L"設定儲存/讀取/重設/刪除",      L"Config Save / Load / Reset / Del", L"config ini save load reset pz 配置 保存 读取 重置 删除"},
    {5,2,16, L"运行诊断 (Mono/异常/帧计数)", L"執行診斷 (Mono/異常/幀計數)",  L"Runtime Diagnostics",              L"diagnostics log exc zd 诊断 日志 异常"},
    {5,2,16, L"安全卸载修改器 (END)",        L"安全卸載修改器 (END)",         L"Safe Unload Mod (END)",            L"unload exit end xz 卸载 安全卸载 退出"},
    {5,2,16, L"场景一键预设 (保肝/大亨/还原)", L"場景一鍵預設 (保肝/大亨/還原)",L"Quick Presets (Cozy/Tycoon/Reset)",L"preset cozy tycoon reset ys 预设 保肝 大亨 全部关闭"},
};

inline constexpr size_t kFeatureIndexCount = sizeof(kFeatureIndex) / sizeof(kFeatureIndex[0]);

inline const wchar_t* FeatureTitle(const FeatureEntry& e, int lang) {
    if (lang == 1) return e.titleTC;
    if (lang == 2) return e.titleEN;
    return e.titleSC;
}

inline std::wstring FsLower(const std::wstring& s) {
    std::wstring out = s;
    for (wchar_t& ch : out) ch = (wchar_t)towlower(ch);
    return out;
}

inline bool FsIsAsciiWordChar(wchar_t c) {
    return (c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') || c == L'+' || c == L'_';
}

// Fast bounded Levenshtein distance (<= 1 check for ASCII typo tolerance)
inline bool FsEditDistLe1(const std::wstring& a, const std::wstring& b) {
    size_t la = a.size(), lb = b.size();
    if (la > lb + 1 || lb > la + 1) return false;
    size_t i = 0, j = 0, diff = 0;
    while (i < la && j < lb) {
        if (a[i] == b[j]) { i++; j++; continue; }
        if (++diff > 1) return false;
        if (la > lb) i++;
        else if (lb > la) j++;
        else { i++; j++; }
    }
    if (i < la || j < lb) diff++;
    return diff <= 1;
}

// Ordered subsequence fuzzy match returning score (>0) or 0 if too loose
inline int FsSubsequenceScore(const std::wstring& pat, const std::wstring& txt) {
    if (pat.size() < 2 || pat.size() > txt.size()) return 0;
    size_t pi = 0, first = std::wstring::npos, last = 0, prev = std::wstring::npos;
    int consec = 0, bonus = 0;
    for (size_t ti = 0; ti < txt.size() && pi < pat.size(); ++ti) {
        if (txt[ti] == pat[pi]) {
            if (first == std::wstring::npos) first = ti;
            last = ti;
            if (prev != std::wstring::npos && ti == prev + 1) {
                consec++;
                bonus += 18;
            } else {
                consec = 0;
            }
            if (ti == 0 || txt[ti - 1] == L' ' || txt[ti - 1] == L'/' || txt[ti - 1] == L'(') bonus += 16;
            prev = ti;
            pi++;
        }
    }
    if (pi != pat.size()) return 0;
    size_t span = (last - first + 1);
    // Reject overly scattered noise matches (e.g. matching across an entire long sentence)
    if (span > pat.size() * 4 + 4) return 0;
    int gapPenalty = (int)(span - pat.size()) * 6;
    int sc = 130 + bonus - gapPenalty;
    return std::max(60, std::min(220, sc));
}

inline int ScoreTokenAgainstEntry(const std::wstring& tok, const FeatureEntry& e, int uiLang) {
    std::wstring curT = FsLower(FeatureTitle(e, uiLang));
    std::wstring tSC = FsLower(e.titleSC);
    std::wstring tTC = FsLower(e.titleTC);
    std::wstring tEN = FsLower(e.titleEN);
    std::wstring kw  = FsLower(e.keywords);

    int best = 0;
    // 1. Exact title match
    if (curT == tok || tSC == tok || tTC == tok || tEN == tok) return 1000;

    // 2. Title prefix / substring match
    if (curT.rfind(tok, 0) == 0) best = std::max(best, 620);
    else {
        size_t pos = curT.find(tok);
        if (pos != std::wstring::npos) {
            int posBonus = std::max(0, 60 - (int)pos * 3);
            best = std::max(best, 420 + posBonus);
        }
    }

    // 3. Cross-language title substring
    if (best < 400) {
        if (tSC.find(tok) != std::wstring::npos || tTC.find(tok) != std::wstring::npos || tEN.find(tok) != std::wstring::npos) {
            best = std::max(best, 340);
        }
    }

    // 4. Keyword word prefix / exact / substring / ASCII typo tolerance
    bool tokAscii = !tok.empty();
    for (wchar_t c : tok) if (c >= 128) { tokAscii = false; break; }

    size_t p = 0;
    while (p < kw.size()) {
        while (p < kw.size() && (kw[p] == L' ' || kw[p] == L'/')) p++;
        size_t s = p;
        while (p < kw.size() && kw[p] != L' ' && kw[p] != L'/') p++;
        if (p > s) {
            std::wstring word = kw.substr(s, p - s);
            if (word == tok) best = std::max(best, 380);
            else if (word.rfind(tok, 0) == 0) best = std::max(best, 320);
            else if (word.find(tok) != std::wstring::npos) best = std::max(best, 260);
            else if (tokAscii && tok.size() >= 4 && FsEditDistLe1(tok, word)) {
                best = std::max(best, 140);
            }
        }
    }

    // 5. Ordered fuzzy subsequence fallback
    if (best < 220) {
        int fz = FsSubsequenceScore(tok, curT);
        if (fz == 0 && curT != tSC) fz = FsSubsequenceScore(tok, tSC);
        if (fz == 0 && curT != tEN) fz = FsSubsequenceScore(tok, tEN);
        if (fz > best) best = fz;
    }

    return best;
}

inline std::vector<FeatureHit> SearchFeatures(const std::wstring& rawQuery, int uiLang) {
    std::vector<FeatureHit> hits;
    std::wstring q = FsLower(rawQuery);
    // Split on whitespace
    std::vector<std::wstring> tokens;
    size_t p = 0;
    while (p < q.size()) {
        while (p < q.size() && iswspace(q[p])) p++;
        size_t s = p;
        while (p < q.size() && !iswspace(q[p])) p++;
        if (p > s) tokens.push_back(q.substr(s, p - s));
    }
    if (tokens.empty()) return hits;

    for (size_t i = 0; i < kFeatureIndexCount; ++i) {
        const auto& e = kFeatureIndex[i];
        int total = 0;
        bool ok = true;
        for (const auto& tok : tokens) {
            int sc = ScoreTokenAgainstEntry(tok, e, uiLang);
            if (sc <= 0) { ok = false; break; }
            total += sc;
        }
        if (ok) hits.push_back({ &e, total });
    }
    std::stable_sort(hits.begin(), hits.end(), [](const FeatureHit& a, const FeatureHit& b) {
        return a.score > b.score;
    });
    return hits;
}

} // namespace sk_mod
