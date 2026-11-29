#ifndef OUR_DRIVER_H
#define OUR_DRIVER_H

#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

#ifdef __cplusplus
extern "C" {
#endif

__subsystem struct our_driver_extension_driver_api {
    struct sensor_driver_api sensor_api;
    int (*increment_counter)(const struct device *sensor_device,
                             uint32_t *counter_value);
    int (*set_counter)(const struct device *sensor_device,
                       uint32_t counter_value);
};

DEVICE_API_EXTENDS(our_driver_extension, sensor, sensor_api);

int our_driver_increment_counter(const struct device *sensor_device,
                                 uint32_t *counter_value);
int our_driver_set_counter(const struct device *sensor_device,
                           uint32_t counter_value);

#ifdef __cplusplus
}
#endif

#endif
