# blinky

Blinks the board LED every 500 ms from an embr::ux scheduler loop, using
[esp-bmgr](https://github.com/embr-iot/esp-bmgr)'s `embr::bmgr::dev::led_strip`.
Defaults to the ESP32-C3-DevKitM-1, whose LED is a WS2812 named `led_strip`.

```
pip install esp-bmgr-assist     # once, in your IDF environment
idf.py set-target esp32c3
idf.py bmgr -b esp32_c3_devkitm_1
idf.py build flash monitor
```

Another board: pick one from `idf.py bmgr -l` that has a `led_strip` device, and
set the matching target.
