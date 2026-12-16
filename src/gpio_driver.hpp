#pragma once

#include "driver/gpio.h"
#include "esp_rom_sys.h"

typedef unsigned int uint;

inline void sleep_ms(uint ms) {
	esp_rom_delay_us(ms * 1000);
}

inline void sleep_us(uint us) {
	esp_rom_delay_us(us);
}

inline void nop_sleep_64ns() {
	__asm volatile("nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop");
	__asm volatile("nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop");
}
inline void nop_sleep_32ns() {
	__asm volatile("nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop");
}


class OutputPin {
	uint32_t mask_;
	volatile uint32_t* set_reg_;
	volatile uint32_t* clr_reg_;
    bool state_ = false;
public:
    explicit OutputPin(gpio_num_t pin, bool state = false);
	inline __attribute__((always_inline)) void write(bool high) {
		if (high) {
			*set_reg_ = mask_;
		} else {
			*clr_reg_ = mask_;
		}
		state_ = high;
	}
	inline bool get_state() const {
		return state_;
	}
};

class InputPin {
	uint32_t mask_;
    const volatile uint32_t* in_reg_;
public:
    explicit InputPin(gpio_num_t pin);
    inline __attribute__((always_inline)) bool read() const {
		return (*in_reg_ & mask_) != 0;
	};
};


[[noreturn]] void stop_all_operations();






