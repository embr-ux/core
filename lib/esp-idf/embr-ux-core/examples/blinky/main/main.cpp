// Blinks the board LED every 500 ms from a scheduler loop.  The loop runs
// right in the main task, which sleeps in wait() between blinks
#include <embr/ux/scheduler.h>
#include <embr/ux/scheduler/idf.h>

#include <embr/bmgr/dev/led_strip.h>

#include <esp_board_manager.h>
#include <esp_board_manager_includes.h>

#include <cassert>

using namespace estd::chrono_literals;
using namespace embr::ux::scheduler;

using clock_type = estd::chrono::esp_clock;

struct blinker : periodic<clock_type>
{
    static constexpr const char* plain_name = "user_led";
    static constexpr const char* strip_name = "led_strip";

#ifdef CONFIG_ESP_BOARD_DEV_GPIO_CTRL_SUPPORT
    periph_gpio_handle_t* plain_ = nullptr;
    dev_gpio_ctrl_config_t* config_ = nullptr;
#endif
#ifdef CONFIG_ESP_BOARD_DEV_LED_STRIP_SUPPORT
    embr::bmgr::dev::led_strip strip_;
#endif
    bool on_ = false;

    blinker() : periodic(500ms) {}

    /// Initializes only one LED: the board's plain one if it has one, else
    /// its RGB strip
    void init()
    {
#ifdef CONFIG_ESP_BOARD_DEV_GPIO_CTRL_SUPPORT
        if(esp_board_manager_init_device_by_name(plain_name) == ESP_OK)
        {
            ESP_ERROR_CHECK(esp_board_manager_get_device_handle(plain_name, (void**)&plain_));
            ESP_ERROR_CHECK(esp_board_manager_get_device_config(plain_name, (void**)&config_));
            return;
        }
#endif
#ifdef CONFIG_ESP_BOARD_DEV_LED_STRIP_SUPPORT
        if(esp_board_manager_init_device_by_name(strip_name) == ESP_OK)
        {
            ESP_ERROR_CHECK(strip_.get(strip_name));
            return;
        }
#endif
        assert(!"board has neither user_led nor led_strip");
    }

    void set(bool on)
    {
#ifdef CONFIG_ESP_BOARD_DEV_GPIO_CTRL_SUPPORT
        if(plain_ != nullptr)
        {
            ESP_ERROR_CHECK(gpio_set_level(plain_->gpio_num,
                on ? config_->active_level : config_->default_level));
            return;
        }
#endif
#ifdef CONFIG_ESP_BOARD_DEV_LED_STRIP_SUPPORT
        const uint32_t level = on ? 16 : 0;

        ESP_ERROR_CHECK(strip_.set_pixel(0, level, level, level));
        ESP_ERROR_CHECK(strip_.refresh());
#endif
    }

    void poll_one(time_point)
    {
        on_ = !on_;
        set(on_);
    }
};

extern "C" void app_main()
{
    static idf::context ctx;
    static blinker b;

    b.init();
    b.set(b.on_);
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
