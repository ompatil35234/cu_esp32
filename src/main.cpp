#include "driver/gpio.h"
#include "gpio_driver.hpp"
#include "portmacro.h"
#include "soc/gpio_num.h"
#include <cstdint>

__asm__(R"(
    .section .data.ruca_ram,"aw",@progbits
    .balign 4
    .global ruca_ram
    .type ruca_ram, @object
ruca_ram:
    .incbin "rams/empty.ram"
    .fill 65536 - (. - ruca_ram), 1, 0
    .size ruca_ram, 65536
)");

extern uint8_t ruca_ram[65536];

uint8_t ruca_reg[16] = { 0, 0, 0, 0,
	0, 0, 0, 0,
	0, 0, 0, 0,
	0, 0, 0, 0 };

static inline void delay_100ns(void) {
    __asm volatile("nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop");
}

constexpr gpio_num_t GPIO_SCREEN_DIN = GPIO_NUM_13;
constexpr gpio_num_t GPIO_SCREEN_CS = GPIO_NUM_12;
constexpr gpio_num_t GPIO_SCREEN_CLK = GPIO_NUM_14;

constexpr gpio_num_t GPIO_BUTTON_0 = GPIO_NUM_23;
constexpr gpio_num_t GPIO_BUTTON_1 = GPIO_NUM_36;
constexpr gpio_num_t GPIO_BUTTON_2 = GPIO_NUM_39;
constexpr gpio_num_t GPIO_BUTTON_3 = GPIO_NUM_34;


constexpr gpio_num_t GPIO_BIT0 = GPIO_NUM_15;
constexpr gpio_num_t GPIO_BIT1 = GPIO_NUM_4;
constexpr gpio_num_t GPIO_BIT2 = GPIO_NUM_16;
constexpr gpio_num_t GPIO_BIT3 = GPIO_NUM_17;
constexpr gpio_num_t GPIO_BIT4 = GPIO_NUM_18;
constexpr gpio_num_t GPIO_BIT5 = GPIO_NUM_19;
constexpr gpio_num_t GPIO_BIT6 = GPIO_NUM_21;
constexpr gpio_num_t GPIO_BIT7 = GPIO_NUM_22;


constexpr gpio_num_t GPIO_WRITE_LATCH = GPIO_NUM_2;
constexpr gpio_num_t GPIO_READ_LATCH = GPIO_NUM_5;


constexpr gpio_num_t GPIO_MOV_REG_SIG = GPIO_NUM_27;
constexpr gpio_num_t GPIO_WRITE_REG_SIG = GPIO_NUM_26;
constexpr gpio_num_t GPIO_READ_RAM_SIG = GPIO_NUM_25;
constexpr gpio_num_t GPIO_WRITE_RAM_SIG = GPIO_NUM_33;
constexpr gpio_num_t GPIO_ALU_OP_SIG = GPIO_NUM_32;
constexpr gpio_num_t GPIO_OP_SIG = GPIO_NUM_35;


constexpr uint8_t ADD_ALU_ID = 0;
// !A | !B | ~carry | 0 or carry
constexpr uint8_t BIN_OP_ADD_MASK = 0b0000;
constexpr uint8_t BIN_OP_ADC_MASK = 0b0010;
constexpr uint8_t BIN_OP_SUB_MASK = 0b0101;
constexpr uint8_t BIN_OP_SBB_MASK = 0b0111;
constexpr uint8_t UN_OP_NEG_MASK =  0b1001; // A = %rX, B = %r0
constexpr uint8_t UN_OP_INC_MASK =  0b0001; // A = %rX, B = %r0
constexpr uint8_t UN_OP_DEC_MASK =  0b0100; // A = %rX, B = %r0

constexpr uint8_t LOG_ALU_ID = 1;
// !A | !B | op (and=0 xor=1) | !out
constexpr uint8_t BIN_OP_AND_MASK =   0b0000;
constexpr uint8_t BIN_OP_NAND_MASK =  0b0001;
constexpr uint8_t BIN_OP_OR_MASK =    0b1101;
constexpr uint8_t BIN_OP_NOR_MASK =   0b1100;
constexpr uint8_t BIN_OP_IMP_MASK =   0b0101;
constexpr uint8_t BIN_OP_NIMP_MASK =  0b0100;
constexpr uint8_t BIN_OP_RIMP_MASK =  0b1001;
constexpr uint8_t BIN_OP_RNIMP_MASK = 0b1000;
constexpr uint8_t BIN_OP_XOR_MASK =   0b0010;
constexpr uint8_t BIN_OP_XNOR_MASK =  0b0011;
constexpr uint8_t UN_OP_NOT_MASK =    0b0101; // A = %rX, B = %r0
constexpr uint8_t UN_OP_MOV_MASK =    0b0100; // A = %rX, B = %r0

