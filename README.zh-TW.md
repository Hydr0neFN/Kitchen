[English](README.md) · **繁體中文**

# Kitchen HomeKit Devices

我家廚房的兩片 ESP8266：一片接 LD2410B 雷達，另一片用繼電器開燈。這個 repo 放的是它們以前的 HomeKit 韌體。現在兩片都改跑 ESPHome，用 Home Assistant 的自動化串起來。

<p>
<img src="docs/img/radar.jpg" width="400" alt="廚房櫥櫃頂端用白色細支架撐起的 LD2410B 雷達板，上方是天花板">
<img src="docs/img/light-driver.jpg" width="400" alt="櫥櫃下方磁磚牆上的 36 W、24 V LED 電源，側面黏著控制開關的小電路板，上方是 LED 燈條">
</p>

*左：架在櫥櫃上方的雷達。右：廚房燈，控制開關的小板子就黏在 LED 電源側面。*

## 當時的通訊架構

```mermaid
flowchart TD
    Radar["LD2410B"] -->|UART| Hub["radar_kitchen<br>D1 Mini"]
    Lamp["CO2 桌燈"] <-->|"ESP-NOW ch 6"| Hub
    Hub -->|HomeKit| Home["Apple Home"]
    Home -->|"自動化"| Relay["light_relay<br>ESP-01S"]
    Relay --> Light["廚房燈"]
```

跑這套韌體的時候，雷達板還兼一份差事：[CO2 桌燈](https://github.com/Hydr0neFN/CO2)本身不支援 HomeKit，所以它用 ESP-NOW 把讀值送過來，雷達板再回傳時間和開關燈指令。

| Apple Home 裡看到的 | 資料來源 |
|---|---|
| 佔用感測器「Kitchen Presence」 | 雷達 |
| 溫度、濕度、空氣品質（含 CO2 濃度） | 桌燈 |
| 開關「CO2 Light」 | 桌燈，按燈上的實體按鈕也會同步 |
| 開關「Kitchen Light」或「Workdesk Light」 | 繼電器板，兩盞燈各編一版 |

## 雷達板當機過的三種原因

修法都還留在程式裡：

- **在 ESP-NOW callback 裡做事。** 在接收 callback 裡傳資料或通知 HomeKit，ESP8266 會直接當掉。現在 callback 只複製封包、設旗標，其餘交給 `loop()`。
- **通知送得太勤。** 每 3 秒推 4 個感測值，HomeKit 的 TLS 連線撐不住，最後觸發 watchdog 重開。現在感測值最快每 30 秒送一次。
- **HomeKit 初始化兩次。** Wi-Fi 斷線後再呼叫一次 setup 會漏記憶體然後當機，所以現在 Wi-Fi 一恢復就整片重開。

人體偵測另外有一道過濾：目標要持續 700 ms 才算有人，雷達一沒看到東西就立刻回報沒人。

## 編譯與燒錄

兩套韌體都從 `src/secrets.h` 讀 Wi-Fi 名稱和密碼，這個檔案不進版控：

```bash
cp radar_kitchen/src/secrets.example.h radar_kitchen/src/secrets.h
cp light_relay/src/secrets.example.h  light_relay/src/secrets.h
```

```bash
cd radar_kitchen
pio run -e d1_mini -t upload          # USB
pio run -e d1_mini_ota -t upload      # OTA，先改 platformio.ini 的 upload_port

cd ../light_relay
pio run -e kitchen  -t upload         # 每盞燈一個版本
pio run -e workdesk -t upload
```

HomeKit 設定代碼寫在各自的 `my_accessory.c`，下面的文件裡也有。自己的裝置配對前記得換掉。

- [radar_kitchen](docs/radar_kitchen.zh-TW.md)：腳位、HomeKit 服務、ESP-NOW 封包
- [light_relay](docs/light_relay.zh-TW.md)：腳位、兩種版本、繼電器極性

## 還沒收拾的地方

- 兩個繼電器版本在 `main.cpp` 裡都是高電位觸發。`platformio.ini` 註解說 workdesk 版是低電位觸發，那是舊資訊。
- 繼電器韌體在 Wi-Fi 重連後仍會再呼叫一次 HomeKit setup，雷達板就是為了避開這件事才改成重開機。
- ESP-NOW 固定在 channel 6，路由器也得設在 channel 6。

這個 repo 已經封存。採用 MIT License，見 [LICENSE](LICENSE)。
