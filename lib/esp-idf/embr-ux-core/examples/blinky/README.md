# blinky

Blinks the board LED every 500 ms from an embr::ux scheduler loop.  Two kinds
of LED are supported, and the board's devices decide which one blinks:

* a plain LED, a `gpio_ctrl` device named `user_led`, driven through the
  [esp_board_manager](https://github.com/espressif/esp-board-manager) C API
* an RGB LED, a `led_strip` device named `led_strip`, driven through
  [esp-bmgr](https://github.com/embr-iot/esp-bmgr)'s `embr::bmgr::dev::led_strip`

If a board has both, the plain LED wins.  Only the chosen LED is initialized.

Defaults to the ESP32-C3-DevKit-RUST-1, whose plain LED is on GPIO7:

```
pip install esp-bmgr-assist     # once, in your IDF environment
idf.py set-target esp32c3
idf.py bmgr -b esp32_c3_devkit_rust_1
idf.py build flash monitor
```

Another board: pick one from `idf.py bmgr -l` with one of those devices, e.g.
`esp32_c3_devkitm_1` for an RGB LED, and set the matching target.
