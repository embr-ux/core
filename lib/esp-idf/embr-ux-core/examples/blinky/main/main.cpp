// Blinks the board LED every 500 ms from a scheduler loop.  The loop runs
// right in the main task, which sleeps in wait() between blinks
#include <embr/ux/scheduler.h>
#include <embr/ux/scheduler/idf.h>

#include <esp_board_manager.h>
#include <esp_board_manager_includes.h>

using namespace estd::chrono_literals;
using namespace embr::ux::scheduler;

using clock_type = estd::chrono::esp_clock;

struct blinker : periodic<clock_type>
{
    periph_gpio_handle_t* led_ = nullptr;
    dev_gpio_ctrl_config_t* config_ = nullptr;
    // The board starts the LED at its active level
    bool on_ = true;

    blinker() : periodic(500ms) {}

    void poll_one(time_point)
    {
        on_ = !on_;

        ESP_ERROR_CHECK(gpio_set_level(led_->gpio_num,
            on_ ? config_->active_level : config_->default_level));
    }
};

extern "C" void app_main()
{
    // Only the LED, rather than everything the board has
    ESP_ERROR_CHECK(esp_board_manager_init_device_by_name("user_led"));

    static idf::context ctx;
    static blinker b;

    ESP_ERROR_CHECK(esp_board_manager_get_device_handle("user_led", (void**)&b.led_));
    ESP_ERROR_CHECK(esp_board_manager_get_device_config("user_led", (void**)&b.config_));
    ESP_ERROR_CHECK(ctx.init());

    ctx.attach();
    b.start(clock_type::now());

    for(;;)
    {
        ctx.start();
        ctx.poll_one(b);
        ctx.arm(ctx.elected());
        ctx.wait();
    }
}
