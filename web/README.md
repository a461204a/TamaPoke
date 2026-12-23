# TamaPoke 繁體中文網頁安裝器

這是一個免裝 Arduino IDE、免裝額外驅動程式的一鍵安裝網頁（需使用電腦版 **Chrome / Edge**），結合 [ESP Web Tools](https://esphome.github.io/esp-web-tools/) 燒錄 ESP32-S3 韌體，並透過 **Web Serial** 以韌體內建的 `PUT` 協定（與 `tools/send_sd.py` 相同）將各世代精靈圖包推送到開發板的 microSD 卡中。

👉 **線上安裝網址**：[https://a461204a.github.io/TamaPoke/web/](https://a461204a.github.io/TamaPoke/web/)

## 目錄內容

- `index.html` — 繁體中文網頁安裝器主頁（韌體燒錄、SD 卡偵測與確認格式化、精靈圖包傳送）。
- `manifest.json` — ESP Web Tools 設定檔（指向各分區韌體檔）。
- `firmware/bootloader.bin`、`partitions.bin`、`boot_app0.bin`、`app.bin` — 網頁安裝器實際依各自記憶體位址（offset）寫入的四個檔案。**這是刻意分開的設計**：若只燒錄從 `0x0` 合併的單一大檔，中間空隙會以 `0xFF` 補齊並順帶清空位於 `0x9000` 的 NVS 存檔分區。`tools/check_installer.py` 會在建置時檢查並阻擋任何會覆寫 NVS 的設定。
- `firmware/tamapoke.bin` — 上述四檔合併後的單一映像檔，僅供指令列燒錄**全新空白板**使用（不在 manifest 內，避免升級時清除既有存檔）。
- `sprites-kanto.pak`、`sprites-johto.pak`、`sprites-hoenn.pak`、`sprites-sinnoh.pak`、`sprites-unova.pak`、`sprites-kalos.pak`、`sprites-alola.pak` — 依 7 大地區分開打包的 TPAK 精靈圖包，讓瀏覽器可一鍵傳送單一地區。由 `tools/pack_bundle.py` 產生並提交於版本庫中（原因見下方「精靈圖包託管說明」）。

## 重新建置韌體與圖包

修改韌體或精靈圖後，可執行以下指令重新打包：

```bash
bash tools/build_web.sh        # 重新編譯韌體並重建各地區 .pak 圖包
```

## 本機測試

Web Serial 與 ESP Web Tools 需要在**安全環境（secure context）**執行（`https://` 或 `http://localhost`）：

```bash
cd web && python3 -m http.server 8000
# 使用電腦版 Chrome / Edge 開啟 http://localhost:8000
```

## 一般使用者安裝流程

1. **步驟 1：安裝 TamaPoke 繁體中文版** → 連接 USB-C 並選擇開發板序列埠，開始燒錄韌體（全新開發板可勾選清除裝置；若要保留存檔請不要勾選）。
2. **步驟 2：連接開發板並傳送精靈圖** → 先關閉步驟 1 的燒錄視窗（同一時間僅能有一個程式佔用序列埠），按「連接開發板」。頁面會先發送 `SDINFO` 檢查記憶卡狀態；若尚未格式化為 FAT32，會顯示警告並經你二次確認才發送 `SDFORMAT`。接著點選欲安裝的地區按鈕，將 `.pak` 經由 USB 傳入 microSD（每區約數分鐘）。
3. **重新開機** → 短按／重啟開發板，於開局畫面底部切換為 `繁中` 並挑選地區與御三家即可遊玩！

頁面底部亦保留進階用的「手動選檔傳送」選項，可單獨補傳指定 `.bin` 檔。

## 精靈圖包託管說明

**`sprites-*.pak` 必須提交到版本庫並與 `index.html` 同源（same-origin）託管。** 因為 GitHub Releases 的附件下載網址**不會回傳 CORS 標頭**，瀏覽器直接 `fetch()` 會被擋下；而 GitHub Pages 則會回傳 `access-control-allow-origin: *`。

```bash
bash tools/build_web.sh
git add web/sprites-*.pak
```

**為何按地區拆成多個 `.pak` 而非合併成單一大檔：**
- 7 大地區加總超過 230 MB，而 GitHub 單一檔案硬性上限為 100 MB。
- 拆分後玩家也可以先只傳關都（約 40 MB）立刻開玩，日後隨時再補傳其他地區而不必重傳舊檔；未安裝圖包的地區在圖鑑與蛋池中會自動顯示鎖定，不影響運作。

所有精靈圖皆來自 PMD SpriteCollab（CC BY-NC，僅供非商業使用並保留署名）；詳見 [`../CREDITS.md`](../CREDITS.md)。

## 部署至 GitHub Pages

1. 進入儲存庫 **Settings → Pages → Build and deployment**。
2. Source 選擇 `Deploy from a branch`，Branch 選擇 `main` 與 `/ (root)`（或專設 `/web`）。
3. 儲存後即可透過 `https://<使用者名稱>.github.io/<儲存庫名稱>/web/` 使用（GitHub Pages 會自動提供 HTTPS）。

## 瀏覽器限制

- 僅支援電腦版 **Chrome / Edge**（Firefox 與 Safari 尚未支援 Web Serial API）。