constexpr uint8_t BIT_ALU_ID = 2;
// 0 | dir (l=0 r=1) | ins | roll
constexpr uint8_t UN_OP_SHL_MASK = 0b0000;
constexpr uint8_t UN_OP_SHR_MASK = 0b0100;
constexpr uint8_t UN_OP_SAR_MASK = 0b0110;
constexpr uint8_t UN_OP_ROL_MASK = 0b0001;
constexpr uint8_t UN_OP_ROR_MASK = 0b0101;

constexpr uint8_t INS_ALU_ID = 3;
// !A | swap | op (clz=0 pcnt=1) | 0
constexpr uint8_t UN_OP_CLZ_MASK =  0b0000;
constexpr uint8_t UN_OP_CTZ_MASK =  0b0100;
constexpr uint8_t UN_OP_CLO_MASK =  0b1000;
constexpr uint8_t UN_OP_CTO_MASK =  0b1100;
constexpr uint8_t UN_OP_PCNT_MASK = 0b0010;
constexpr uint8_t UN_OP_ZCNT_MASK = 0b1010;


constexpr uint16_t PORT_SCREEN_Y = 0xFF00;
constexpr uint16_t PORT_SCREEN = 0xFF01;
constexpr uint16_t PORT_BUTTONS = 0xFF02;


constexpr uint settle_us = 10;
constexpr uint on_time_us = 200;
constexpr uint off_time_us = 100;

class BidirectionalBus8 {
private:
	BidirectionalBus8();
public:
	static BidirectionalPin bit0; // MSB
	static BidirectionalPin bit1;
	static BidirectionalPin bit2;
	static BidirectionalPin bit3;
	static BidirectionalPin bit4;
	static BidirectionalPin bit5;
	static BidirectionalPin bit6;
	static BidirectionalPin bit7;
	
	static OutputPin write_latch;
	static InputPin read_latch;

	static void set_all_input() {
		bit0.set_type(BidirectionalPin::input_pin);
		bit1.set_type(BidirectionalPin::input_pin);
		bit2.set_type(BidirectionalPin::input_pin);
		bit3.set_type(BidirectionalPin::input_pin);
		bit4.set_type(BidirectionalPin::input_pin);
		bit5.set_type(BidirectionalPin::input_pin);
		bit6.set_type(BidirectionalPin::input_pin);
		bit7.set_type(BidirectionalPin::input_pin);
	}

	static void set_all_output() {
		bit0.set_type(BidirectionalPin::output_pin);
		bit1.set_type(BidirectionalPin::output_pin);
		bit2.set_type(BidirectionalPin::output_pin);
		bit3.set_type(BidirectionalPin::output_pin);
		bit4.set_type(BidirectionalPin::output_pin);
		bit5.set_type(BidirectionalPin::output_pin);
		bit6.set_type(BidirectionalPin::output_pin);
		bit7.set_type(BidirectionalPin::output_pin);
	}

	static bool write_byte(uint8_t byte) {
		if(read_latch.read()) {
			stop_all_operations();
			return false;
		}
		set_all_output();
		bit0.write(byte & 0x80);
		bit1.write(byte & 0x40);
		bit2.write(byte & 0x20);
		bit3.write(byte & 0x10);
		bit4.write(byte & 0x08);
		bit5.write(byte & 0x04);
		bit6.write(byte & 0x02);
		bit7.write(byte & 0x01);
		sleep_us(settle_us);
		write_latch.write(1);
		if(read_latch.read()) {
			set_all_input();
			stop_all_operations();
			return false;
		}
		sleep_us(on_time_us);
		write_latch.write(0);
		set_all_input();
		sleep_us(off_time_us);

		return true;
	}

