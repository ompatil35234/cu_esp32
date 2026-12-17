#include "driver/gpio.h"
#include "esp_timer.h"
#include "portmacro.h"
#include "soc/gpio_num.h"
#include <cstdint>

#include "gpio_driver.hpp"


constexpr uint8_t ADD_ALU_ID = 0;
// !A | !B | !carry | 0 or carry
constexpr uint8_t BIN_OP_ADD_MASK =  0b0000;
constexpr uint8_t BIN_OP_ADC_MASK =  0b0001;
constexpr uint8_t BIN_OP_SUB_MASK =  0b0110;
constexpr uint8_t BIN_OP_SBB_MASK =  0b0111;
constexpr uint8_t BIN_OP_RSUB_MASK = 0b1010;
constexpr uint8_t BIN_OP_RSBB_MASK = 0b1011;
constexpr uint8_t UN_OP_NEG_MASK =   0b1010; // A = %rX, B = %r0
constexpr uint8_t UN_OP_INC_MASK =   0b0010; // A = %rX, B = %r0
constexpr uint8_t UN_OP_DEC_MASK =   0b0100; // A = %rX, B = %r0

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
// unused (any value) | dir (l=0 r=1) | ins | roll
constexpr uint8_t UN_OP_SHL_MASK = 0b0000;
constexpr uint8_t UN_OP_SHR_MASK = 0b0100;
constexpr uint8_t UN_OP_SAR_MASK = 0b0110;
constexpr uint8_t UN_OP_ROL_MASK = 0b0001;
constexpr uint8_t UN_OP_ROR_MASK = 0b0101;



constexpr uint8_t BRH_JMP = 0x00;
constexpr uint8_t BRH_JNVR = 0x01;
constexpr uint8_t BRH_JZ = 0x02;
constexpr uint8_t BRH_JNZ = 0x03;
constexpr uint8_t BRH_JO = 0x04;
constexpr uint8_t BRH_JNO = 0x05;
constexpr uint8_t BRH_JS = 0x06;
constexpr uint8_t BRH_JNS = 0x07;
constexpr uint8_t BRH_JB = 0x08;
constexpr uint8_t BRH_JNB = 0x09;
constexpr uint8_t BRH_JA = 0x0a;
constexpr uint8_t BRH_JNA = 0x0b;
constexpr uint8_t BRH_JL = 0x0c;
constexpr uint8_t BRH_JNL = 0x0d;
constexpr uint8_t BRH_JGE = 0x0e;
constexpr uint8_t BRH_JNGE = 0x0f;


constexpr uint16_t PORT_SCREEN_Y = 0xFF00;
constexpr uint16_t PORT_SCREEN = 0xFF01;
constexpr uint16_t PORT_BUTTONS = 0xFF02;
constexpr uint16_t PORT_TIMER_RESET = 0xFF03;
constexpr uint16_t PORT_TIMER_S_256 = 0xFF05;
constexpr uint16_t PORT_TIMER_S_65536 = 0xFF06;

constexpr uint settle_us = 10;
constexpr uint on_time_us = 200;
constexpr uint off_time_us = 100;


enum Register : uint8_t {
	R0 = 0, R1, R2, R3, R4, R5, R6, R7,
	R8, R9, R10, R11, R12, R13, R14, R15
};

constexpr gpio_num_t GPIO_WRITE_PIN = GPIO_NUM_21;
constexpr gpio_num_t GPIO_WRITE_CLOCK = GPIO_NUM_3;
constexpr gpio_num_t GPIO_WRITE_SERIAL_CLOCK = GPIO_NUM_1;

constexpr gpio_num_t GPIO_OP_SIG = GPIO_NUM_13;
constexpr gpio_num_t GPIO_WRITE_REG_SIG = GPIO_NUM_12;
constexpr gpio_num_t GPIO_READ_REG_SIG = GPIO_NUM_14;
constexpr gpio_num_t GPIO_WRITE_RAM_SIG = GPIO_NUM_27;
constexpr gpio_num_t GPIO_READ_RAM_SIG = GPIO_NUM_26;

