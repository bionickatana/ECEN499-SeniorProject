#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <stdio.h>

#include "tasks/status_light.hpp"
#include "tasks/max6675.hpp"
#include "tasks/lcd1602.hpp"

namespace {

void print_temperature(uint8_t channel, const Max6675& thermocouple) {
    if (!thermocouple.has_valid_reading()) {
        printf("TC%u=%s raw=0x%04X",
               channel,
               thermocouple.thermocouple_is_open() ? "OPEN" : "FRAME",
               thermocouple.get_raw_data());
        return;
    }

    // Avoid printf floating-point support, which is disabled in some Pico SDK builds.
    const int temperature_tenths =
        static_cast<int>(thermocouple.get_temperature_f() * 10.0f + 0.5f);
    printf("TC%u=%d.%dF raw=0x%04X",
           channel,
           temperature_tenths / 10,
           temperature_tenths % 10,
           thermocouple.get_raw_data());
}

void print_temperatures(const Max6675& thermocouple01,
                        const Max6675& thermocouple02,
                        const Max6675& thermocouple03,
                        const Max6675& thermocouple04) {
    print_temperature(1, thermocouple01);
    printf("  ");
    print_temperature(2, thermocouple02);
    printf("  ");
    print_temperature(3, thermocouple03);
    printf("  ");
    print_temperature(4, thermocouple04);
    printf("\n");
}

uint8_t sensor_error_mask(const Max6675& thermocouple01,
                          const Max6675& thermocouple02,
                          const Max6675& thermocouple03,
                          const Max6675& thermocouple04) {
    const Max6675* thermocouples[] = {
        &thermocouple01, &thermocouple02, &thermocouple03, &thermocouple04
    };
    uint8_t error_mask = 0;

    for (uint8_t channel = 0; channel < 4; channel++) {
        if (!thermocouples[channel]->has_valid_reading()) {
            error_mask |= 1u << channel;
        }
    }
    return error_mask;
}

} // namespace

int main() {
    stdio_init_all();

    // Global SPI setup //
    // Note that the configuration for the pins is in the CMakeLists.txt file.
    spi_init(TC_SPI_PORT, TC_SPI_BAUDRATE_HZ);

    // 2. Assign the GPIO functions to SPI mode for SCK and MISO
    gpio_set_function(TC_SPI_SCK, GPIO_FUNC_SPI);
    gpio_set_function(TC_SPI_MISO, GPIO_FUNC_SPI);

    // Global status object setup //
    StatusObject status = OK;


    // Status Light setup //
    StatusLight statusLight;

    // Sensor setup //
    Max6675 thermocouple01(TC_SPI_PORT, TC_SPI_CS01, TC_SPI_SCK, TC_SPI_MISO);
    Max6675 thermocouple02(TC_SPI_PORT, TC_SPI_CS02, TC_SPI_SCK, TC_SPI_MISO);
    Max6675 thermocouple03(TC_SPI_PORT, TC_SPI_CS03, TC_SPI_SCK, TC_SPI_MISO);
    Max6675 thermocouple04(TC_SPI_PORT, TC_SPI_CS04, TC_SPI_SCK, TC_SPI_MISO);

    // LCD setup //
    Lcd1602 lcd(LCD_I2C_PORT, LCD_SDA, LCD_SCL, LCD_ADDR, LCD_POWER_PIN);
    uint32_t last_usb_report = 0;

    while(true) {
        thermocouple01.run(&status);
        thermocouple02.run(&status);
        thermocouple03.run(&status);
        thermocouple04.run(&status);
        const uint8_t error_mask = sensor_error_mask(
            thermocouple01, thermocouple02, thermocouple03, thermocouple04);
        status = error_mask == 0 ? OK : SENSOR_ERROR;
        lcd.set_temperature(0, thermocouple01.get_temperature_f());
        lcd.set_temperature(1, thermocouple02.get_temperature_f());
        lcd.set_temperature(2, thermocouple03.get_temperature_f());
        lcd.set_temperature(3, thermocouple04.get_temperature_f());
        lcd.set_sensor_error_mask(error_mask);
        lcd.run(&status);
        statusLight.run(&status);

        const uint32_t current_time = to_ms_since_boot(get_absolute_time());
        if (current_time > last_usb_report + MAX6675_TASK_TIMER) {
            last_usb_report = current_time;
            print_temperatures(thermocouple01, thermocouple02,
                               thermocouple03, thermocouple04);
        }
    }
}
