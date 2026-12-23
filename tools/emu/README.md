# TamaPoke 桌面模擬器

直接在電腦視窗中編譯並執行**真實的 TamaPoke 韌體**，可用滑鼠點擊與拖曳操作。

![emulator](https://img.shields.io/badge/needs-SDL2-1793D1)

```bash
brew install sdl2          # macOS（Debian / Ubuntu: sudo apt install libsdl2-dev）
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2 --fast 60
```

模擬器會直接編譯未修改的 `TamaPoke.ino`、`pet.cpp`、`i18n.cpp`、`party.cpp` 等核心檔案，僅替換最底層的硬體驅動，因此你看到的 466×466 RGB565 畫面緩衝區、字型排版與遊戲邏輯都與實機完全一致。

## 用途

若沒有模擬器，每次微調介面都必須重新編譯並燒錄到開發板。透過模擬器幾秒鐘內就能驗證 UI 排版（例如繁體中文字串是否超出圓形邊框、數值條是否對齊），也能在無頭模式（Headless）下執行自動化測試與截圖。

**注意：模擬器無法完全取代實機測試。** 硬體時序、實際觸控靈敏度、DMA 撕裂、PSRAM 壓力、喇叭音質與電池充放電仍需在開發板上實測。

## 操作方式

| 操作 | 對應實機動作 |
|---|---|
| **滑鼠左鍵點擊** | 觸控輕點 |
| **滑鼠按住拖曳** | 滑動手勢（放開滑鼠時觸發，與實機一致） |
| **按住寶可夢 3 秒** | 開啟放生確認視窗 |
| **在終端機輸入文字** | 序列埠除錯指令（`STATS`、`IV 31 31 31 31`、`EGG 150 1`、`PARTY`、`LVL 73`、`WIPE`…） |
| **按 `Esc` 或關閉視窗** | 結束模擬器（自動寫入模擬 NVS 存檔） |

畫面中超出圓形螢幕邊框的像素會以**半透明變暗**顯示，方便一眼看出實機螢幕會裁切掉的邊緣範圍。

### 啟動參數

| 參數 | 說明 |
|---|---|
| `--scale N` | 視窗縮放倍率（預設 `2`） |
| `--fast N` | 時間加速倍率——例如 `--fast 60` 會讓遊戲 1 分鐘變成現實 1 秒，完整 3 天生命週期約 1 小時跑完。觸控按住期間會自動暫停加速，避免點擊時間判定失效 |
| `--save FILE` | 指定模擬 NVS 存檔路徑（預設為目前目錄的 `tamapoke.nvs`） |
| `--wipe` | 啟動前先清除存檔 |
| `--sprites DIR` | 指定精靈圖目錄（預設 `tools/sdcard/mons`） |
| `--lang N` | 指定初始介面語言（`0`=ES、`1`=EN、`2`=FR、`3`=DE、`4`=IT、`5`=PT、**`6`=繁體中文**） |

### 無頭模式截圖（Headless）

不需開啟視窗即可直接渲染單張畫面為 PPM 檔並退出，適合透過 SSH 或在 CI 環境使用：

```bash
tools/emu/tamapoke-emu --lang 6 --shot main --dex 25 --lvl 8 --out shot.ppm
# 可用 sips（macOS）、ImageMagick 或 Python PIL 轉成 PNG
```

`--shot` 支援 `main`、`region`、`starter`、`starterj`、`egg`、`battle`、`profile`、`moves`、`medals`、`progress`、`gallery`、`gallery2`、`dexpick`、`btlmenu`、`btlmoves`、`gympick`、`gymsj`、`player`、`player2`、`box`、`pick`、`win`、`lanready`、`clock`、`menu` 等畫面，並可搭配 `--lvl`、`--iv`、`--dex`、`--lang` 預先設定狀態。

## 內部架構

| 檔案 | 模擬對象 |
|---|---|
| `Arduino.h` | `random`、`String`、接上 stdin 的 `Serial`，以及觸控中斷模擬 |
| `clock.cpp` | `millis()`（含 `--fast` 加速縮放），獨立編譯讓無頭測試共用同一時鐘 |
| `Preferences.h` | 檔案型模擬 NVS，讓存檔在重啟後保留 |
| `Arduino_GFX_Library.h` | 繪圖畫布實作，將所有繪圖指令寫入 466×466 RGB565 緩衝區 |
| `TouchDrvCSTXXX.hpp` | 由滑鼠輸入驅動的 CST9217 觸控晶片 |
| `host_impl.cpp` | microSD 讀檔、RTC、電池電量與音訊輸出模擬 |
| `font.cpp` | 經典 5×7 GFX 點陣字型，確保英數寬度與實機一致 |
| `genproto.py` | 自動產生 Arduino 編譯時會補上的函式原型 |

若 `tools/sdcard/mons/`（或 `--sprites` 指定目錄）放有打包好的精靈圖檔，動態精靈、異色與圖鑑縮圖皆會完整顯示；若沒有則走無 SD 卡的替代繪製路徑。

## 致謝

`font.cpp` 取自 **Adafruit_GFX** 經典 5×7 點陣字型（© 2012 Adafruit Industries，BSD 授權，詳見檔案開頭宣告）。
