// Blinks the board LED every 500 ms from a scheduler loop.  The loop runs
// right in the main task, which sleeps in wait() between blinks
#include <embr/ux/scheduler.h>
#include <embr/ux/scheduler/idf.h>

#include <embr/bmgr/dev/led_strip.h>

using namespace estd::chrono_literals;
using namespace embr::ux::scheduler;

using clock_type = estd::chrono::esp_clock;

struct blinker : periodic<clock_type>
{
    embr::bmgr::dev::led_strip led_;
    bool on_ = false;

    blinker() : periodic(500ms) {}

    void poll_one(time_point)
    {
        on_ = !on_;

        const uint32_t level = on_ ? 16 : 0;

        ESP_ERROR_CHECK(led_.set_pixel(0, level, level, level));
        ESP_ERROR_CHECK(led_.refresh());
    }
};

extern "C" void app_main()
{
    ESP_ERROR_CHECK(esp_board_manager_init());

    static idf::context ctx;
    static blinker b;

    ESP_ERROR_CHECK(b.led_.get("led_strip"));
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
