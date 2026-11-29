#include <errno.h>
#include <stdbool.h>

#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

#include <our_driver.h>

#define DT_DRV_COMPAT our_driver

LOG_MODULE_REGISTER(our_driver, LOG_LEVEL_INF);

struct our_driver_config {
    struct gpio_dt_spec led_gpio;
};

struct our_driver_data {
    bool led_state;
    uint32_t counter_value;
};

static int our_driver_sample_fetch(const struct device* sensor_device,
                                   enum sensor_channel channel)
{
    const struct our_driver_config* configuration = sensor_device->config;
    struct our_driver_data* driver_data = sensor_device->data;

    LOG_INF("Sample fetch, channel %d", channel);

    int const gpio_operation_result = gpio_pin_set_dt(&configuration->led_gpio, 1);
    if (gpio_operation_result < 0)
    {
        return gpio_operation_result;
    }

    driver_data->led_state = true;
    return 0;
}

static int our_driver_channel_get(const struct device* sensor_device,
                                  enum sensor_channel channel,
                                  struct sensor_value* sensor_value)
{
    const struct our_driver_config* configuration = sensor_device->config;
    struct our_driver_data* driver_data = sensor_device->data;

    LOG_INF("Channel get, channel: %d", channel);

    if (sensor_value == NULL)
    {
        return -EINVAL;
    }

    int const gpio_operation_result = gpio_pin_set_dt(&configuration->led_gpio, 0);
    if (gpio_operation_result < 0)
    {
        return gpio_operation_result;
    }

    driver_data->led_state = false;
    sensor_value->val1 = driver_data->led_state;
    sensor_value->val2 = 0;

    return 0;
}

static int our_driver_increment_counter_implementation(
    const struct device* sensor_device,
    uint32_t* counter_value)
{
    struct our_driver_data* driver_data = sensor_device->data;

    if (counter_value == NULL)
    {
        return -EINVAL;
    }

    driver_data->counter_value++;
    *counter_value = driver_data->counter_value;

    return 0;
}

static int our_driver_set_counter_implementation(
    const struct device* sensor_device,
    uint32_t counter_value)
{
    struct our_driver_data* driver_data = sensor_device->data;

    driver_data->counter_value = counter_value;
    return 0;
}

static DEVICE_API(our_driver_extension, our_driver_api) = {
    .sensor_api = {
        .sample_fetch = our_driver_sample_fetch,
        .channel_get = our_driver_channel_get,
    },
    .increment_counter = our_driver_increment_counter_implementation,
    .set_counter = our_driver_set_counter_implementation,
};

static int our_driver_initialization(const struct device* sensor_device)
{
    const struct our_driver_config* configuration = sensor_device->config;
    struct our_driver_data* driver_data = sensor_device->data;

    if (!gpio_is_ready_dt(&configuration->led_gpio))
    {
        return -ENODEV;
    }

    int const gpio_configuration_result =
        gpio_pin_configure_dt(&configuration->led_gpio, GPIO_OUTPUT_INACTIVE);
    if (gpio_configuration_result < 0)
    {
        return gpio_configuration_result;
    }

    driver_data->led_state = false;
    driver_data->counter_value = 0;
    LOG_INF("Device initialized");

    return 0;
}

int our_driver_increment_counter(const struct device* sensor_device,
                                 uint32_t* counter_value)
{
    if (sensor_device == NULL || counter_value == NULL)
    {
        return -EINVAL;
    }

    if (!device_is_ready(sensor_device))
    {
        return -ENODEV;
    }

    if (!DEVICE_API_IS(our_driver_extension, sensor_device))
    {
        return -ENOTSUP;
    }

    const struct our_driver_extension_driver_api* extension_api =
        DEVICE_API_GET(our_driver_extension, sensor_device);

    return extension_api->increment_counter(sensor_device, counter_value);
}

int our_driver_set_counter(const struct device* sensor_device,
                           uint32_t counter_value)
{
    if (sensor_device == NULL)
    {
        return -EINVAL;
    }

    if (!device_is_ready(sensor_device))
    {
        return -ENODEV;
    }

    if (!DEVICE_API_IS(our_driver_extension, sensor_device))
    {
        return -ENOTSUP;
    }

    const struct our_driver_extension_driver_api* extension_api =
        DEVICE_API_GET(our_driver_extension, sensor_device);

    return extension_api->set_counter(sensor_device, counter_value);
}

#define OUR_DRIVER_DEFINE_INSTANCE(instance_index)                          \
    static const struct our_driver_config our_driver_config_##instance_index = { \
        .led_gpio = GPIO_DT_SPEC_GET(DT_ALIAS(our_driver_led), gpios),      \
    };                                                                     \
    static struct our_driver_data our_driver_data_##instance_index;         \
    DEVICE_DT_INST_DEFINE(instance_index, our_driver_initialization, NULL,   \
                          &our_driver_data_##instance_index,                \
                          &our_driver_config_##instance_index,              \
                          POST_KERNEL, 80,                                    \
                          &our_driver_api);

DT_INST_FOREACH_STATUS_OKAY(OUR_DRIVER_DEFINE_INSTANCE)
