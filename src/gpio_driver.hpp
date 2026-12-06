#pragma once

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "freertos/task.h"
#include "esp_sleep.h"

typedef unsigned int uint;

inline void sleep_ms(uint ms) {
	esp_rom_delay_us(ms * 1000);
}

inline void sleep_us(uint us) {
	esp_rom_delay_us(us);
}

inline void nop_sleep_64ns() {
	__asm volatile("nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop");
}


class OutputPin {
    gpio_num_t pin_;
    bool state_;
public:
    explicit OutputPin(gpio_num_t pin);
	void write(bool high);
	bool get_state() const;
};

class InputPin {
    gpio_num_t pin_;
public:
    explicit InputPin(gpio_num_t pin);
    bool read() const;
};

class BidirectionalPin {
public:
	enum gpio_type { input_pin, output_pin };
private:
	gpio_num_t pin_;
	gpio_type type_;
	bool state_;
	gpio_config_t config = {
		.pin_bit_mask = 0,
		.mode = GPIO_MODE_INPUT,
		.pull_up_en = GPIO_PULLUP_DISABLE,
		.pull_down_en = GPIO_PULLDOWN_DISABLE,
		.intr_type = GPIO_INTR_DISABLE
	};
public:
    explicit BidirectionalPin(gpio_num_t pin);
	void write(bool high);
	bool get_state() const;
	bool read() const;
	void set_type(gpio_type type);
	gpio_type get_type() const;
};

[[noreturn]] void stop_all_operations();







