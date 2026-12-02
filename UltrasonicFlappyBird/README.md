# Flappy Bird 超音波隔空體感遊戲

Ultrasonic Flappy Bird — AMB82-MINI + HC-SR04

利用超音波量測手掌距離，透過 Wi-Fi 網頁控制小鳥高度，穿越水管並累積分數。不需攝影機或 AI 推論模型。

## 硬體與接線

- AMB82-MINI、HC-SR04、400 孔麵包板、4 條杜邦線、USB 線。
- 以下為本專題採用的無電阻方案，僅適用於支援 3.3V 供電且 Echo 不超過 3.3V 的模組。

| AMB82-MINI | HC-SR04 |
|---|---|
| VDD33 | VCC |
| GPIO 2 | Trig |
| GPIO 1 | Echo |
| GND | GND |

```mermaid
flowchart LR
  A[AMB82-MINI VDD33] --> B[HC-SR04 VCC]
  C[GPIO 2] --> D[Trig]
  E[Echo] --> F[GPIO 1]
  G[GND] --- H[GND]
```

接線前拔除 USB。標準 5V HC-SR04 不一定能以 3.3V 正常工作；若使用 5V 供電，Echo 必須經適當分壓或電平轉換，禁止直接接入 GPIO。

## 安裝與執行

1. 安裝 Arduino IDE 與 Realtek AmebaPro2 開發板套件，選擇 Ameba AMB82-MINI。使用套件內建 `WiFi.h`，無需額外函式庫、Node.js 或 Python。
2. 開啟 `UltrasonicFlappyBird/UltrasonicFlappyBird.ino`，將 `YOUR_WIFI` 和 `YOUR_PASSWORD` 改為自己的 2.4 GHz Wi-Fi 資訊（勿將真實密碼提交至 GitHub）。
3. 選擇正確 COM Port，按住 BOOT 再按 RESET 進入燒錄模式，編譯並上傳。
4. 按 RESET，開啟 Serial Monitor（115200），取得開發板 IP。
5. 電腦與開發板位於可互通的區域網路，手動輸入 `http://<板子IP>/`。

## 操作方式

選擇超音波模式，按開始／重新開始。手掌靠近小鳥上升，遠離則下降；控制範圍 5–50 cm。通過水管加分，碰撞結束；無有效感測資料時暫停。最高分儲存在瀏覽器。也可選擇滑鼠／觸控模擬模式。

## 系統架構

```mermaid
flowchart LR
  A[手掌距離] --> B[HC-SR04] --> C[AMB82-MINI 測距與中位數濾波] --> D[HTTP JSON] --> E[瀏覽器遊戲]
```

每約 100 ms 測距，使用 10 µs 觸發脈衝，距離 cm = Echo 脈寬 µs × 0.01715。有效量測範圍 2–400 cm，最近最多五筆有效資料排序取中間值。網頁以 HTTP 取得距離，JavaScript 進行高度映射、碰撞判斷與計分。

## 測試與除錯

| 路徑 | 用途 |
|---|---|
| `/test` | HTTP 伺服器測試 |
| `/status` | JSON 測距資料 |
| `/` | 完整遊戲 |

Serial Monitor 可觀察距離。若出現 404，請移除網址多餘參數；若無法連線，確認板端 IP、同網路及 Port 80；若無回波，檢查接線及供電相容性。

V2 已由專題操作者回報實機運作正常。未提供逐項量測數據，因此不列出虛構誤差或測試數值。

## AI 使用紀錄

使用 ChatGPT 協助構想、Arduino 與網頁程式開發、HTTP 問題排查及文件整理。使用者負責接線、燒錄與實機驗證。
