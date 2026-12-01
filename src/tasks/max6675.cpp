#include "max6675.hpp"

Max6675::Max6675(spi_inst_t *spi, uint pin_cs, uint pin_sck, uint pin_miso) {
    spi_port = spi;
    cs_pin = pin_cs;
    sck_pin = pin_sck;
    miso_pin = pin_miso;
    last_run = 0;
    current_temperature = 0.0f;
    raw_data = 0;
    valid_reading = false;
    thermocouple_open = false;
    frame_corrupt = false;

    // Use the conservative shared-bus rate configured in CMake.
    spi_init(spi_port, TC_SPI_BAUDRATE_HZ);

    // Set up GPIO functions for SPI SCK and MISO (SO) pins
    gpio_set_function(sck_pin, GPIO_FUNC_SPI);
    gpio_set_function(miso_pin, GPIO_FUNC_SPI);
    // MISO is shared across all four chips; pull it down so it has a defined
    // rest state instead of floating (and picking up noise) when an unpopulated
    // or deselected channel's CS is asserted.
    gpio_pull_down(miso_pin);

    // Configure Chip Select (CS) pin as an output and set it high (deselected)
    gpio_init(cs_pin);
    gpio_set_dir(cs_pin, GPIO_OUT);
    gpio_put(cs_pin, 1);
}

Max6675::~Max6675() {
    // Optional cleanup logic if needed
}

void Max6675::run(StatusObject* status_object) {
    uint32_t current_time = to_ms_since_boot(get_absolute_time());

    // Non-blocking check for the configured interval
    if (current_time > (last_run + MAX6675_TASK_TIMER)) {
        last_run = current_time;

        // Read 16 bits from the MAX6675 sensor over SPI.
        uint8_t buffer[2] = {0};
        sleep_us(100); // Let the shared bus settle before pulling this chip's CS low
        gpio_put(cs_pin, 0); // Assert Chip Select (active low)
        spi_read_blocking(spi_port, 0xFF, buffer, 2);
        gpio_put(cs_pin, 1); // Deassert Chip Select

        // Combine the two bytes into a 16-bit word (MSB first)
        raw_data = (buffer[0] << 8) | buffer[1];

        // Bit D15 is a dummy sign bit the chip always drives low; if it's set,
        // the frame was corrupted in transit (noise/bus glitch), so discard it.
        frame_corrupt = (raw_data & 0x8000) != 0;

        // Check Bit D2: Thermocouple input open detector (1 = disconnected/open)
        thermocouple_open = (raw_data & 0x04) != 0;
        valid_reading = !frame_corrupt && !thermocouple_open;

        if (frame_corrupt) {
            *status_object = SENSOR_ERROR;
        } else if (thermocouple_open) {
            // Update your status object pointer here if an error occurs, e.g.:
            *status_object = SENSOR_ERROR;
        } else {
            // Extract temperature bits (D14 down to D3) -> 12 bits, 0.25°C per LSB
            uint16_t temp_bits = (raw_data >> 3) & 0x0FFF;
            current_temperature = temp_bits * 0.25f;
        }
    }
}

float Max6675::get_temperature() const {
    return current_temperature;
}

float Max6675::get_temperature_f() const {
    return (current_temperature * (9.0 / 5.0)) + 32;
}

uint16_t Max6675::get_raw_data() const {
    return raw_data;
}

bool Max6675::has_valid_reading() const {
    return valid_reading;
}

bool Max6675::thermocouple_is_open() const {
    return thermocouple_open;
}

bool Max6675::frame_is_corrupt() const {
    return frame_corrupt;
}
