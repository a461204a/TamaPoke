# TamaPoke（繁體中文版）

[![網頁一鍵安裝](https://img.shields.io/badge/網頁安裝-Chrome%20%2F%20Edge-FF6B00?logo=googlechrome&logoColor=white)](https://a461204a.github.io/TamaPoke/web/)
[![MakerWorld 3D 外殼](https://img.shields.io/badge/MakerWorld-3D%20列印外殼-00AE42?logo=bambulab&logoColor=white)](https://makerworld.com/zh/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)
![開發板](https://img.shields.io/badge/board-ESP32--S3%20round%20AMOLED-E7352C?logo=espressif&logoColor=white)
![韌體版本](https://img.shields.io/badge/firmware-v3.11.7-8A2BE2)
![授權](https://img.shields.io/badge/code-MIT%20%2F%20CC%20BY--NC--SA-blue)
![介面語言](https://img.shields.io/badge/languages-7%20(含繁體中文)-FFCB05)
[![Stars](https://img.shields.io/github/stars/a461204a/TamaPoke?style=flat&logo=github&color=yellow)](https://github.com/a461204a/TamaPoke/stargazers)

一款專為 **Waveshare ESP32-S3-Touch-AMOLED-1.75**（圓形 466×466 AMOLED、QSPI 介面 CO5300 驅動、I2C 介面 CST9217 觸控）打造的寶可夢電子雞。完整收錄 **關都～阿羅拉共 809 隻寶可夢**（含異色），你可以孵蛋、培育、進化、訓練、挑戰 7 大地區道館與四天王、透過 ESP-NOW 連線對戰，並以**完整繁體中文介面**遊玩！

> ### 🙏 原作與分支致謝
>
> - **原創作者**：[**socquique/TamaPoke**](https://github.com/socquique/TamaPoke)（**Quique Tortosa**）——打造了最初的 TamaPoke 韌體、PMD 精靈圖管線、多語系 UI、ES8311 音效、3D 列印寶貝球外殼與網頁安裝器。喜歡這個專案的話，請一定要去給[**原版倉庫點顆星**](https://github.com/socquique/TamaPoke)！
> - **上游擴充分支**：[**DylanPDao/TamaPoke**](https://github.com/DylanPDao/TamaPoke)——在原版基礎上大幅擴充至 809 隻寶可夢、7 大地區道館與聯盟、回合制招式對戰、隊伍／箱子系統、ESP-NOW 連線對戰與 Game Boy 合成器配樂。
> - **本分支（`a461204a/TamaPoke`）新增內容**：
>   - 🇹🇼 **完整繁體中文在地化**：178 條 UI 字串、8 枚獎牌、809 隻官方繁中寶可夢名稱、89 個招式、18 種屬性、7 大地區與 91 位訓練家／道館城鎮名稱，內建精簡點陣字型（`zh_font.h`，僅 57.9 KB），且在首次開機畫面即可切換語言。
>   - 🔋 **同步原版 `v1.6`～`v1.25` 適用標準 1.75 板的全部修復與省電升級**：停止開機自動格式化 microSD（改為網頁安裝器確認後執行）、LiPo 放電曲線平滑與電量 `%` 顯示、低於 `3.30V` 自動存檔安全關機、Light Sleep 省電、短按 PWR 關螢幕口袋防誤觸、三段螢幕亮度切換、擴大機防吞短音效，以及選配的時區／Wi-Fi NTP／藍牙校時。
>   - 🌐 **一鍵繁體中文網頁安裝器**：直接於瀏覽器完成韌體燒錄與 7 大地區精靈圖包傳輸，免安裝 Arduino IDE。

> **個人非商業同人專案。** 原始碼沿用上游 MIT 與 CC BY-NC-SA 4.0（非商業、相同方式分享）條款；精靈圖取自 PMD SpriteCollab（CC BY-NC，寶可夢版權歸 Nintendo / Game Freak / The Pokémon Company 所有）；3D 外殼為 CC BY-NC-SA。詳見 **[授權條款](#授權條款)** 與 **[致謝名單](#致謝名單)**。

🔴 **3D 列印寶貝球外殼與列印配置 → [前往 MakerWorld](https://makerworld.com/zh/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)** · 瀏覽器一鍵燒錄 → **[繁體中文網頁安裝器](https://a461204a.github.io/TamaPoke/web/)**

---

## 實機畫面預覽

以下畫面皆由桌面模擬器（`tools/emu/tamapoke-emu --lang 6 --shot <名稱>`）直接擷取自真實韌體的 466×466 圓形畫面緩衝區，與實機 AMOLED 顯示效果完全一致。

### 開局起點

| 選擇地區（支援直接切換語言） | 關都御三家 | 城都御三家 |
|---|---|---|
| <img src="docs/screens/region.png" width="240"> | <img src="docs/screens/starter.png" width="240"> | <img src="docs/screens/starterj.png" width="240"> |

新遊戲開局會先讓你選擇遊玩地區（底部按鈕可直接切換 `EN`／`繁中` 等 7 種語言），接著從該地區的 3 隻御三家中挑選第一隻夥伴。你選的地區也會成為後續蛋的預設來源（之後可隨時在蛋畫面的地區膠囊按鈕切換）。已有存檔時不會再次出現開局畫面。

### 日常培育

| 主畫面與電量顯示 | 孵蛋與地區切換 | 寶可夢招式表 |
|---|---|---|
| <img src="docs/screens/main.png" width="240"> | <img src="docs/screens/egg.png" width="240"> | <img src="docs/screens/moves.png" width="240"> |

蛋畫面底部帶有**地區切換膠囊**——可選擇關都、城都、豐緣、神奧、合眾、卡洛斯、阿羅拉或全部。切換地區時會**保留這顆蛋原本抽到的稀有度**並記住各地區對應的結果，無法靠來回切換來洗傳說寶可夢。

### 回合制對戰

| 對戰畫面 | 挑選上場隊伍 | 獲勝與獲得徽章 |
|---|---|---|
| <img src="docs/screens/btlmenu.png" width="240"> | <img src="docs/screens/pick.png" width="240"> | <img src="docs/screens/win.png" width="240"> |

採用真實屬性相剋表（第六世代起，含妖精屬性）、異常狀態與本系加成（STAB）的回合制招式對戰，並即時透過內建 Game Boy 合成器播放經典對戰音樂。

固定傷害招式仍受屬性免疫限制。擊中要害時會忽略攻擊方不利的能力階級和防守方有利的能力階級，灼傷仍會降低物理攻擊。吸血和反作用力依實際扣除的 HP 計算。

### 地區道館與連線對戰

| 選擇挑戰地區 | 城都道館聯盟 | ESP-NOW 連線對戰 |
|---|---|---|
| <img src="docs/screens/gympick.png" width="240"> | <img src="docs/screens/gymsj.png" width="240"> | <img src="docs/screens/lanready.png" width="240"> |

關都、城都、豐緣、神奧、合眾、卡洛斯、阿羅拉 **7 大地區**各有 8 位道館館主／隊長、四天王與冠軍（共 91 位訓練家），皆支援**簡單**與**困難**兩種難度。前幾個世代的隊伍皆以 `pret` 反組譯資料（`pokecrystal`、`pokeemerald`、`pokeplatinum`）核對無誤，可透過 `tools/verify_rosters.py` 重新驗證。

- **徽章進度**會依地區、難度分開保存。地區列表同時顯示簡單與困難的徽章數，深色底代表目前選擇。點進道館後，點上方難度即可切換，重新開機也會記住選擇。
- 道館獲勝時會自動儲存徽章，改完招式也會立即存檔，無須另外操作。取得徽章時會寫入兩份紀錄並讀回確認。若出現「徽章未登錄！請不要關機」，請先保持供電，回主畫面餵食或進行其他會存檔的操作，讓裝置重試。兩份紀錄都在開發板上，無法取代外部備份。
- 若黑屏後自行重啟，請在再次關機前點主畫面頂部名稱 → **設定**，拍下最下方的版本號與紅字。若裝置有偵測到異常，會顯示重啟原因和當時的畫面或步驟，例如 `PANIC/load2` 表示載入對手圖像時發生當機。`WDT`、`IWDT`、`TWDT` 代表看門狗逾時，`BROWNOUT` 代表電壓過低，`?` 代表無法確認當時的步驟。
- **神奧**以《白金》為基準（梅麗莎為第三道館，等級曲線 14/22/26/32/37/41/44/50 較平滑）；**豐緣**同樣以《綠寶石》為基準。
- **合眾**以《黑2／白2》為基準（沒有依版本或御三家變動的館主）。

### 圖鑑收集與訓練家卡

| 選擇圖鑑地區 | 關都圖鑑 | 城都圖鑑 |
|---|---|---|
| <img src="docs/screens/dexpick.png" width="240"> | <img src="docs/screens/gallery.png" width="240"> | <img src="docs/screens/gallery2.png" width="240"> |

| 訓練家卡片 | 城都徽章收集 | 電腦箱子 |
|---|---|---|
| <img src="docs/screens/player.png" width="240"> | <img src="docs/screens/player2.png" width="240"> | <img src="docs/screens/box.png" width="240"> |

---

## 目前功能狀態

已於 Waveshare `ESP32-S3-Touch-AMOLED-1.75` 實機完成驗證：

- **809 隻寶可夢＋異色動畫**（從 microSD 載入 PMD SpriteCollab 動態精靈圖）
- **完整生命週期**：依稀有度抽蛋 → 育成與互動 → 進化 → 告別／放生／離家出走（皆有互動確認）
- **隊伍（6 格）與電腦箱子（18 格）**、**回合制招式對戰**、**7 大地區 91 位道館／四天王／冠軍挑戰**、**雙機 ESP-NOW 連線對戰**
- **圖鑑與徽章收藏**、**個體值（IV）與訓練系統**、**連續照顧天數／親密度／8 枚獎牌／自訂暱稱**
- **屬性棲地＋即時日夜背景**、拋球小遊戲、反應測試、沙袋訓練、泡泡洗澡動畫
- **硬體與電源整合**：PCF85063 離線計時 RTC、AXP2101 LiPo 放電曲線電量 `%` 顯示與 `3.30V` 低電量自動存檔關機、Light Sleep 省電、防烙印與三段螢幕亮度、短按 PWR 關螢幕口袋防誤觸
- **音效與多語系**：ES8311＋NS4150B 喇叭輸出、Game Boy 合成器音樂、**7 種介面語言（含完整繁體中文）**、選配 Wi-Fi NTP／BLE 校時與時區設定，以及**一鍵網頁安裝器**

---

## 遊戲機制手冊（實碼數值）

以下數值皆直接對應韌體程式碼，方便查詢培育與對戰規則。

### 時間與升級
- **現實 1 分鐘 = 遊戲 1 分鐘**。每過 **1 小時** 固定升 **+1 等**。升級完全看時間——好好照顧不會加速升級，但**疏於照顧會延後進化**。
- **等級上限為 Lv.100**（需 4 天 3 小時）。培育滿 **3 天（Lv.73）** 且為最終型態時會主動出現「告別」選項，但**不是強制期限**——你可以選擇留在一起繼續練到 Lv.100，拒絕後隔天會再詢問。
- **關機也會繼續長大**：硬體 RTC 持續計時，重新開機時最多可補算 **2 週** 的離線時間。

### 四項狀態值（0～100）
四項需求為：**飽食（FOOD）**、**快樂（JOY）**、**體力（ENE）**、**衛生（HYG）**，初始值為 `80 / 80 / 80 / 100`。清醒時每分鐘衰減：

| 數值 | 每分鐘變化 | 備註 |
|---|---|---|
| 飽食（FOOD） | −2 | |
| 體力（ENE） | −1 | 過重時（體重 > 50）額外 −1 |
| 衛生（HYG） | −1 | 畫面上**每多 1 坨便便額外 −4**（最多 3 坨） |
| 快樂（JOY） | −1 | 飽食 < 30 額外 **−2**；衛生 < 30 額外 **−2** |

- 飽食 > 40 時每分鐘約有 **15%** 機率便便，便便會讓衛生急速下降。
- **照顧失誤（Care slip-up）**：任一數值掉到 **≤ 10** 即計一次失誤。兩次失誤至少間隔 **60 分鐘**，睡眠和離線時間也會計入冷卻，期間不會新增失誤。每次失誤會讓**進化延後 1 等**並降低親密度。

### 互動指令
- 🍎 **樹果**（3 種口味）：飽食 +25。每隻寶可夢有**隱藏最愛口味** → 吃對了飽食 +35、快樂 +10、顯示愛心、增加親密度並記錄在圖鑑／資料頁。
- 🍬 **糖果**：飽食 +10、快樂 +12，但 **體重 +12**（過重會讓體力掉更快）。
- ⚽ **拋球小遊戲**：**快樂 +5，每成功接回一次再 +2**（上限 +35），消耗體力並減輕體重；屬於純娛樂與訓練防禦用途，提早離開仍保留已獲得分數。
- 🎯 **反應測試**：點擊出現後逐漸縮小的目標，用來訓練 **速度（SPD）**，越後面時間窗口越短。
- 🥊 **沙袋訓練**：用來訓練 **攻擊（ATK）**（約打 4 下 +1 點，單次上限 +18），會消耗體力。
- 🫧 **洗澡**：清除所有便便，衛生直接補滿至 100。
- 👆 **摸頭**：輕點寶可夢本體 → 快樂 +5 並提升親密度。
- 🌙 **睡覺**：休息恢復狀態——體力 **+6／分鐘**，其餘需求衰減速度降至約 **1/4** 且有保底（飽食 30／快樂 35／衛生 45）；睡覺時不會便便、不會計失誤、也不會離家出走。
  - **夜間自動入睡**：只要**螢幕關閉且時間介於 00:00～06:00**，寶可夢就會自動睡著，直到你重新點亮螢幕才醒來（每分鐘檢查一次，23:00 放著不動過午夜也會自動入睡）。手動按燈泡讓牠睡覺則優先度最高，會一直睡到你叫醒為止。

### 蛋與孵出機率
- **首次開局**：先選地區，再從該地區 3 隻御三家任選 1 隻。
- **孵蛋**：輕點蛋 **3 次**（或放著等牠自己孵化）。
- 後續每顆蛋會先抽**稀有度階層**（從各基礎型態池中抽取）：

| 稀有度 | 基礎機率 | 好好告別後（祝福） |
|---|---|---|
| ✨ 傳說（Legendary） | 約 3%\* | 約 10% |
| 🔵 稀有（Rare） | 約 27% | 約 45% |
| ⚪ 普通（Common） | 其餘機率 | 其餘機率 |

  \* 傳說寶可夢需在**圖鑑登錄 ≥ 25 隻**後才會開始出現。
- 較高的**連續照顧天數**與**親密度**會進一步提高稀有／傳說機率。
- 好好**告別**會**祝福**下一顆蛋；**離家出走**則會**詛咒**下一顆蛋（強制出普通種）。
- 同階層內會優先傾向尚未完成進化鏈的寶可夢，方便收集全圖鑑。
- **異色（Shiny）**：基礎機率 **1 / 48**（告別後提升為 **1 / 24**），隨連續天數與親密度最高可達 **1 / 8**，圖鑑會分別記錄一般與異色。
- 每隻孵出時都會隨機產生專屬 **個體值（IV）**，獨一無二。

### 進化機制
- **支援跨世代進化**：例如大嘴蝠 → 叉字蝠、大岩蛇 → 大鋼蛇、吉利蛋 → 幸福蛋、海刺龍 → 刺龍王、飛天螳螂 → 巨鉗螳螂、多邊獸 → 多邊獸Ⅱ 等皆已串聯（親密進化約 Lv.25、通訊進化約 Lv.40）。
- **觸發條件**：**等級 ≥ 進化等級**（多數基礎型態約 Lv.16、進化石約 Lv.30、通訊約 Lv.40）且當下**四項狀態皆 ≥ 40**、非睡眠中。
- **不會自動跳過**：達標後畫面會出現紅色進化按鈕，由你**親手點擊見證進化動畫**；也能選擇「維持原貌」，下一等級會再詢問。每次照顧失誤會延後 1 等。
- **伊布八種分支**：會優先往你圖鑑尚未收集到的分支進化（水／雷／火／太陽／月亮／葉／冰／仙子伊布），且僅會提供 microSD 上已安裝精靈圖包的地區分支。

### 隊伍與電腦箱子
- **告別**或**放生**後的寶可夢會**加入隊伍（6 格）**或移入**電腦箱子（18 格）**，永久保留牠的物種、暱稱、異色、個體值、訓練值、招式與等級（冰封保存，不再老化，隨時可派去打道館或連線對戰）。
- **離家出走**與**提前退休**的寶可夢**不會**進入隊伍或箱子。
- 點擊隊伍或箱子中的任一格可開啟詳細卡：箱子中的寶可夢可按 **移至隊伍** 調度上場，也可按 **放生**（需二次確認）永久釋出空位。

### 三種結局（皆需由你見證或觸發）
- 💛 **告別（Farewell）**：達最終型態且陪伴滿 **3 天** 後出現金色按鈕，觸發後加入隊伍並**祝福下一顆蛋**（可選「留在一起」延後一天）。
- 💔 **離家出走（Runaway）**：四項狀態**全部歸零並持續整整 1 小時**。只要途中照顧一次就會取消；放任離家會**詛咒下一顆蛋**且不入隊。
- 👋 **放生（Release）**：在主畫面長按寶可夢 3 秒可主動放生（中性結局）。

#### 提前退休（Retire）
在選單點選「退休」可隨時結束目前這隻寶可夢，但代價取決於是否已達成告別條件：

| 情況 | 結果 |
|---|---|
| 已達成告別條件（最終型態＋滿 3 天） | 視同正常告別：**加入隊伍**並**祝福下一顆蛋** |
| 尚未達成告別條件（提前退休） | **不會**進入隊伍或箱子、下一顆蛋為中性（無祝福），且**下一隻寶可夢的進化延後 1 天**（`EVO_PENALTY_LEVELS = 24`，不疊加） |

### 切換蛋的地區
蛋的物種在蛋出現時就決定了，為避免切換地區變成無限刷蛋：
- **保留稀有度**：切換地區只換該稀有度內的物種，無法靠切換刷傳說。
- **記憶結果**：同一顆蛋切換回原本的地區仍會是同一隻寶可夢。
- 未安裝精靈圖包的地區會顯示鎖定並排除在蛋池外，透過網頁安裝器補傳後即自動解鎖。

### 連續天數、親密度、獎牌與圖鑑
- **連續照顧天數（Streak）**：跨寶可夢累計，每天首次照顧推進一天；在 **3 / 7 / 30 / 100 天**有里程碑慶祝，中斷一天即歸零。
- **親密度（Bond）**：隨照顧與摸頭緩慢上升（含當日首次照顧獎勵，每日合計上限 +20），失誤時下降。連續天數與親密度會同步提升下一顆蛋的稀有度、異色機率與個體值保底。
- **8 枚獎牌**：Lv10 / Lv25 / Lv50、找到最愛樹果、連續 7 天、親密度滿格、最終型態、體態健康（體重 0 且 0 失誤）。
- **圖鑑（809 隻＋異色）**：依地區分組瀏覽（上下滑切換地區、左右滑翻頁）。

### 戰鬥能力、個體值（IV）與訓練
每隻寶可夢孵出時會決定四項 **個體值（IV，8～31）**——攻擊（ATK）／防禦（DEF）／速度（SPD）／體力（VIT）：

```
最終能力 = 種族值 + 等級 + (IV × 等級) / 100 + 訓練值
```

IV 除了帶來等級成長加成外，還決定**訓練上限**：

| 項目 | 效果 |
|---|---|
| 先天等級加成 | 在 Lv.73 時最多 **+22** |
| 訓練上限 | `70 + (30 × IV) / 31` → IV 8 上限 **77**，IV 31 上限 **100** |
| 個體差距 | 頂尖與普通個體約差 **40 點**（約 15%） |

- 孵出保底為 **8～31**（不會出現 0 IV）。
- 前一隻的連續天數與親密度最高可將 IV 往上拉升 **+7**。
- **傳說寶可夢**固定至少 **3 項滿值（31）**；**異色寶可夢**四項 IV 保底 **≥ 20**。
- **訓練對應**：**攻擊** ← 沙袋訓練、**速度** ← 反應測試、**防禦** ← 拋球小遊戲（及日常健康累積）、**體力（VIT）** 不可訓練。
- **道館勝利也能訓練**：打贏簡單難度獲 **3～5 點**、困難難度獲 **6～10 點**（深入聯盟每 3 位館主再 +1），隨機加在尚未達上限的能力上（僅限目前培育中的現役寶可夢且需上場）。

### 招式與招式學習器（TM）
- 每隻寶可夢最多配置 **4 個招式**（共 89 個官方繁中招式，採第六世代起 18×18 屬性相剋表）。
- **等級招式**：依等級解鎖，空位會自動填入，滿 4 格時會跳出遺忘確認提示。
- **招式學習器（TM）**：於 **Lv.40 統一解鎖**，可在能力卡的「招式」頁點擊欄位自由更換。
- **特攻／特防**：使用物種本身的 `bSpA` / `bSpD` 種族值，分別沿用 ATK / DEF 的個體值與訓練值。
- 寶可夢退役進入隊伍後，等級、訓練值與招式即永久定型。

---

## 硬體規格

- **開發板**：[Waveshare ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  - 請購買**標準版（無外殼）**或 **-G 版（GPS）**；**不要買 `-B` 版**（附帶保護殼無法裝進 3D 列印寶貝球），也不要買成 `1.75C`（不同開發板）。
- **螢幕**：圓形 466×466 AMOLED，**CO5300** 驅動（QSPI，80 MHz）
- **觸控**：電容式觸控 **CST9217**（I2C，位址 `0x5A`）
- **電源與週邊**：**AXP2101**（電源管理／電池充放電／PWR 鍵）、**PCF85063**（RTC）、microSD 卡槽、**ES8311** 音訊編解碼晶片＋NS4150B 擴大機（外接 `MX1.25` 喇叭）
- **外接電池（選配）**：3.7V 鋰聚合物電池，使用 `MX1.25 2P` 接頭（`BAT` 座旁標示 `+` 紅線、`-` 黑線；**板端無防反接保護，插上前務必核對正負極**）
- 腳位定義整理自 [Waveshare 官方儲存庫](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75)（見 `pin_config.h`）。

---

## 安裝與使用方式

### 最簡單：繁體中文網頁一鍵安裝器（推薦）

不需要安裝 Arduino IDE 或任何驅動程式，直接使用電腦版 **Chrome / Edge** 開啟：

👉 **[https://a461204a.github.io/TamaPoke/web/](https://a461204a.github.io/TamaPoke/web/)**

1. **步驟 1 — 燒錄韌體**：用支援資料傳輸的 USB-C 線接上開發板，點擊「安裝 TamaPoke 繁體中文版」，選擇序列埠開始燒錄（新板首次燒錄可勾選清除裝置；保留舊存檔請勿勾選）。
2. **步驟 2 — 傳送精靈圖包到 microSD**：燒錄完成並關閉步驟 1 視窗後，點擊「連接開發板」（若 SD 卡尚未格式化為 FAT32，頁面會先提示並經你確認才執行格式化），再依需求點擊各世代地區按鈕（關都～阿羅拉）將 `.pak` 圖包寫入 microSD。
3. **重啟開玩**：重開機後於開局畫面底部將語言切換為 **`繁中`**，挑選地區與御三家即可開始！

詳細架構與自行部署方式請見 [`web/README.md`](web/README.md)。

---

## 操作手勢與按鍵說明

**底部弧形四顆圖示鍵：**
- 🍎 **餵食**：3 種樹果（找最愛口味）與 1 種糖果。
- 🌙 **燈泡（睡眠）**：手動切換睡覺／起床（恢復體力並大幅減緩需求消耗）。
- 🫧 **洗澡**：播放泡泡動畫並清除所有便便。
- 🏋️ **訓練**：開啟訓練選單（拋球／反應測試／沙袋訓練）。

**觸控手勢：**
- **點擊頂部名稱**：開啟**主選單**（能力／圖鑑／**設定**／引退／關閉）。在「設定」中可調整時間、音量、切換 **7 種語言**與**三段螢幕亮度：`亮`／`中`／`暗`**。
- **輕點寶可夢**：摸頭（提升快樂與親密度）。
- **向上滑動**：開啟**能力卡**（資料／戰鬥／招式／進度共 4 頁，左右滑切換；在資料頁點名字可改暱稱，在招式頁點欄位可隨時更換已解鎖招式）。
- **向下滑動**：開啟**訓練家卡片**（徽章、連續天數、獎牌與頭像）。
- **向左滑動**：開啟**道館聯盟**與 **ESP-NOW 連線對戰**。
- **向右滑動**：開啟**隊伍與電腦箱子**。
- **長按寶可夢 3 秒**：開啟**放生**確認視窗。

**實體 PWR 鍵：**
- **短按**：開關螢幕（手動關螢幕會啟用**口袋防誤觸**，需再短按 PWR 喚醒；若是自動暗屏則點擊螢幕即可喚醒）。
- **長按 4 秒**：完全關機（RTC 仍維持計時，時間會持續前進）。

---

## 開發者編譯與工具

### Arduino IDE / `arduino-cli` 相依函式庫

| 函式庫 | 作者 | 用途 |
|---|---|---|
| GFX Library for Arduino (`Arduino_GFX`) | moononournation | QSPI CO5300 顯示驅動＋PSRAM 畫面緩衝 |
| SensorLib | Lewis He | CST9217 觸控＋PCF85063 RTC |
| XPowersLib | Lewis He | AXP2101 電源管理（電量、亮度、PWR 鍵） |
| ESP_I2S（內建於 ESP32 core） | Espressif | I2S 音訊輸出至 ES8311 |
| NimBLE-Arduino（選配 BLE 校時用） | h2zero | 藍牙 CTS 時間同步 |

### Arduino 開發板設定與指令

- Board：**ESP32S3 Dev Module**
- Flash：**16MB** · PSRAM：**OPI PSRAM**（466×466×16-bit 畫面緩衝約 434 KB 位於 PSRAM，必開）
- Partition Scheme：**`16M Flash (3MB APP/9MB FATFS)`**（`app3M_fat9M_16MB`）
- USB CDC On Boot：**Enabled**

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" .
arduino-cli upload -p /dev/cu.usbmodemXXXX --fqbn "$FQBN" .

# 或直接使用內建腳本自動偵測序列埠並開啟監控視窗：
bash tools/flash.sh --monitor
```

### 在電腦上執行桌面模擬器

`tools/emu/` 會直接編譯**真實韌體原始碼**（只替換硬體驅動層），支援滑鼠點擊與拖曳滑動、`--fast 60` 加速時間與 `--lang 6` 繁體中文無頭截圖測試。詳見 [`tools/emu/README.md`](tools/emu/README.md)。

```bash
brew install sdl2          # Debian / Ubuntu: sudo apt install libsdl2-dev
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2 --fast 60
```

### 自行重新打包精靈圖與網頁安裝包

```bash
python3 tools/pack_pmd.py       # 從 PMD SpriteCollab 抓取並打包精靈圖 -> tools/sdcard/mons/
python3 tools/make_thumbs.py    # 產生圖鑑縮圖 -> thumbs.bin
python3 tools/pack_bundle.py    # 依地區打包為 web/sprites-*.pak
python3 tools/send_sd.py        # 或直接透過 USB 將圖檔傳送至開發板 microSD
```

若修改了繁體中文 UI 字串、寶可夢／招式／訓練家名稱，請重新執行字型產生器以更新 `zh_font.h`：

```bash
python3 tools/gen_zh_font.py
```

---

## 專案目錄結構

- `TamaPoke.ino` — 主程式初始化、遊戲迴圈、各畫面繪製、手勢處理、序列埠指令與電源管理
- `pet.h` / `pet.cpp` — 寶可夢狀態與育成邏輯（四維數值、進化、生命週期、連續天數／親密度／獎牌、NVS 存檔）
- `battle.h` / `battle.cpp` — 回合制對戰引擎、屬性相剋與傷害計算
- `party.h` / `party.cpp` — 隊伍（6 格）與電腦箱子（18 格）管理
- `link.h` / `link.cpp` / `linknow.h` / `linknow.cpp` — ESP-NOW 雙機連線對戰協定
- `sdmon.h` / `sdmon.cpp` — TPK2 動態精靈圖與縮圖載入、USB 檔案傳送（`PUT`/`LS`/`SDINFO`/`SDFORMAT`）
- `rtcbat.h` / `rtcbat.cpp` / `batcurve.h` / `power.h` — PCF85063 RTC、AXP2101 電量曲線、安全低電量關機與 Light Sleep 省電策略
- `clockzone.h` / `clockzone.cpp` / `nettime.h` / `nettime.cpp` / `bttime.h` / `bttime.cpp` / `btpolicy.h` / `btheap.h` — 選配時區管理、Wi-Fi NTP 與 BLE 校時（預設全離線）
- `audio.h` / `audio.cpp` / `gbsynth.h` / `gbsynth.cpp` / `music.h` — ES8311＋I2S＋Game Boy 風格合成器音效
- `i18n.h` / `i18n.cpp` — 7 種語言字串表與獎牌文案
- `ui_text.h` / `ui_text.cpp` / `zh_font.h` — UTF-8 排版繪製層與精簡繁中點陣字型
- `dex_names_zhtw.h` / `move_names_zhtw.h` / `trainer_names_zhtw.h` — 809 隻寶可夢、89 招式、18 屬性、地區與 91 位訓練家官方繁中名稱對照表
- `dex.h` / `moves.h` / `trainers.h` / `types.h` / `species.h` / `badges.h` / `backs.h` / `avatars.h` — 遊戲核心資料與內建點陣資源
- `pin_config.h` — Waveshare 1.75 官方腳位定義
- `tools/` — 資料抓取、字型／精靈圖打包腳本、桌面模擬器（`tools/emu/`）與單元測試
- `web/` — 繁體中文一鍵網頁安裝器、已編譯 ESP32-S3 韌體與 7 大地區 `.pak` 精靈圖包

---

## 序列埠指令（115200 baud，除錯與選配校時）

**常用除錯／管理指令：**
`STATS`（完整狀態）· `SPEC <編號>`（切換寶可夢）· `LVL <等級>` · `IV <攻> <防> <速> <體>` · `HATCH` · `EGG <編號> [shiny]` · `SHINY` · `NICK <暱稱>` · `BYE` / `RUN` / `ABANDON` · `WIPE`（重置存檔）· `BEEP`（測試音效）· `REG`（圖鑑）· `PARTY` / `PARTY <編號>` / `PARTY CLEAR` · `TIME <epoch>` / `RTCSET <epoch>` · `HEALTH`（運作時間與堆積記憶體）· `LS` / `PUT` / `SDINFO` / `SDFORMAT`（microSD 管理）。

**選配時區與無線校時（預設完全離線，不開無線電）：**
- 設定時區：`TZ <POSIX 時區字串>`（例如台灣：`TZ CST-8`）
- Wi-Fi NTP 校時：`WIFISSID <名稱>` → `WIFIPASS <密碼>` → `WIFISYNC`
- 藍牙（BLE CTS）校時：`BTPAIR` / `BTSYNC` / `BTHEAP`

---

## 致謝名單

- **原創專案**：[socquique/TamaPoke](https://github.com/socquique/TamaPoke)（Quique Tortosa）
- **上游 809 隻與對戰／道館分支**：[DylanPDao/TamaPoke](https://github.com/DylanPDao/TamaPoke)
- **精靈圖**：[PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)（社群創作，CC BY-NC 4.0）
- **種族值、招式與官方繁體中文譯名資料**：[PokéAPI](https://pokeapi.co)
- **繁體中文點陣字型來源**：WenQuanYi Zen Hei Sharp（由 `tools/gen_zh_font.py` 擷取子集）
- 完整資源來源與作者名單請見 [`CREDITS.md`](CREDITS.md)。

---

## 授權條款

- **原始碼（韌體與工具）**：主體為 **[MIT](LICENSE)** 授權；本分支同步自原版 `socquique/TamaPoke` `v1.22`～`v1.25` 的部分（含 `rtcbat.cpp` INTSTS2 修正、`sdmon.cpp` SDFORMAT、省電與選配時區／校時模組 `clockzone`／`nettime`／`bttime` 等）依原版授權採用 **CC BY-NC-SA 4.0**（姓名標示－非商業性－相同方式分享）。
- **精靈圖與名稱**：© Nintendo / Game Freak / The Pokémon Company；點陣精靈圖來自 [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)（CC BY-NC 4.0），**僅限個人非商業使用**。
- **3D 列印寶貝球外殼**：改作自 **yoyothechicken** 的 *"Pokeball"*（[MakerWorld #839922](https://makerworld.com/zh/models/839922-pokeball)），依 **CC BY-NC-SA** 條款分享。

本專案為非官方同人作品，與 Nintendo、Game Freak 及 The Pokémon Company 無任何關聯或背書關係。
