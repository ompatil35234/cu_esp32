#include "soc/gpio_struct.h"

#include "gpio_driver.hpp"


OutputPin::OutputPin(gpio_num_t pin, bool state) : state_(state) {
	gpio_reset_pin(pin);
	gpio_set_direction(pin, GPIO_MODE_OUTPUT);

	if (pin < 32) {
		mask_ = (1UL << pin);
		set_reg_ = &GPIO.out_w1ts;
		clr_reg_ = &GPIO.out_w1tc;
	} else {
		mask_ = (1UL << (pin - 32));
		set_reg_ = &GPIO.out1_w1ts.val;
		clr_reg_ = &GPIO.out1_w1tc.val;
	}
	write(state);
}

InputPin::InputPin(gpio_num_t pin) {
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << pin),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&config);

    if (pin < 32) {
        mask_ = (1UL << pin);
        in_reg_ = &GPIO.in;
    } else {
        mask_ = (1UL << (pin - 32));
        in_reg_ = &GPIO.in1.val;
    }
}


void stop_all_operations() {
	OutputPin led{GPIO_NUM_15};

	while(true) {
		led.write(1);
		sleep_ms(300);
		led.write(0);
		sleep_ms(300);
	}
}






