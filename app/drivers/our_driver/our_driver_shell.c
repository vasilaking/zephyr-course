#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/shell/shell.h>
#include <zephyr/shell/shell_string_conv.h>

#include <our_driver.h>

static const struct device* const sensor_device =
    DEVICE_DT_GET(DT_NODELABEL(our_driver0));

static int ensure_sensor_device_ready(const struct shell* shell)
{
    if (!device_is_ready(sensor_device))
    {
        shell_error(shell, "Sensor device %s is not ready", sensor_device->name);
        return -ENODEV;
    }

    return 0;
}

static int sensor_fetch(const struct shell* shell, size_t argument_count,
                        char** arguments)
{
    ARG_UNUSED(argument_count);
    ARG_UNUSED(arguments);

    int operation_result = ensure_sensor_device_ready(shell);
    if (operation_result < 0)
    {
        return operation_result;
    }

    operation_result = sensor_sample_fetch(sensor_device);
    if (operation_result < 0)
    {
        shell_error(shell, "Sensor sample fetch failed: %d", operation_result);
        return operation_result;
    }

    shell_print(shell, "Sensor sample fetched");
    return 0;
}

static int sensor_read(const struct shell* shell, size_t argument_count,
                       char** arguments)
{
    ARG_UNUSED(argument_count);
    ARG_UNUSED(arguments);

    int operation_result = ensure_sensor_device_ready(shell);
    if (operation_result < 0)
    {
        return operation_result;
    }

    struct sensor_value sensor_reading;
    operation_result =
        sensor_channel_get(sensor_device, SENSOR_CHAN_AMBIENT_TEMP, &sensor_reading);
    if (operation_result < 0)
    {
        shell_error(shell, "Sensor channel read failed: %d", operation_result);
        return operation_result;
    }

    shell_print(shell, "Sensor reading: val1=%d, val2=%d",
                sensor_reading.val1, sensor_reading.val2);
    return 0;
}

static int sensor_info(const struct shell* shell, size_t argument_count,
                       char** arguments)
{
    ARG_UNUSED(argument_count);
    ARG_UNUSED(arguments);

    shell_print(shell, "Device: %s", sensor_device->name);
    shell_print(shell, "Ready: %s",
                device_is_ready(sensor_device) ? "yes" : "no");
    return 0;
}

static int sensor_set(const struct shell* shell, size_t const argument_count,
                      char** arguments)
{
    const uint32_t maximum_counter_value = UINT32_MAX;

    if (argument_count != 2)
    {
        shell_error(shell, "Usage: sensor set <value> (0-%u)",
                    maximum_counter_value);
        return -EINVAL;
    }

    int conversion_error = 0;
    unsigned long long const parsed_value =
        shell_strtoull(arguments[1], 10, &conversion_error);
    if (conversion_error != 0)
    {
        shell_error(shell, "Invalid counter value '%s': %d",
                    arguments[1], conversion_error);
        return conversion_error;
    }

    if (parsed_value > maximum_counter_value)
    {
        shell_error(shell, "Value must be from 0 to %u",
                    maximum_counter_value);
        return -ERANGE;
    }

    int operation_result = ensure_sensor_device_ready(shell);
    if (operation_result < 0)
    {
        return operation_result;
    }

    operation_result =
        our_driver_set_counter(sensor_device, (uint32_t)parsed_value);
    if (operation_result < 0)
    {
        shell_error(shell, "Failed to set sensor counter: %d", operation_result);
        return operation_result;
    }

    shell_print(shell, "Sensor counter set to %u", (uint32_t)parsed_value);
    return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sensor_subcommands,
    SHELL_CMD(fetch, NULL, "Fetch a sensor sample",
              sensor_fetch),
    SHELL_CMD(read, NULL, "Read the sensor channel",
              sensor_read),
    SHELL_CMD(info, NULL, "Show sensor device name and readiness",
              sensor_info),
    SHELL_CMD_ARG(set, NULL, "Set the per-instance counter: set <value>",
                  sensor_set, 2, 0),
    SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(sensor, &sensor_subcommands,
                   "Sensor driver commands", NULL);