	static bool read_byte(uint8_t &byte, bool wait_falling = true) {
		// default state is all input
		if(read_latch.read()) {
			stop_all_operations();
			return false;
		}
		while(!read_latch.read()) {
			nop_sleep_64ns();
		}
		byte = 0;
		byte |= bit0.read() << 7;
		byte |= bit1.read() << 6;
		byte |= bit2.read() << 5;
		byte |= bit3.read() << 4;
		byte |= bit4.read() << 3;
		byte |= bit5.read() << 2;
		byte |= bit6.read() << 1;
		byte |= bit7.read() << 0;
		if(wait_falling) {
			while(read_latch.read()) {
				nop_sleep_64ns();
			}
		}

		return true;
	}
};

BidirectionalPin BidirectionalBus8::bit0{GPIO_BIT0};
BidirectionalPin BidirectionalBus8::bit1{GPIO_BIT1};
BidirectionalPin BidirectionalBus8::bit2{GPIO_BIT2};
BidirectionalPin BidirectionalBus8::bit3{GPIO_BIT3};
BidirectionalPin BidirectionalBus8::bit4{GPIO_BIT4};
BidirectionalPin BidirectionalBus8::bit5{GPIO_BIT5};
BidirectionalPin BidirectionalBus8::bit6{GPIO_BIT6};
BidirectionalPin BidirectionalBus8::bit7{GPIO_BIT7};

OutputPin BidirectionalBus8::write_latch{GPIO_WRITE_LATCH};
InputPin BidirectionalBus8::read_latch{GPIO_READ_LATCH};




void max7219_send_raw(uint8_t reg, uint8_t data, OutputPin &din, OutputPin &cs, OutputPin &clk) {
    uint16_t packet = ((uint16_t)reg << 8) | data;

	cs.write(0);
    delay_100ns();

    for (int i = 15; i >= 0; i--) {
		clk.write(0);
		din.write((packet & (1u << i)));
        delay_100ns();
		clk.write(1);
        delay_100ns();
    }

	din.write(0);
	clk.write(0);
	cs.write(1);
    delay_100ns();
}

void max7219_init(OutputPin &din, OutputPin &cs, OutputPin &clk) {
	din.write(0);
	cs.write(0);
	clk.write(0);
	max7219_send_raw(0x0C, 0x00, din, cs, clk); // Shutdown
	max7219_send_raw(0x0F, 0x00, din, cs, clk); // Display Test Off
    max7219_send_raw(0x09, 0x00, din, cs, clk); // No decode
	max7219_send_raw(0x0B, 0x07, din, cs, clk); // Scan 8 digits
	max7219_send_raw(0x0A, 0x05, din, cs, clk); // Intensity

    for (uint8_t row = 1; row <= 8; row++) {
        max7219_send_raw(row, 0x00, din, cs, clk);
    }
	max7219_send_raw(0x0C, 0x01, din, cs, clk); // Normal Operation
}

void max7219_set_row(uint8_t y, uint8_t state, OutputPin &din, OutputPin &cs, OutputPin &clk) {
    if (y > 7) { return; }

    max7219_send_raw(y + 1, state, din, cs, clk);

}

void wait_off(InputPin &pin) {
	while(pin.read()) { }
}

void write_reg_helper(uint8_t reg, uint8_t val) {
	if(reg & 0xF0) {
		stop_all_operations();
	}
	if(reg == 0) { return; }
	ruca_reg[reg] = val;
}
uint8_t get_reg_helper(uint8_t reg) {
	if(reg & 0xF0) {
		stop_all_operations();
	}
	if(reg == 0) { return 0; }
	return ruca_reg[reg];
}





