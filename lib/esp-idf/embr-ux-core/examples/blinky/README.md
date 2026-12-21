# blinky

Blinks the board LED every 500 ms from an embr::ux scheduler loop.  Two kinds
of LED are supported, and the board's devices decide which one blinks:

* a plain LED, a `gpio_ctrl` device named `user_led`, driven through the
  [esp_board_manager](https://github.com/espressif/esp-board-manager) C API
* an RGB LED, a `led_strip` device named `led_strip`, driven through
  [esp-bmgr](https://github.com/embr-iot/esp-bmgr)'s `embr::bmgr::dev::led_strip`

If a board has both, the plain LED wins.  Only the chosen LED is initialized.

Prerequisite: relies on [bmgr](https://github.com/espressif/esp-board-manager/blob/f328f3ab954a0757008e8ad7f1011ed50085aa53/esp_board_manager/README.md)
