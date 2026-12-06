#include "gpio_driver.hpp"
#include "driver/gpio.h"


OutputPin::OutputPin(gpio_num_t pin) : pin_(pin) {
	gpio_config_t config = {
		.pin_bit_mask = (1ULL << pin),
		.mode = GPIO_MODE_OUTPUT,
		.pull_up_en = GPIO_PULLUP_DISABLE,
		.pull_down_en = GPIO_PULLDOWN_DISABLE,
		.intr_type = GPIO_INTR_DISABLE
	};
	gpio_config(&config);
	state_ = 0;
	gpio_set_level(pin_, 0);
}
void OutputPin::write(bool high) {
	gpio_set_level(pin_, high);
	state_ = high;
}
bool OutputPin::get_state() const {
	return state_;
}

InputPin::InputPin(gpio_num_t pin) : pin_(pin) {
	gpio_config_t config = {
		.pin_bit_mask = (1ULL << pin),
		.mode = GPIO_MODE_INPUT,
		.pull_up_en = GPIO_PULLUP_DISABLE,
		.pull_down_en = GPIO_PULLDOWN_DISABLE,
		.intr_type = GPIO_INTR_DISABLE
	};
	gpio_config(&config);
}
bool InputPin::read() const {
	return gpio_get_level(pin_) != 0;
}

BidirectionalPin::BidirectionalPin(gpio_num_t pin) : pin_(pin) {
	config.pin_bit_mask = (1ULL << pin);
	gpio_config(&config);
	type_ = input_pin;
	state_ = 0;
}
void BidirectionalPin::write(bool high) {
	if(type_ == output_pin) {
		gpio_set_level(pin_, high);
		state_ = high;
	} else {
		stop_all_operations();
	}
}
bool BidirectionalPin::get_state() const {
	if(type_ == output_pin) {
		return state_;
	} else {
		stop_all_operations();
	}
}
bool BidirectionalPin::read() const {
	if(type_ == input_pin) {
		return gpio_get_level(pin_) != 0;
	} else {
		stop_all_operations();
	}
}
void BidirectionalPin::set_type(gpio_type type) {
	if(type_ != type) {
		if(type == output_pin) {
			gpio_set_level(pin_, state_);
			gpio_set_direction(pin_, GPIO_MODE_OUTPUT);
		} else {
			gpio_set_direction(pin_, GPIO_MODE_INPUT);
		}
	}
	type_ = type;
}
BidirectionalPin::gpio_type BidirectionalPin::get_type() const {
	return type_;
}



void stop_all_operations() {
	OutputPin led{GPIO_NUM_13}; // external led
	while(true) {
		led.write(1);
		sleep_ms(300);
		led.write(0);
		sleep_ms(300);
	}
}






