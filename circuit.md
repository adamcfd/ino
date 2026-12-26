# Arduino nRF24L01+ 遙控小車電路設計

## 系統架構

- 遙控器 Uno：8 個按鈕 -> nRF24L01+（software SPI，TX）
- 小車 Uno（目前 `motor.ino` 直接按鈕版）：K0～K3、K6、K7 按鈕 -> L298N 方向腳 10～13；9g 舵機 Signal 接 D8
- 傳送間隔：50ms；小車超時：300ms
- 封包：1 byte button mask；放開所有按鈕＝停止
- 兩片 Uno 使用相同的 nRF 腳位、RF channel 76 和 address
- 共用 software SPI 驅動為 `nrf24_softspi.h`，請與兩個 `.ino` 放在同一 sketch folder

## 目前小車直接按鈕版

`motor.ino` 目前不使用 nRF，直接讀取 8-pin button header 的 K0～K3、K6、K7。

| Button header | Uno 腳位 | 功能 |
|---|---|---|
| K0 | D2 | 車身前進 |
| K1 | D3 | 車身後退 |
| K2 | D4 | 車身右轉 |
| K3 | D5 | 車身左轉 |
| K4 | 未使用 | 保留 |
| K5 | 未使用 | 保留 |
| K6 | D6 | 舵機往左轉 |
| K7 | D7 | 舵機往右轉 |
| G（8 顆按鈕共用） | GND | 按鈕共同地 |

D8 給 9g micro servo，不作為按鈕輸入：

```text
9g micro servo       Uno
Signal ------------ D8
VCC  -------------- 5V（或合適的外部 5V 電源）
GND  -------------- GND（與 Uno 共地）
```

程式使用 `INPUT_PULLUP`，按下為 LOW。按住 K6 時每 50ms 將角度減少 4°（往左），按住 K7 時每 50ms 將角度增加 4°（往右），約 80°/秒，並在 0°～180° 之間夾取。放開按鈕或同時按下 K6/K7 時保留目前角度，不會回到中間或 0°。車身方向為 K0 前進、K1 後退、K2 右轉、K3 左轉；放開所有方向鍵或同時按下多個方向鍵會停止。

## 電源注意事項

nRF24L01+ 本體是 **3.3V** 元件，不能直接將裸片 VCC 接 5V。

- 若模組有 3.3V 穩壓器且廠商標示可接受 5V 輸入，可依模組規格供電。
- 否則請使用外部 3.3V 穩壓電源，並在 Uno 輸出至 nRF 的 CE、CSN、SCK、MOSI 加上電平轉換；MISO 也請確認 3.3V 高電平對 Uno 的輸入是否符合規格。
- 兩片 Uno 和 nRF 必須共 GND。

## 共用 nRF 腳位（software SPI mode 0）

| Uno 腳位 | nRF24L01+ 腳位 | 用途 |
|---|---|---|
| A0 | CE | enable |
| A1 | CSN | chip select |
| A2 | SCK | serial clock |
| A3 | MOSI | Uno output to nRF |
| A5 | MISO | nRF output to Uno |
| 未接 | IRQ | 本設計以 polling STATUS，不使用 IRQ |

## 遙控器端

```text
Remote Uno                         nRF24L01+
A0 CE  --------------------------- CE
A1 CSN --------------------------- CSN
A2 SCK --------------------------- SCK
A3 MOSI -------------------------- MOSI
A5 MISO -------------------------- MISO
3.3V/regulator ------------------ VCC
GND ------------------------------ GND
IRQ ------------------------------ not connected
```

### 9-pin 按鈕 header

每個按鈕一端接對應腳位，另一端接 GND；程式使用 `INPUT_PULLUP`，按下為 LOW。

| Header pin | Uno 腳位 | 功能 |
|---|---|---|
| 1 | D2 | 前進 |
| 2 | D3 | 後退 |
| 3 | D4 | 左轉 |
| 4 | D5 | 右轉 |
| 5 | D6 | 停止 |
| 6 | D7 | 暫保留 |
| 7 | D8 | 暫保留 |
| 8 | D9 | 暫保留 |
| 9 | GND | 按鈕共同地 |

## 小車端

```text
Car Uno                            nRF24L01+
A0 CE  --------------------------- CE
A1 CSN --------------------------- CSN
A2 SCK --------------------------- SCK
A3 MOSI -------------------------- MOSI
A5 MISO -------------------------- MISO
3.3V/regulator ------------------ VCC
GND ------------------------------ GND

D11 -> left forward (after reversed-motor correction)
D10 -> left backward
D12 -> right forward
D13 -> right backward (also Uno built-in L LED)
```

馬達腳位沿用先前的左馬達接反與前後方向實測修正；如驅動板實際 IN1～IN4 標示不同，請以實測方向為準。

## 使用方式（目前直接按鈕版）

1. 將 `motor.ino` 上傳到小車 Uno。
2. 按上方「目前小車直接按鈕版」接線，小車端不需要 nRF。
3. 按住 K0/K1/K2/K3 控制車身前後左右；按住 K6/K7 以每次 4° 控制 D8 舵機左右，放開後保留角度。

`remote.ino` 與上方 nRF 接線保留給無線版本；目前 `motor.ino` 不讀取 nRF。