constexpr gpio_num_t GPIO_OUTPUT_ENABLE_CU = GPIO_NUM_18; // default down
constexpr gpio_num_t GPIO_OUTPUT_ENABLE_ALU = GPIO_NUM_19; // default up

constexpr gpio_num_t GPIO_ALU_CLOCK = GPIO_NUM_5;

constexpr gpio_num_t GPIO_ALU_INV_A = GPIO_NUM_2;
constexpr gpio_num_t GPIO_ALU_INV_B = GPIO_NUM_4;
constexpr gpio_num_t GPIO_ALU_INV_CARRY = GPIO_NUM_16;
constexpr gpio_num_t GPIO_ALU_CARRY_SELECT = GPIO_NUM_17;

constexpr gpio_num_t GPIO_ALU_CF = GPIO_NUM_35;
constexpr gpio_num_t GPIO_ALU_OF = GPIO_NUM_34;
constexpr gpio_num_t GPIO_ALU_SF = GPIO_NUM_39;
constexpr gpio_num_t GPIO_ALU_ZF = GPIO_NUM_36;

constexpr gpio_num_t GPIO_SLAVE_ONLINE = GPIO_NUM_22;


OutputPin write_pin{GPIO_WRITE_PIN};
OutputPin write_clock{GPIO_WRITE_CLOCK};
OutputPin write_serial_clock{GPIO_WRITE_SERIAL_CLOCK};

OutputPin op_sig{GPIO_OP_SIG};
OutputPin write_reg_sig{GPIO_WRITE_REG_SIG};
OutputPin read_reg_sig{GPIO_READ_REG_SIG};
OutputPin write_ram_sig{GPIO_WRITE_RAM_SIG};
OutputPin read_ram_sig{GPIO_READ_RAM_SIG};

OutputPin output_enable_cu{GPIO_OUTPUT_ENABLE_CU, 0}; // default and idle, CU enabled
OutputPin output_enable_alu{GPIO_OUTPUT_ENABLE_ALU, 1};

OutputPin alu_clock{GPIO_ALU_CLOCK};
OutputPin alu_inv_a{GPIO_ALU_INV_A};
OutputPin alu_inv_b{GPIO_ALU_INV_B};
OutputPin alu_inv_carry{GPIO_ALU_INV_CARRY};
OutputPin alu_carry_select{GPIO_ALU_CARRY_SELECT};

InputPin alu_cf{GPIO_ALU_CF};
InputPin alu_of{GPIO_ALU_OF};
InputPin alu_sf{GPIO_ALU_SF};
InputPin alu_zf{GPIO_ALU_ZF};

InputPin slave_online{GPIO_SLAVE_ONLINE};


void bus_write_short(uint16_t val) {
	for (int i = 0; i < 16; i++) {
		write_pin.write(val & 1);
		nop_sleep_64ns();
		write_serial_clock.write(1);
		nop_sleep_64ns();
		write_serial_clock.write(0);

		val >>= 1;
	}
	nop_sleep_64ns();
	write_clock.write(1);
	nop_sleep_64ns();
	write_clock.write(0);
	write_pin.write(0);
}

enum output_type { cu_output, alu_output, none_output };
void switch_output_lo(output_type type) {
	// 74HC595 from CU and 74HC244 from alu output to the same bus
	if (type == cu_output) {
		output_enable_alu.write(1);
		nop_sleep_64ns();
		nop_sleep_64ns();
		output_enable_cu.write(0);
	} else if (type == alu_output) {
		output_enable_cu.write(1);
		nop_sleep_64ns();
		nop_sleep_64ns();
		output_enable_alu.write(0);
	} else {
		output_enable_cu.write(1);
		output_enable_alu.write(1);
	}
}



void write_reg(uint8_t val, Register reg) {
	bus_write_short((reg << 12) | val);
	write_reg_sig.write(1);
	op_sig.write(1);
	sleep_us(on_time_us);
	write_reg_sig.write(0);
	op_sig.write(0);
	sleep_us(off_time_us);
}

