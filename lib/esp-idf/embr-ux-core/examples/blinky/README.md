# blinky

Blinks the board LED every 500 ms from an embr::ux scheduler loop, through the
[esp_board_manager](https://github.com/espressif/esp-board-manager)
`gpio_ctrl` device named `user_led`.  Defaults to the ESP32-C3-DevKit-RUST-1,
whose LED is on GPIO7.

```
pip install esp-bmgr-assist     # once, in your IDF environment
idf.py set-target esp32c3
idf.py bmgr -b esp32_c3_devkit_rust_1
idf.py build flash monitor
```

Another board: pick one from `idf.py bmgr -l` whose LED is a `gpio_ctrl` device,
set the matching target, and change `user_led` in `main/main.cpp` to its name.
