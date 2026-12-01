#pragma once

#include <stdint.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "status.hpp"

#define MAX6675_TASK_TIMER 1000 // Task interval in milliseconds (1 second)

class Max6675 {
public:
    Max6675(spi_inst_t *spi, uint pin_cs, uint pin_sck, uint pin_miso);
    ~Max6675();

    void run(StatusObject* status_object);
    float get_temperature() const;
    float get_temperature_f() const;
    uint16_t get_raw_data() const;
    bool has_valid_reading() const;
    bool thermocouple_is_open() const;
    bool frame_is_corrupt() const;
private:
    spi_inst_t *spi_port;
    uint cs_pin;
    uint sck_pin;
    uint miso_pin;
    uint32_t last_run;
    float current_temperature;
    uint16_t raw_data;
    bool valid_reading;
    bool thermocouple_open;
    bool frame_corrupt;
};
