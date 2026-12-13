#include "driver/gpio.h"
#include "esp_timer.h"
#include "gpio_driver.hpp"
#include "portmacro.h"
#include "soc/gpio_num.h"
#include <cstdint>

#include "gpio_driver.hpp"


constexpr uint8_t ADD_ALU_ID = 0;
// !A | !B | ~carry | 0 or carry
constexpr uint8_t BIN_OP_ADD_MASK =  0b0000;
constexpr uint8_t BIN_OP_ADC_MASK =  0b0010;
constexpr uint8_t BIN_OP_SUB_MASK =  0b0101;
constexpr uint8_t BIN_OP_SBB_MASK =  0b0111;
constexpr uint8_t BIN_OP_RSUB_MASK = 0b1001;
constexpr uint8_t BIN_OP_RSBB_MASK = 0b1011;
constexpr uint8_t UN_OP_NEG_MASK =   0b1001; // A = %rX, B = %r0
constexpr uint8_t UN_OP_INC_MASK =   0b0001; // A = %rX, B = %r0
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
constexpr uint16_t PORT_TIMER_S = 0xFF04;
constexpr uint16_t PORT_TIMER_S_256 = 0xFF05;
constexpr uint16_t PORT_TIMER_S_65536 = 0xFF06;

constexpr uint settle_us = 10;
constexpr uint on_time_us = 200;
constexpr uint off_time_us = 100;


enum Register : uint8_t {
	R0 = 0, R1, R2, R3, R4, R5, R6, R7,
	R8, R9, R10, R11, R12, R13, R14, R15
};

constexpr gpio_num_t GPIO_WRITE_LATCH = GPIO_NUM_17;
constexpr gpio_num_t GPIO_READ_LATCH = GPIO_NUM_16;

constexpr gpio_num_t GPIO_WRITE_PIN = GPIO_NUM_13;
constexpr gpio_num_t GPIO_WRITE_CLOCK = GPIO_NUM_12;
constexpr gpio_num_t GPIO_WRITE_SERIAL_CLOCK = GPIO_NUM_14;

constexpr gpio_num_t GPIO_MOV_REG_SIG = GPIO_NUM_7;
constexpr gpio_num_t GPIO_WRITE_REG_SIG = GPIO_NUM_6;
constexpr gpio_num_t GPIO_READ_RAM_SIG = GPIO_NUM_5;
constexpr gpio_num_t GPIO_WRITE_RAM_SIG = GPIO_NUM_4;
constexpr gpio_num_t GPIO_ALU_OP_SIG = GPIO_NUM_3;
constexpr gpio_num_t GPIO_OP_SIG = GPIO_NUM_2;



OutputPin write_pin{GPIO_WRITE_PIN};
OutputPin write_clock{GPIO_WRITE_CLOCK};
OutputPin write_serial_clock{GPIO_WRITE_SERIAL_CLOCK};


void bus_write_short(uint16_t val) {
	for(int i = 0; i < 16; i++) {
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
	write_pin.write(val & 0x0001);
}



// OutputPin write_reg_sig{GPIO_WRITE_REG_SIG};
// OutputPin write_ram_sig{GPIO_WRITE_RAM_SIG};
// OutputPin read_ram_sig{GPIO_READ_RAM_SIG};
// OutputPin alu_op_sig{GPIO_ALU_OP_SIG};
// OutputPin op_sig{GPIO_OP_SIG};


void write_reg(Register reg, uint8_t val) {
}

void write_ram(Register reg, uint16_t addr) {
}

void read_ram(uint16_t addr, Register reg) {
}

uint8_t alu_op(Register regA, Register regB, Register regC, uint8_t op_type, uint8_t op_mask) {
	return 0;
}






extern "C" void app_main() {
	sleep_ms(10);

	bus_write_short(0b1110'0110'1001'0101);

	while(true) {
		sleep_ms(10);
	}
}




