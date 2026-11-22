#include <zephyr/drivers/sensor.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

namespace
{
    void run_led_on_off_loop()
    {
        const struct device* sensor_device = DEVICE_DT_GET(DT_NODELABEL(our_driver0));
        struct sensor_value sensor_reading;

        while (true)
        {
            int operation_result = sensor_sample_fetch(sensor_device);
            if (operation_result < 0)
            {
                LOG_ERR("Failed to turn LED on: %d", operation_result);
            }
            else
            {
                LOG_INF("LED turned on");
                k_sleep(K_MSEC(CONFIG_APP_HEARTBEAT_PERIOD_MS));

                operation_result =
                    sensor_channel_get(sensor_device, SENSOR_CHAN_AMBIENT_TEMP, &sensor_reading);
                if (operation_result < 0)
                {
                    LOG_ERR("Failed to turn LED off: %d", operation_result);
                }
                else
                {
                    LOG_INF("LED turned off, channel value: %d", sensor_reading.val1);
                }
            }

            k_sleep(K_MSEC(CONFIG_APP_HEARTBEAT_PERIOD_MS));
        }
    }
}

int main(void)
{
    run_led_on_off_loop();

    return 0;
}