void read_reg(Register regA, Register regB) {
	bus_write_short((regA << 12) | (regB << 8));
	read_reg_sig.write(1);
	op_sig.write(1);
	sleep_us(on_time_us);
	read_reg_sig.write(0);
	op_sig.write(0);
	sleep_us(off_time_us);
}

void write_ram(Register reg, Register reg_hi, Register reg_lo) {
	bus_write_short((reg << 12) | (reg_hi << 4) | reg_lo);
	write_ram_sig.write(1);
	op_sig.write(1);
	sleep_us(on_time_us);
	write_ram_sig.write(0);
	op_sig.write(0);
	sleep_us(off_time_us);
}

void read_ram(Register reg_hi, Register reg_lo, Register reg) {
	bus_write_short((reg << 12) | (reg_hi << 4) | reg_lo);
	read_ram_sig.write(1);
	op_sig.write(1);
	sleep_us(on_time_us);
	read_ram_sig.write(0);
	op_sig.write(0);
	sleep_us(off_time_us);
}

uint8_t alu_op(Register regA, Register regB, Register regC, uint8_t op_type, uint8_t op_mask) {
	if (op_type != ADD_ALU_ID || (op_mask & 0xF0) != 0) {
		stop_all_operations();
	}
	read_reg(regA, regB);

	alu_inv_a.write(op_mask & 0b1000);
	alu_inv_b.write(op_mask & 0b0100);
	alu_inv_carry.write(op_mask & 0b0010);
	alu_carry_select.write(op_mask & 0b0001);

	sleep_us(10);
	alu_clock.write(1);
	nop_sleep_64ns();
	alu_clock.write(0);
	sleep_us(1);

	switch_output_lo(alu_output);
	write_reg(0, regC);
	switch_output_lo(cu_output);

	return (alu_cf.read() << 3) | (alu_of.read() << 2) | (alu_sf.read() << 1) | alu_zf.read();
}






