# LoRaWAN

The Nesso N1 on **The Things Network** (TTN), the LoRaWAN version of `ArduinoIoTCloud/CloudLed`. Region is US915, sub-band 2 (TTN's plan for North America). It uses RadioLib's LoRaWAN stack on the SX1262.

| Folder | What it does |
|---|---|
| `TheThingsNetwork/` | Joins TTN (OTAA), sends battery level, battery voltage and a counter every 5 minutes, and switches the LED and the bulb on screen from a downlink |

The device sends 5 bytes on port 1: battery percent, battery millivolts (2 bytes), uplink counter (2 bytes). A downlink on port 1 with first byte `01` turns the LED and bulb on, `00` turns them off. Press **KEY1** to send an uplink right away. **KEY1 + KEY2** held while resetting erases the saved session and joins again. The session is saved in flash, so a reset resumes it without a new join.

## Status

| Check | Result |
|---|---|
| Sketch compiles for the Nesso N1 | Yes |
| Nesso radio sends and receives at 915 MHz | Yes: ping-pong with a Heltec WiFi LoRa 32 V3, both directions, SNR about 12 dB |
| Join to a private ChirpStack server through a single-channel gateway (OTAA) | **Yes.** Join, uplink and the ADR MAC downlink seen in ChirpStack's frame log. See [Bench test with ChirpStack](#bench-test-with-chirpstack) |
| Join to TTN (OTAA) | **Not verified.** Join fails with error -1116 (no Join Accept) from the author's location. A second board with a different radio and RadioLib sketch failed the same way, and the TTN console showed no join requests for either, so no gateway there heard them |
| Uplink to ChirpStack | Yes: 5-byte payload on port 1, 903.9 MHz SF10, RSSI about -20 dBm on the bench |
| Application downlink (LED), saved session across reset, TTN uplink | Not verified |

TTN has no gateway near every address. You need either public coverage where you are or a gateway of your own. A real gateway has an 8-channel chip (SX1302 or SX1303) and a packet forwarder. A single-channel board cannot replace it, because the sketch hops across 8 channels.

## Bench test with ChirpStack

The sketch also works against a private ChirpStack v4 server. Gateway used: a Heltec WiFi LoRa 32 V3 running `HeltecWiFiLoRa32/SingleChannelGateway`, which hears only US915 channel 8 (903.9 MHz, SF10, 125 kHz) and relays to ChirpStack's Gateway Bridge on UDP 1700. This is for bench use only. A real device in the field needs an 8-channel gateway.

What a single-channel gateway changes:

- **Joins are hit and miss.** Each join request hops to a random channel and the gateway hears 1 in 9. `JOIN_RETRY_MS` is 15 s in the sketch so a join lands within a few minutes. With a real gateway set it back to 60 s.
- **Uplinks are hit and miss too**, for the same reason. Press **KEY1** repeatedly to send more. ChirpStack's "last seen" only updates on an uplink, not on a join.
- **Keep the device at DR0 (SF10/125 kHz).** In the ChirpStack device profile, the ADR algorithm "Fixed data rate, full power, sent twice (trackers)" does not turn ADR off: it sends a LinkADRReq after each join using the profile's **Supported data-rates**. If that list is empty, it picks DR1 (SF9) and the gateway no longer hears the device. Set Supported data-rates to **DR0 only**.
- **Flush the DevNonces after erasing the session.** KEY1 + KEY2 resets the nonce counter to 0. ChirpStack silently ignores a DevNonce it has seen, so every join fails with -1116 until you flush the device's OTAA nonces in the ChirpStack UI.
- Device profile settings used: region US915, region configuration channels 8-15 + 65, LoRaWAN 1.0.4, regional parameters revision A, join keys from `arduino_secrets.h` (JoinEUI zeros, same key for AppKey and NwkKey).

## Register a device on TTN

1. Sign in at https://console.cloud.thethings.network and pick your region (North America is `nam1`).
2. **Create application** and give it an ID.
3. In the application, click **Register end device**, then **Enter end device specifics manually**.
4. Set:
   - Frequency plan: **United States 902-928 MHz, FSB 2 (used by TTN)**
   - LoRaWAN version: **LoRaWAN Specification 1.0.4**
   - Regional Parameters version: **RP002 Regional Parameters 1.0.4**
5. Click **Show advanced activation, LoRaWAN class and cluster settings** and choose **Over the air activation (OTAA)**. Do not choose ABP: ABP devices have no AppKey and this sketch cannot use them.
6. Type JoinEUI `0000000000000000` and click **Confirm**. The DevEUI and AppKey fields appear below.
7. Click **Generate** for DevEUI and for AppKey, give the device an ID, and click **Register end device**.
8. On the device's **Overview** page, click the eye icon next to **AppKey** to reveal it.
9. In the device's **Settings**, look for **Resets join nonces** under the join settings and tick it if you find it. RadioLib's own example requires it during development, and you need it after you erase the saved session.
10. Copy `TheThingsNetwork/arduino_secrets.h.example` to `arduino_secrets.h` and fill it in (below).

### Fill in `arduino_secrets.h`

`arduino_secrets.h` is in `.gitignore`. Never commit it.

```cpp
#define SECRET_JOIN_EUI 0x0000000000000000ULL
#define SECRET_DEV_EUI  0x1122334455667788ULL      // console shows 11 22 33 44 55 66 77 88
#define SECRET_APP_KEY  0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
#define SECRET_NWK_KEY  0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
```

Those values are placeholders. In LoRaWAN 1.0.x there is one root key, so use the AppKey for both `SECRET_APP_KEY` and `SECRET_NWK_KEY`. The DevEUI is one 64-bit number, the keys are 16 comma-separated bytes.

## Payload formatter

In the application, open **Payload formatters**, choose **Custom JavaScript formatter** for uplink and downlink, and paste:

```js
function decodeUplink(input) {
  var b = input.bytes;
  return {
    data: {
      battery_percent: b[0],
      battery_mv: (b[1] << 8) | b[2],
      counter: (b[3] << 8) | b[4]
    }
  };
}

function encodeDownlink(input) {
  return { bytes: [input.data.led ? 1 : 0], fPort: 1 };
}

function decodeDownlink(input) {
  return { data: { led: input.bytes[0] !== 0 } };
}
```

## Send the downlink

LoRaWAN class A devices listen only briefly after they send. Queue the downlink first, then press KEY1 on the Nesso:

1. Open the device, then **Messaging**, then **Downlink**.
2. FPort `1`, payload `01` (hex) or `{"led": true}` as JSON. Use `00` or `{"led": false}` to switch off.
3. Click **Schedule downlink**, then press **KEY1**. The bulb on screen and the LED change after the next uplink.

## Keep a record of your devices

TTN only shows the AppKey in the console, so keep a copy outside this repo:

- Store DevEUI, JoinEUI and AppKey in a password manager.
- Or export with the TTN command line tool (`ttn-lw-cli`, see [its docs](https://www.thethingsindustries.com/docs/ttn-lw-cli/)). List an application's devices with `ttn-lw-cli end-devices list <app-id>`, then export each one with its root keys:

  ```
  ttn-lw-cli end-devices get --application-id <app-id> --device-id <device-id> \
    --name --description --lorawan-version --lorawan-phy-version --frequency-plan-id \
    --supports-join --root-keys --mac-settings > <device-id>.json
  ```

  The flags come from The Things Stack's [migration guide](https://www.thethingsindustries.com/docs/concepts/migration/exporting-end-devices/export-from-firefly/). The CLI has no single command that lists every device with its keys, so run `get` once per device. The exported files contain secret keys. Keep them out of the repo.

## Troubleshooting

| Symptom | Cause and fix |
|---|---|
| `Join failed: -1116` | No Join Accept was heard. Check the console's **Live data** for the device. Nothing there means no gateway heard the join request: move the board near a window, check the antenna is attached, and check you have a gateway in range. A join request with no accept means the keys or JoinEUI differ from the console |
| Console shows "This device has not joined" and "Session start" equals "Created at" | The device was registered as ABP. Delete it and register again as OTAA |
| Join worked once, then fails after erasing the session | Tick **Resets join nonces** (step 9), or register a new device |
| `keys error` on screen | `beginOTAA` rejected the keys. Check `arduino_secrets.h` |
| Nothing arrives after a downlink was queued | The downlink only goes out after the next uplink. Press KEY1 |
| Poor range | The Nesso has no built-in LoRa antenna. Attach the external antenna to the IPEX4 connector. The sketch already enables the antenna switch and LNA |

`LoRa/LoRaWanSniffer` listens on the 8 join channels (SF10) and shows hits per channel, to check whether a board is transmitting. It also reacts to noise, so a few stray hits are normal. It is not proof either way.

## Notes

- RadioLib's LoRaWAN stack is used as is. Helium is not supported here: it works through other network servers and RadioLib recommends against it.
- Legal duty cycle and TTN's fair-use limit apply. The 5-minute interval is well inside both.
- LoRaWAN needs RadioLib 7 or newer. This was built with RadioLib 8.0.0.