extern "C" void app_main(void) {
	portDISABLE_INTERRUPTS(); // tick perfection

	OutputPin screen_din{GPIO_SCREEN_DIN};
	OutputPin screen_cs{GPIO_SCREEN_CS};
	OutputPin screen_clk{GPIO_SCREEN_CLK};

	gpio_pullup_dis(GPIO_NUM_5);

	max7219_init(screen_din, screen_cs, screen_clk);
	InputPin write_reg_sig{GPIO_WRITE_REG_SIG};
	InputPin read_ram_sig{GPIO_READ_RAM_SIG};
	InputPin write_ram_sig{GPIO_WRITE_RAM_SIG};
	InputPin alu_op_sig{GPIO_ALU_OP_SIG};
	InputPin op_sig{GPIO_OP_SIG};

	InputPin button0{GPIO_BUTTON_0};
	InputPin button1{GPIO_BUTTON_1};
	InputPin button2{GPIO_BUTTON_2};
	InputPin button3{GPIO_BUTTON_3};

	uint8_t screen_Y = 0;
	uint8_t screen_bytes[8] = { 0, 0, 0, 0,
		0, 0, 0, 0};
	bool CF = 0, ZF = 0, OF = 0, SF = 0;

	max7219_set_row(1, 0xFF, screen_din, screen_cs, screen_clk);

	while(!BidirectionalBus8::read_latch.read()) {
		sleep_us(100);
	}
	BidirectionalBus8::write_latch.write(1);
	wait_off(BidirectionalBus8::read_latch);
	BidirectionalBus8::write_latch.write(0);

	while(true) {
		while(!op_sig.read()) { }
		if(write_reg_sig.read()) {
			uint8_t reg, val;
			BidirectionalBus8::read_byte(reg);
			BidirectionalBus8::read_byte(val);
			if(reg & 0xF0) {
				stop_all_operations();
			}
			if(reg != 0) {
				ruca_reg[reg] = val;
			}

			wait_off(op_sig);
			continue;
		}
		if(read_ram_sig.read()) {
			uint8_t hi, lo, reg;
			BidirectionalBus8::read_byte(hi);
			BidirectionalBus8::read_byte(lo);
			BidirectionalBus8::read_byte(reg);


			if(hi == 0xFF) { // mmio
				if(lo == 0) {
					write_reg_helper(reg, screen_Y);
				} else if(lo == 1) {
					write_reg_helper(reg, screen_bytes[screen_Y]);
				} else if(lo == 2) {
					write_reg_helper(reg,
							(button0.read() << 3) | (button1.read() << 2) |
							(button2.read() << 1) | (button3.read()));
				} else {
					stop_all_operations();
				}
			} else {
				write_reg_helper(reg, ruca_ram[(hi << 8) | lo]);
			}
			wait_off(op_sig);
			continue;
		}
		if(write_ram_sig.read()) {
			uint8_t hi, lo, reg;
			BidirectionalBus8::read_byte(hi);
			BidirectionalBus8::read_byte(lo);
			BidirectionalBus8::read_byte(reg);
			uint8_t val = get_reg_helper(reg);
			if(hi == 0xFF) { // mmio
				if(lo == 0) {
					screen_Y = val % 8;
				} else if(lo == 1) {
					screen_bytes[screen_Y] = val;
					max7219_set_row(screen_Y, val, screen_din, screen_cs, screen_clk);
					screen_Y = (screen_Y + 1) % 8;
				} else {
					stop_all_operations();
				}
			} else {
				ruca_ram[(hi << 8) | lo] = val;
			}
			wait_off(op_sig);
			continue;
		}
		if(alu_op_sig.read()) {
			// only support ALU 0 ops for now
			uint8_t regA, regB, regC, alu_id, op_mask;
			BidirectionalBus8::read_byte(regA);
			BidirectionalBus8::read_byte(regC);
			BidirectionalBus8::read_byte(op_mask);
			regB = regA & 0x0F;
			regA = regA >> 4;
			alu_id = regC & 0x0F;
			regC = regC >> 4;
			if(alu_id != 0 || op_mask & 0xF0) {
				stop_all_operations();
			}
			wait_off(op_sig);
			sleep_us(settle_us);
			uint8_t valA = get_reg_helper(regA);
			uint8_t valB = get_reg_helper(regB);
			if(op_mask & 0b1000) {
				valA = ~valA;
			}
			if(op_mask & 0b0100) {
				valB = ~valB;
			}
			bool carry = 0;
			if(op_mask & 0b0010) {
				carry = CF;
			}
			if(op_mask & 0b0001) {
				carry = !carry;
			}
			uint16_t sum = (uint16_t)valA + valB + carry;
			uint8_t lower_sum = (valA & 0x7F) + (valB & 0x7F) + carry;
			uint8_t res = sum;
			CF = (sum >> 8) & 0x01;
			OF = ((lower_sum >> 7) & 0x01) ^ CF;
			SF = res >> 7;
			ZF = res == 0;
			write_reg_helper(regC, res);
			BidirectionalBus8::write_byte((CF << 3) | (OF << 2) | (SF << 1) | ZF); // COSZ
			continue;
		}
		stop_all_operations();
	}
}