extern "C" void app_main() {
	switch_output_lo(cu_output);

	while (!slave_online.read()) {
		nop_sleep_64ns();
	}
	sleep_us(off_time_us);

	OutputPin led{GPIO_NUM_15};
	
	led.write(1);

	uint8_t flags_cosz;

	if (!true) { // add
		write_reg(0xCC, R1);
		write_reg(0x99, R2);

		alu_op(R1, R2, R1, ADD_ALU_ID, BIN_OP_ADD_MASK);

		write_reg(PORT_SCREEN >> 8, R3);
		write_reg(PORT_SCREEN & 0xFF, R4);
		write_ram(R1, R3, R4);
	}

	if (!true) { // write_digits
		write_reg(-1, R1);
		write_reg(0xFF, R5);
		write_reg(2, R6);
		write_reg(1, R7);
wd_main_loop:
		read_ram(R5, R6, R2);
		flags_cosz =
			alu_op(R1, R2, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
		if (flags_cosz & 0b0001) { goto wd_main_loop; }
		alu_op(R0, R2, R1, ADD_ALU_ID, BIN_OP_ADD_MASK);
		alu_op(R2, R2, R2, ADD_ALU_ID, BIN_OP_ADD_MASK);
		alu_op(R2, R2, R2, ADD_ALU_ID, BIN_OP_ADD_MASK);
		alu_op(R2, R2, R2, ADD_ALU_ID, BIN_OP_ADD_MASK);
		write_reg(8, R3);
		alu_op(R2, R3, R3, ADD_ALU_ID, BIN_OP_ADD_MASK);
wd_print_loop:
		read_ram(R0, R2, R4);
		write_ram(R4, R5, R7);
		alu_op(R0, R2, R2, ADD_ALU_ID, UN_OP_INC_MASK);
		flags_cosz =
			alu_op(R3, R2, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
		if ((flags_cosz & 0b1001) == 0b1000) { goto wd_print_loop; }
		goto wd_main_loop;
	}

	if (!true) { // animation
		write_reg(0x1F, R7);
		write_reg(64, R8);
		write_reg(8, R9);
		write_reg(0xFF, R10);
		write_reg(1, R11);
		write_reg(3, R12);
		write_reg(5, R13);
an_start:
		write_reg(0, R1);
an_outer_loop:
		alu_op(R0, R1, R2, ADD_ALU_ID, BIN_OP_ADD_MASK);
		alu_op(R1, R9, R1, ADD_ALU_ID, BIN_OP_ADD_MASK);
an_inner_loop:
		read_ram(R0, R2, R3);
		write_ram(R3, R10, R11);
		alu_op(R2, R0, R2, ADD_ALU_ID, UN_OP_INC_MASK);
		flags_cosz = alu_op(R1, R2, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
		if ((flags_cosz & 0b1001) == 0b1000) { goto an_inner_loop; }

		write_ram(R0, R10, R12);
an_sleep_loop:
		read_ram(R10, R13, R6);
		flags_cosz = alu_op(R7, R6, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
		if (flags_cosz & 0b1000) { goto an_sleep_loop; }

		flags_cosz = alu_op(R8, R1, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
		if ((flags_cosz & 0b1001) == 0b1000) { goto an_outer_loop; }
		goto an_start;
	}

	if (true) { // bouncing ball
		write_reg(1, R1);
		write_reg(4, R2);
		write_reg(1, R3);
		write_reg(1, R4);
		write_reg(0xFF, R7);
		write_reg(PORT_SCREEN & 0xFF, R8);
		write_reg(PORT_TIMER_RESET & 0xFF, R9);
		write_reg(PORT_TIMER_S_256 & 0xFF, R10);
		while (true) {
			write_reg(8, R6);
			alu_op(R6, R1, R6, ADD_ALU_ID, BIN_OP_SUB_MASK);
			write_reg(1, R5);
			while (true) {
				uint8_t flags_cosz = alu_op(R6, R0, R6, ADD_ALU_ID, UN_OP_DEC_MASK);
				if (flags_cosz & 0b0001) {
					break;
				}
				alu_op(R5, R5, R5, ADD_ALU_ID, BIN_OP_ADD_MASK); // SHL
			}

			alu_op(R2, R0, R6, ADD_ALU_ID, UN_OP_INC_MASK);
			while (true) {
				uint8_t flags_cosz = alu_op(R6, R0, R6, ADD_ALU_ID, UN_OP_DEC_MASK);
				if (flags_cosz & 0b0001) {
					break;
				}
				write_ram(R0, R7, R8);
			}
			write_ram(R5, R7, R8);

			write_reg(8, R6);
			alu_op(R6, R2, R6, ADD_ALU_ID, BIN_OP_SUB_MASK);
			while (true) {
				uint8_t flags_cosz = alu_op(R6, R0, R6, ADD_ALU_ID, UN_OP_DEC_MASK);
				if (flags_cosz & 0b0001) {
					break;
				}
				write_ram(R0, R7, R8);
			}

			write_reg(7, R6);
			uint8_t flags_cmpx0 = alu_op(R1, R0, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
			if (flags_cmpx0 & 0b0001) {
				write_reg(1, R3);
			}
			uint8_t flags_cmpx7 = alu_op(R1, R6, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
			if (flags_cmpx7 & 0b0001) {
				write_reg(-1, R3);
			}
			uint8_t flags_cmpy0 = alu_op(R2, R0, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
			if (flags_cmpy0 & 0b0001) {
				write_reg(1, R4);
			}
			uint8_t flags_cmpy7 = alu_op(R2, R6, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
			if (flags_cmpy7 & 0b0001) {
				write_reg(-1, R4);
			}
			alu_op(R1, R3, R1, ADD_ALU_ID, BIN_OP_ADD_MASK);
			alu_op(R2, R4, R2, ADD_ALU_ID, BIN_OP_ADD_MASK);

			write_ram(R0, R7, R9);
			write_reg(0x0F, R12);
			while (true) {
				read_ram(R7, R10, R11);
				uint8_t flags_cosz = alu_op(R11, R12, R0, ADD_ALU_ID, BIN_OP_SUB_MASK);
				if (flags_cosz & 0b1000) {
					break;
				}
			}
		}
	}

	

	while (true) {
		sleep_ms(10);
	}
}









