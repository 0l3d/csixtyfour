#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <Windows.h>
#endif

// RAM AND ROM
#define ROM_SIZE 20480
#define RAM_SIZE 65536
#define IO_SIZE 4096

// FLOPPY DISK SUPPORT
#define SECTOR_COUNT 683
#define SECTOR_SIZE 256
#define ERROR_INFO_SIZE 1

// RAM, ROM AND IO DECLARATION
uint8_t ROM[ROM_SIZE]; // 20 KB ROM
uint8_t RAM[RAM_SIZE]; // 64 KB RAM
uint8_t IO[IO_SIZE];
// RAM, ROM AND IO DECLARATION

// KEYBOARD AND FRAMEBUFFER
uint32_t FRAMEBUFFER[200][320];

// COLOR PALETTE
uint32_t c64_palette[16] =
	{
		0x00000000, // 0  Black
		0x00FFFFFF, // 1  White
		0x00813338, // 2  Red
		0x0075CEC8, // 3  Cyan
		0x008E3C97, // 4  Purple
		0x0056AC4D, // 5  Green
		0x002E2C9B, // 6  Blue
		0x00EDF171, // 7  Yellow
		0x008E5029, // 8  Orange
		0x00553800, // 9  Brown
		0x00C46C71, // 10 Light Red
		0x004A4A4A, // 11 Dark Gray
		0x007B7B7B, // 12 Gray
		0x00A9FF9F, // 13 Light Green
		0x00706DEB, // 14 Light Blue
		0x00B2B2B2	// 15 Light Gray
};

uint8_t keyboard_matrix[8] = {
	0xFF, 0xFF, 0xFF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xFF};
// KEYBOARD AND FRAMEBUFFER

// ROM INFO
#define BASIC_OFFSET 0		 // $A000-$BFFF, 8 KB
#define KERNAL_OFFSET 8192	 // $E000-$FFFF, 8 KB
#define CHARGEN_OFFSET 16384 // $D000-$DFFF, 4 KB
// ROM INFO

// CPU CLOCK
int machine_cycle_counter = 0;
// CPU CLOCK

// REGISTERS

// STATUS REGISTER
// NAME                         SYM BIT DESCRIPTION
// Negative             N       b7      Set when an operation results in a negative number
// Overflow             V       b6      Set when a signed addition or subtraction results in an overflow
// Unused               —       b5      This bit of the processor status register is not used
// Break                B       b4      Set when a BRK instruction is executed
// Decimal Mode         D       b3      When set, certain instructions operate in decimal rather than binary mode
// Interrupt Mask       I       b2      When set, interrupt requests are ignored
// Zero                 Z       b1      Set when an operation results in a zero
// Carry                C       b0      Set when an unsigned addition or subtraction results in an overflow
uint8_t processor_status_register = 0x24;

// STATUS REGISTER

/* REGISTERS
The 6510 CPU, like the 6502, has the following CPU 6502-Register set:

A 16-bit Program Counter (PC or IP)
An 8-bit Status Register, sometimes called .P
An 8-bit Accumulator, or .A
Two 8-bit Index Registers, .X and .Y
---------------------------------------------
IP = Instruction Pointer
PC = Program Counter
SP = Stack Pointer
DOC: https://www.c64-wiki.com/wiki/CPU_6510-Register_set
DOC: https://www.c64-wiki.com/wiki/Stack
*/
uint16_t pc;
uint8_t accumulator;
uint8_t xregister;
uint8_t yregister;
// 0x100 - 0x1FF.
#define ZP_END 0x100
uint8_t sp = 0xFD;
uint8_t irq_status;
uint8_t irq_mask;
uint16_t timera_latch;
uint16_t timera_counter;
uint16_t timera_control;
// REGISTERS

// CARRY OPERATIONS
void set_carry()
{
	processor_status_register |= 1;
}
void zero_carry()
{
	processor_status_register &= ~1;
}
uint8_t get_carry()
{
	return processor_status_register & 1;
}
// CARRY OPERATIONS

// NEGATIVE OPERATIONS
uint8_t check_negative(uint8_t number)
{
	return (number >> 7) & 1;
}
void set_negative()
{
	processor_status_register |= (1 << 7);
}
void zero_negative()
{
	processor_status_register &= ~(1 << 7);
}
uint8_t get_negative()
{
	return (processor_status_register >> 7) & 1;
}
// NEGATIVE OPERATIONS

// ZERO OPERATIONS
void set_zero()
{
	processor_status_register |= (1 << 1);
}
void zero_zero()
{
	processor_status_register &= ~(1 << 1);
}
uint8_t get_zero()
{
	return (processor_status_register >> 1) & 1;
}
// ZERO OPERATIONS

// BRK OPERATIONS
void set_brk()
{
	processor_status_register |= (1 << 4);
}
void zero_brk()
{
	processor_status_register &= ~(1 << 4);
}
uint8_t get_brk()
{
	return (processor_status_register >> 4) & 1;
}
// BRK OPERATIONS

// DECIMAL OPERATIONS
void set_decimal()
{
	processor_status_register |= (1 << 3);
}
void zero_decimal()
{
	processor_status_register &= ~(1 << 3);
}
uint8_t get_decimal()
{
	return (processor_status_register >> 3) & 1;
}
// DECIMAL OPERATIONS

// INTERRUPT MASK OPERATIONS
void set_interruptmask()
{
	processor_status_register |= (1 << 2);
}
void zero_interruptmask()
{
	processor_status_register &= ~(1 << 2);
}
uint8_t get_interruptmask()
{
	return (processor_status_register >> 2) & 1;
}
// INTERRUPT MASK OPERATIONS

// OVERFLOW OPERATIONS
void set_overflow()
{
	processor_status_register |= (1 << 6);
}
void zero_overflow()
{
	processor_status_register &= ~(1 << 6);
}
uint8_t get_overflow()
{
	return (processor_status_register >> 6) & 1;
}
// OVERFLOW OPERATIONS

// MEMORY OPERATIONS
// MMU

uint8_t flat_mode = 0;

uint8_t get_bank()
{
	return (RAM[0x01] | ~RAM[0x00]) & 0x07;
}

void render_screen()
{
	uint8_t background = IO[0x021] & 0x0F;
	for (int cy = 0; cy < 25; cy++)
	{
		for (int cx = 0; cx < 40; cx++)
		{
			uint8_t character = RAM[0x0400 + cy * 40 + cx];
			uint8_t foreground =
				IO[0x800 + cy * 40 + cx] & 0x0F;

			int char_addr = CHARGEN_OFFSET + character * 8;

			for (int y = 0; y < 8; y++)
			{
				uint8_t row = ROM[char_addr + y];

				for (int x = 0; x < 8; x++)
				{
					int bit = (row >> (7 - x)) & 1;

					uint32_t color = bit
										 ? c64_palette[foreground]
										 : c64_palette[background];

					FRAMEBUFFER[cy * 8 + y][cx * 8 + x] = color;
				}
			}
		}
	}
}

void keyboard_event(WPARAM key, LPARAM lParam, uint8_t pressed)
{
	int row = -1;
	int col = -1;
	int shift = 0;

	switch (key)
	{
	case '1':
		row = 7;
		col = 0;
		break;
	case '2':
		row = 7;
		col = 3;
		break;
	case '3':
		row = 1;
		col = 0;
		break;
	case '4':
		row = 1;
		col = 3;
		break;
	case '5':
		row = 2;
		col = 0;
		break;
	case '6':
		row = 2;
		col = 3;
		break;
	case '7':
		row = 3;
		col = 0;
		break;
	case '8':
		row = 3;
		col = 3;
		break;
	case '9':
		row = 4;
		col = 0;
		break;
	case '0':
		row = 4;
		col = 3;
		break;

	case 'A':
		row = 1;
		col = 2;
		break;
	case 'B':
		row = 3;
		col = 4;
		break;
	case 'C':
		row = 2;
		col = 4;
		break;
	case 'D':
		row = 2;
		col = 2;
		break;
	case 'E':
		row = 1;
		col = 6;
		break;
	case 'F':
		row = 2;
		col = 5;
		break;
	case 'G':
		row = 3;
		col = 2;
		break;
	case 'H':
		row = 3;
		col = 5;
		break;
	case 'I':
		row = 4;
		col = 1;
		break;
	case 'J':
		row = 4;
		col = 2;
		break;
	case 'K':
		row = 4;
		col = 5;
		break;
	case 'L':
		row = 5;
		col = 2;
		break;
	case 'M':
		row = 4;
		col = 4;
		break;
	case 'N':
		row = 4;
		col = 7;
		break;
	case 'O':
		row = 4;
		col = 6;
		break;
	case 'P':
		row = 5;
		col = 1;
		break;
	case 'Q':
		row = 7;
		col = 6;
		break;
	case 'R':
		row = 2;
		col = 1;
		break;
	case 'S':
		row = 1;
		col = 5;
		break;
	case 'T':
		row = 2;
		col = 6;
		break;
	case 'U':
		row = 3;
		col = 6;
		break;
	case 'V':
		row = 3;
		col = 7;
		break;
	case 'W':
		row = 1;
		col = 1;
		break;
	case 'X':
		row = 2;
		col = 7;
		break;
	case 'Y':
		row = 3;
		col = 1;
		break;
	case 'Z':
		row = 1;
		col = 4;
		break;

	case VK_BACK:
		row = 0;
		col = 0;
		break;
	case VK_RETURN:
		row = 0;
		col = 1;
		break;
	case VK_RIGHT:
		row = 0;
		col = 2;
		break;
	case VK_LEFT:
		row = 0;
		col = 2;
		shift = 1;
		break;
	case VK_DOWN:
		row = 0;
		col = 7;
		break;
	case VK_UP:
		row = 0;
		col = 7;
		shift = 1;
		break;
	case VK_F1:
		row = 0;
		col = 4;
		break;
	case VK_F3:
		row = 0;
		col = 5;
		break;
	case VK_F5:
		row = 0;
		col = 6;
		break;
	case VK_F7:
		row = 0;
		col = 3;
		break;
	case VK_F9:
		row = 6;
		col = 5;
		break; // =
	case VK_F10:
		row = 6;
		col = 0;
		break; // pound
	case VK_HOME:
		row = 6;
		col = 3;
		break;
	case VK_SHIFT:
		if (((lParam >> 16) & 0xFF) == 0x36)
		{
			row = 6;
			col = 4; // left shift
		}
		else
		{
			row = 1;
			col = 7; // right shift
		}
		break;
	case VK_CONTROL:
		row = 7;
		col = 2;
		break;
	case VK_TAB:
		row = 7;
		col = 5;
		break; // C=
	case VK_ESCAPE:
		row = 7;
		col = 7;
		break; // RUN/STOP
	case VK_SPACE:
		row = 7;
		col = 4;
		break;

	default:
		switch ((lParam >> 16) & 0xFF)
		{
		case 0x0C:
			row = 5;
			col = 0;
			break; // +
		case 0x0D:
			row = 5;
			col = 3;
			break; // -
		case 0x1A:
			row = 5;
			col = 6;
			break; // @
		case 0x1B:
			row = 6;
			col = 1;
			break; // *
		case 0x27:
			row = 5;
			col = 5;
			break; // :
		case 0x28:
			row = 6;
			col = 2;
			break; // ;
		case 0x29:
			row = 7;
			col = 1;
			break; // left arrow
		case 0x2B:
			row = 6;
			col = 6;
			break; // up arrow
		case 0x33:
			row = 5;
			col = 7;
			break; // ,
		case 0x34:
			row = 5;
			col = 4;
			break; // .
		case 0x35:
			row = 6;
			col = 7;
			break; // /
		case 0x56:
			row = 6;
			col = 5;
			break; // =
		}
		break;
	}

	if (row == -1)
		return;

	if (pressed)
	{
		keyboard_matrix[row] &= ~(1 << col);
		if (shift)
			keyboard_matrix[6] &= ~(1 << 4);
	}
	else
	{
		keyboard_matrix[row] |= (1 << col);
		if (shift)
			keyboard_matrix[6] |= (1 << 4);
	}
}

// MAX: 64 KB -> 65536
uint8_t *resolve_ptr(uint16_t addr, uint8_t is_write)
{
	if (flat_mode)
		return &RAM[addr];

	uint8_t bank = get_bank();

	uint8_t loram = (bank >> 0) & 1;
	uint8_t hiram = (bank >> 1) & 1;
	uint8_t charen = (bank >> 2) & 1;

	uint8_t kernal = hiram;
	uint8_t basic = loram && hiram;
	uint8_t charrom = (loram || hiram) && !charen;

	// $E000 - $FFFF
	if (kernal && addr >= 0xE000 && !is_write)
	{
		return &ROM[KERNAL_OFFSET + (addr - 0xE000)];
	}

	// $A000 - $BFFF
	if (basic && addr >= 0xA000 && addr <= 0xBFFF && !is_write)
	{
		return &ROM[BASIC_OFFSET + (addr - 0xA000)];
	}

	// $D000-$DFFF.
	if (charrom && addr >= 0xD000 && addr <= 0xDFFF && !is_write)
	{
		return &ROM[CHARGEN_OFFSET + (addr - 0xD000)];
	}

	return &RAM[addr];
}

uint8_t resolve_io(uint16_t addr)
{
	if (flat_mode)
		return 0;

	uint8_t bank = get_bank();

	uint8_t loram = (bank >> 0) & 1;
	uint8_t hiram = (bank >> 1) & 1;
	uint8_t charen = (bank >> 2) & 1;

	uint8_t inout = (loram || hiram) && charen;

	if (inout && addr >= 0xD000 && addr <= 0xDFFF)
	{
		return 1;
	}

	return 0;
}

uint8_t read_io(uint16_t address)
{
	uint16_t actual_addr = address - 0xD000;

	// READ SPECIFIC IO CONTROL
	switch (address)
	{
	case 0xD012:
		return (machine_cycle_counter / 63) % 312;
	case 0xDC04:
		return (timera_counter) & 0xFF;
	case 0xDC05:
		return (timera_counter >> 8) & 0xFF;
	case 0xDC01:
	{
		uint8_t result = 0xFF;
		uint8_t selected = IO[0xC00]; // $DC00

		for (int row = 0; row < 8; row++)
		{
			if (!(selected & (1 << row)))
				result &= keyboard_matrix[row];
		}
		return result;
	}
	case 0xDC0D: // IRQ
	{
		uint8_t returnstatus = irq_status;
		if ((returnstatus & irq_mask) != 0)
		{
			returnstatus |= 0x80;
		}
		irq_status = 0x00;
		return returnstatus;
	}
	default:
		break;
	}

	return IO[actual_addr];
}

void write_io(uint16_t address, uint8_t value)
{
	uint16_t actual_addr = address - 0xD000;

	// WRITE SPECIFIC IO CONTROL
	switch (address)
	{
	case 0xDC04: // Timer A Low Byte
	{
		timera_latch = (timera_latch & 0xFF00) | value;
		return;
	}

	case 0xDC05: // Timer A High Byte
	{
		timera_latch = (timera_latch & 0x00FF) | ((uint16_t)value << 8);
		return;
	}
	case 0xDC0E:
	{
		timera_control = value;
		if ((value & 0x10) != 0)
		{
			timera_counter = timera_latch;
		}
		timera_control &= ~0x10;
		return;
	}
	case 0xDC0D: // IRQ
	{
		uint8_t bitseven = (value >> 7) & 1;
		uint8_t down5bit = (value & 0b00011111);
		if (bitseven)
			irq_mask |= down5bit;
		else
			irq_mask &= ~down5bit;
		return;
	}
	default:
		IO[actual_addr] = value;
	}
}

void timer_tick(uint8_t cycles)
{
	if ((timera_control & 0x01) != 1)
		return;
	if (cycles <= timera_counter)
		timera_counter -= cycles;
	else
	{
		irq_status |= 0x01;
		timera_counter = timera_latch;
		if (((timera_control >> 3) & 1) == 1)
			timera_control &= ~0x01;
	}
}

uint8_t read_memory(uint16_t address)
{
	if (resolve_io(address) == 1)
	{
		return read_io(address);
	}
	else
	{
		uint8_t *ptr = resolve_ptr(address, 0);
		return *ptr;
	}
}

void write_memory(uint16_t address, uint8_t value)
{
	if (resolve_io(address) == 1)
	{
		write_io(address, value);
	}
	else
	{
		*resolve_ptr(address, 1) = value;
	}
}

// MEMORY OPERATIONS

// Single Helper
void update_nz(uint8_t value)
{
	if (value == 0)
		set_zero();
	else
		zero_zero();
	if (value & 0x80)
		set_negative();
	else
		zero_negative();
}

// SUB MEMORY OPERATION -> STACK
// STACK OPERATIONS
void push_stack(uint8_t value)
{
	write_memory(ZP_END | sp, value);
	sp--;
}
uint8_t pop()
{
	sp++;
	return read_memory(ZP_END | sp);
}

// STACK OPERATIONS
// SUB MEMORY OPERATION -> STACK

// MEMORY OPERATIONS

// ADDRESS OPERATIONS
uint16_t addr_zpx(uint8_t zp) { return (zp + xregister) & 0xFF; }
uint16_t addr_zpy(uint8_t zp) { return (zp + yregister) & 0xFF; }
uint16_t addr_absx(uint16_t abs) { return abs + xregister; }
uint16_t addr_absy(uint16_t abs) { return abs + yregister; }

uint16_t addr_inx(uint8_t zp)
{
	uint8_t p = (zp + xregister) & 0xFF;
	return read_memory(p) | (read_memory((p + 1) & 0xFF) << 8);
}
uint16_t addr_ixy(uint8_t zp)
{
	uint16_t base = read_memory(zp) | (read_memory((zp + 1) & 0xFF) << 8);
	return base + yregister;
}
// SUB ADDRESS OPERATION -> Simple Helpers
void adc_bin(uint8_t operand)
{
	uint16_t result = (uint16_t)accumulator + operand + get_carry();
	uint8_t final_result = result & 0xFF;

	if (result > 0xFF)
		set_carry();
	else
		zero_carry();

	if ((~(accumulator ^ operand) & (accumulator ^ final_result) & 0x80) != 0)
		set_overflow();
	else
		zero_overflow();

	accumulator = final_result;
	update_nz(accumulator);
}

void adc_bcd(uint8_t operand)
{
	uint8_t carry = get_carry();
	uint8_t binary_result = accumulator + operand + carry;

	int low = (accumulator & 0x0F) + (operand & 0x0F) + carry;
	int high = (accumulator >> 4) + (operand >> 4);

	if (low > 9)
	{
		low -= 10;
		high++;
	}

	uint8_t middle = (high << 4) | (low & 0x0F);

	if (middle & 0x80)
		set_negative();
	else
		zero_negative();

	if ((~(accumulator ^ operand) & (accumulator ^ middle) & 0x80) != 0)
		set_overflow();
	else
		zero_overflow();

	if (binary_result == 0)
		set_zero();
	else
		zero_zero();

	if (high > 9)
	{
		high -= 10;
		set_carry();
	}
	else
		zero_carry();

	accumulator = (high << 4) | (low & 0x0F);
}

void sbc_bcd(uint8_t operand)
{
	int borrow = 1 - get_carry();

	int low = (accumulator & 0x0F) - (operand & 0x0F) - borrow;
	int high = (accumulator >> 4) - (operand >> 4);

	if (low < 0)
	{
		low += 10;
		high--;
	}

	if (high < 0)
		high += 10;

	adc_bin(~operand);

	accumulator = (high << 4) | (low & 0x0F);
}

void do_adc(uint8_t operand)
{
	if (get_decimal())
		adc_bcd(operand);
	else
		adc_bin(operand);
}

void do_sbc(uint8_t operand)
{
	if (get_decimal())
		sbc_bcd(operand);
	else
		adc_bin(~operand);
}

void do_compare(uint8_t reg, uint8_t operand)
{
	uint16_t result = (uint16_t)reg - operand;

	if (reg >= operand)
		set_carry();
	else
		zero_carry();

	update_nz((uint8_t)result);
}

void do_bit(uint8_t operand)
{
	((operand >> 7) & 1) ? set_negative() : zero_negative();
	((operand >> 6) & 1) ? set_overflow() : zero_overflow();
	((accumulator & operand) == 0) ? set_zero() : zero_zero();
}

void do_and(uint8_t operand)
{
	accumulator = accumulator & operand;
	update_nz(accumulator);
}

void do_ora(uint8_t operand)
{
	accumulator = accumulator | operand;
	update_nz(accumulator);
}

// Basically XOR.
void do_eor(uint8_t operand)
{
	accumulator = accumulator ^ operand;
	update_nz(accumulator);
}

uint8_t do_asl(uint8_t value)
{
	if (value & 0x80)
		set_carry();
	else
		zero_carry();

	value <<= 1;

	update_nz(value);
	return value;
}

uint8_t do_lsr(uint8_t value)
{
	if (value & 0x01)
		set_carry();
	else
		zero_carry();

	value >>= 1;

	update_nz(value);
	return value;
}

uint8_t do_rol(uint8_t value)
{
	uint8_t old_carry = get_carry();

	if (value & 0x80)
		set_carry();
	else
		zero_carry();

	value = (value << 1) | old_carry;

	update_nz(value);
	return value;
}

uint8_t do_ror(uint8_t value)
{
	uint8_t old_carry = get_carry();

	if (value & 0x01)
		set_carry();
	else
		zero_carry();

	value = (value >> 1) | (old_carry << 7);

	update_nz(value);
	return value;
}
// SUB ADDRESS OPERATION -> Simple Helpers

// ADDRESS OPERATIONS

// ADDRESSING MODES
enum AddrMode
{
	MODE_IMP,  // NO OP
	MODE_ACC,  // ACCUMULATOR ITSELF
	MODE_IMM,  // OPERAND ITSELF
	MODE_ZP,   // $12
	MODE_ZPX,  // $12,X
	MODE_ZPY,  // $12,Y
	MODE_ABS,  // $1234
	MODE_ABSX, // $1234,X
	MODE_ABSY, // $1234,Y
	MODE_INX,  // ($12,X)
	MODE_IXY,  // ($12),Y
	MODE_IND,  // ONLY JUMP
	MODE_REL,  // relative
	MODE_COUNT
};

static const uint8_t mode_bytes[MODE_COUNT] = {
	[MODE_IMP] = 1,
	[MODE_ACC] = 1,
	[MODE_IMM] = 2,
	[MODE_ZP] = 2,
	[MODE_ZPX] = 2,
	[MODE_ZPY] = 2,
	[MODE_ABS] = 3,
	[MODE_ABSX] = 3,
	[MODE_ABSY] = 3,
	[MODE_INX] = 2,
	[MODE_IXY] = 2,
	[MODE_IND] = 3,
	[MODE_REL] = 2,
};

enum Operation
{
	OP_ILLEGAL = 0,

	// IMPLIED / FLAG / TRANSFER / STACK
	OP_NOP,
	OP_CLC,
	OP_SEC,
	OP_CLI,
	OP_SEI,
	OP_CLD,
	OP_SED,
	OP_CLV,
	OP_TAX,
	OP_TAY,
	OP_TXA,
	OP_TYA,
	OP_TSX,
	OP_TXS,
	OP_INX,
	OP_INY,
	OP_DEX,
	OP_DEY,
	OP_PHA,
	OP_PLA,
	OP_PHP,
	OP_PLP,

	// CONTROL FLOW
	OP_BRK,
	OP_RTI,
	OP_RTS,
	OP_JSR,
	OP_JMP,
	OP_BPL,
	OP_BMI,
	OP_BCC,
	OP_BCS,
	OP_BNE,
	OP_BEQ,
	OP_BVC,
	OP_BVS,
	OP_BIT,

	// LOAD / STORE
	OP_LDA,
	OP_LDX,
	OP_LDY,
	OP_STA,
	OP_STX,
	OP_STY,

	// ARITHMETIC / LOGIC
	OP_ADC,
	OP_SBC,
	OP_AND,
	OP_ORA,
	OP_EOR,
	OP_CMP,
	OP_CPX,
	OP_CPY,

	// INC / DEC / SHIFT
	OP_INC,
	OP_DEC,
	OP_ASL,
	OP_LSR,
	OP_ROL,
	OP_ROR,

	// UNDOCUMENTED
	OP_LAX,
	OP_SAX,
	OP_DCP,
	OP_ISC,
	OP_RRA,
	OP_ARR,
	OP_SBX,
};

struct opcode_entry
{
	uint8_t op;
	uint8_t mode;
	uint8_t cycles;
};

#define OP(code, name, mode, cyc) [code] = {OP_##name, MODE_##mode, cyc}

static const struct opcode_entry opcode_table[256] = {
	// IMPLIED
	OP(0x00, BRK, IMP, 7),
	OP(0xEA, NOP, IMP, 2),
	OP(0x18, CLC, IMP, 2),
	OP(0x38, SEC, IMP, 2),
	OP(0x58, CLI, IMP, 2),
	OP(0x78, SEI, IMP, 2),
	OP(0xB8, CLV, IMP, 2),
	OP(0xD8, CLD, IMP, 2),
	OP(0xF8, SED, IMP, 2),

	// TRANSFER
	OP(0xAA, TAX, IMP, 2),
	OP(0xA8, TAY, IMP, 2),
	OP(0x8A, TXA, IMP, 2),
	OP(0x98, TYA, IMP, 2),
	OP(0xBA, TSX, IMP, 2),
	OP(0x9A, TXS, IMP, 2),

	// INX / INY / DEX / DEY
	OP(0xE8, INX, IMP, 2),
	OP(0xC8, INY, IMP, 2),
	OP(0xCA, DEX, IMP, 2),
	OP(0x88, DEY, IMP, 2),

	// STACK
	OP(0x48, PHA, IMP, 3),
	OP(0x68, PLA, IMP, 4),
	OP(0x08, PHP, IMP, 3),
	OP(0x28, PLP, IMP, 4),

	// RETURN / SUBROUTINE
	OP(0x40, RTI, IMP, 6),
	OP(0x60, RTS, IMP, 6),
	OP(0x20, JSR, ABS, 6),

	// BRANCH
	OP(0x10, BPL, REL, 2),
	OP(0x30, BMI, REL, 2),
	OP(0x90, BCC, REL, 2),
	OP(0xB0, BCS, REL, 2),
	OP(0xD0, BNE, REL, 2),
	OP(0xF0, BEQ, REL, 2),
	OP(0x50, BVC, REL, 2),
	OP(0x70, BVS, REL, 2),

	// JMP
	OP(0x4C, JMP, ABS, 3),
	OP(0x6C, JMP, IND, 5),

	// LDA
	OP(0xA9, LDA, IMM, 2),
	OP(0xA5, LDA, ZP, 3),
	OP(0xB5, LDA, ZPX, 4),
	OP(0xAD, LDA, ABS, 4),
	OP(0xBD, LDA, ABSX, 4),
	OP(0xB9, LDA, ABSY, 4),
	OP(0xA1, LDA, INX, 6),
	OP(0xB1, LDA, IXY, 5),

	// LDX
	OP(0xA2, LDX, IMM, 2),
	OP(0xA6, LDX, ZP, 3),
	OP(0xB6, LDX, ZPY, 4),
	OP(0xAE, LDX, ABS, 4),
	OP(0xBE, LDX, ABSY, 4),

	// LDY
	OP(0xA0, LDY, IMM, 2),
	OP(0xA4, LDY, ZP, 3),
	OP(0xB4, LDY, ZPX, 4),
	OP(0xAC, LDY, ABS, 4),
	OP(0xBC, LDY, ABSX, 4),

	// STA
	OP(0x85, STA, ZP, 3),
	OP(0x95, STA, ZPX, 4),
	OP(0x8D, STA, ABS, 4),
	OP(0x9D, STA, ABSX, 5),
	OP(0x99, STA, ABSY, 5),
	OP(0x81, STA, INX, 6),
	OP(0x91, STA, IXY, 6),

	// STX
	OP(0x86, STX, ZP, 3),
	OP(0x96, STX, ZPY, 4),
	OP(0x8E, STX, ABS, 4),

	// STY
	OP(0x84, STY, ZP, 3),
	OP(0x94, STY, ZPX, 4),
	OP(0x8C, STY, ABS, 4),

	// ADC
	OP(0x69, ADC, IMM, 2),
	OP(0x65, ADC, ZP, 3),
	OP(0x75, ADC, ZPX, 4),
	OP(0x6D, ADC, ABS, 4),
	OP(0x7D, ADC, ABSX, 4),
	OP(0x79, ADC, ABSY, 4),
	OP(0x61, ADC, INX, 6),
	OP(0x71, ADC, IXY, 5),

	// SBC
	OP(0xE9, SBC, IMM, 2),
	OP(0xEB, SBC, IMM, 2),
	OP(0xE5, SBC, ZP, 3),
	OP(0xF5, SBC, ZPX, 4),
	OP(0xED, SBC, ABS, 4),
	OP(0xFD, SBC, ABSX, 4),
	OP(0xF9, SBC, ABSY, 4),
	OP(0xE1, SBC, INX, 6),
	OP(0xF1, SBC, IXY, 5),

	// AND
	OP(0x29, AND, IMM, 2),
	OP(0x25, AND, ZP, 3),
	OP(0x35, AND, ZPX, 4),
	OP(0x2D, AND, ABS, 4),
	OP(0x3D, AND, ABSX, 4),
	OP(0x39, AND, ABSY, 4),
	OP(0x21, AND, INX, 6),
	OP(0x31, AND, IXY, 5),

	// ORA
	OP(0x09, ORA, IMM, 2),
	OP(0x05, ORA, ZP, 3),
	OP(0x15, ORA, ZPX, 4),
	OP(0x0D, ORA, ABS, 4),
	OP(0x1D, ORA, ABSX, 4),
	OP(0x19, ORA, ABSY, 4),
	OP(0x01, ORA, INX, 6),
	OP(0x11, ORA, IXY, 5),

	// EOR
	OP(0x49, EOR, IMM, 2),
	OP(0x45, EOR, ZP, 3),
	OP(0x55, EOR, ZPX, 4),
	OP(0x4D, EOR, ABS, 4),
	OP(0x5D, EOR, ABSX, 4),
	OP(0x59, EOR, ABSY, 4),
	OP(0x41, EOR, INX, 6),
	OP(0x51, EOR, IXY, 5),

	// CMP
	OP(0xC9, CMP, IMM, 2),
	OP(0xC5, CMP, ZP, 3),
	OP(0xD5, CMP, ZPX, 4),
	OP(0xCD, CMP, ABS, 4),
	OP(0xDD, CMP, ABSX, 4),
	OP(0xD9, CMP, ABSY, 4),
	OP(0xC1, CMP, INX, 6),
	OP(0xD1, CMP, IXY, 5),

	// BIT
	OP(0x2C, BIT, ABS, 4),
	OP(0x24, BIT, ZP, 3),

	// CPX
	OP(0xE0, CPX, IMM, 2),
	OP(0xE4, CPX, ZP, 3),
	OP(0xEC, CPX, ABS, 4),

	// CPY
	OP(0xC0, CPY, IMM, 2),
	OP(0xC4, CPY, ZP, 3),
	OP(0xCC, CPY, ABS, 4),

	// INC
	OP(0xE6, INC, ZP, 5),
	OP(0xF6, INC, ZPX, 6),
	OP(0xEE, INC, ABS, 6),
	OP(0xFE, INC, ABSX, 7),

	// DEC
	OP(0xC6, DEC, ZP, 5),
	OP(0xD6, DEC, ZPX, 6),
	OP(0xCE, DEC, ABS, 6),
	OP(0xDE, DEC, ABSX, 7),

	// ASL
	OP(0x0A, ASL, ACC, 2),
	OP(0x06, ASL, ZP, 5),
	OP(0x16, ASL, ZPX, 6),
	OP(0x0E, ASL, ABS, 6),
	OP(0x1E, ASL, ABSX, 7),

	// LSR
	OP(0x4A, LSR, ACC, 2),
	OP(0x46, LSR, ZP, 5),
	OP(0x56, LSR, ZPX, 6),
	OP(0x4E, LSR, ABS, 6),
	OP(0x5E, LSR, ABSX, 7),

	// ROL
	OP(0x2A, ROL, ACC, 2),
	OP(0x26, ROL, ZP, 5),
	OP(0x36, ROL, ZPX, 6),
	OP(0x2E, ROL, ABS, 6),
	OP(0x3E, ROL, ABSX, 7),

	// ROR
	OP(0x6A, ROR, ACC, 2),
	OP(0x66, ROR, ZP, 5),
	OP(0x76, ROR, ZPX, 6),
	OP(0x6E, ROR, ABS, 6),
	OP(0x7E, ROR, ABSX, 7),

	// -=-=-=-= UNDOCUMENTED

	// LAX
	OP(0xAB, LAX, IMM, 2),
	OP(0xA7, LAX, ZP, 3),
	OP(0xB7, LAX, ZPY, 4),
	OP(0xAF, LAX, ABS, 4),
	OP(0xBF, LAX, ABSY, 4),
	OP(0xA3, LAX, INX, 6),
	OP(0xB3, LAX, IXY, 5),

	// SAX
	OP(0x87, SAX, ZP, 3),
	OP(0x97, SAX, ZPY, 4),
	OP(0x8F, SAX, ABS, 4),
	OP(0x83, SAX, INX, 6),

	// DCP
	OP(0xC7, DCP, ZP, 5),
	OP(0xD7, DCP, ZPX, 6),
	OP(0xCF, DCP, ABS, 6),
	OP(0xDF, DCP, ABSX, 7),
	OP(0xDB, DCP, ABSY, 7),
	OP(0xC3, DCP, INX, 8),
	OP(0xD3, DCP, IXY, 8),

	// ISC
	OP(0xE7, ISC, ZP, 5),
	OP(0xF7, ISC, ZPX, 6),
	OP(0xEF, ISC, ABS, 6),
	OP(0xFF, ISC, ABSX, 7),
	OP(0xFB, ISC, ABSY, 7),
	OP(0xE3, ISC, INX, 8),
	OP(0xF3, ISC, IXY, 8),

	// RRA
	OP(0x67, RRA, ZP, 5),
	OP(0x77, RRA, ZPX, 6),
	OP(0x6F, RRA, ABS, 6),
	OP(0x7F, RRA, ABSX, 7),
	OP(0x7B, RRA, ABSY, 7),
	OP(0x63, RRA, INX, 8),
	OP(0x73, RRA, IXY, 8),

	// ARR / SBX
	OP(0x6B, ARR, IMM, 2),
	OP(0xCB, SBX, IMM, 2),
};

struct instruction
{
	uint8_t op;
	uint8_t mode;
	uint8_t bytes;
	uint8_t cycles;
	uint16_t operand;
};

struct instruction decode_6510_opcode(uint16_t address)
{
	struct opcode_entry e = opcode_table[read_memory(address)];

	struct instruction ret_val = {0};

	ret_val.op = e.op;
	ret_val.mode = e.mode;
	ret_val.cycles = e.cycles;
	ret_val.bytes = mode_bytes[e.mode];

	if (ret_val.bytes == 2)
		ret_val.operand = read_memory(address + 1);

	else if (ret_val.bytes == 3)
		ret_val.operand =
			read_memory(address + 1) |
			(read_memory(address + 2) << 8);

	return ret_val;
}

// LOAD PRG
const char *prg_path = NULL;

void load_prg(const char *path)
{
	FILE *f = fopen(path, "rb");
	if (!f)
	{
		perror("PRG open failed");
		return;
	}

	int lo = fgetc(f), hi = fgetc(f);
	if (lo != EOF && hi != EOF)
	{
		uint16_t addr = lo | (hi << 8);
		uint16_t end = addr + fread(&RAM[addr], 1, RAM_SIZE - addr, f);

		if (addr == 0x0801) // BASIC program: set end of program
		{
			RAM[0x2D] = end & 0xFF;
			RAM[0x2E] = end >> 8;
		}
	}
	fclose(f);
}

uint16_t effective_address(const struct instruction *in)
{
	switch (in->mode)
	{
	case MODE_ZP:
		return in->operand & 0xFF;
	case MODE_ZPX:
		return addr_zpx(in->operand);
	case MODE_ZPY:
		return addr_zpy(in->operand);
	case MODE_ABS:
		return in->operand;
	case MODE_ABSX:
		return addr_absx(in->operand);
	case MODE_ABSY:
		return addr_absy(in->operand);
	case MODE_INX:
		return addr_inx(in->operand);
	case MODE_IXY:
		return addr_ixy(in->operand);
	default:
		return 0;
	}
}

uint8_t read_operand(const struct instruction *in)
{
	if (in->mode == MODE_IMM)
		return in->operand;
	return read_memory(effective_address(in));
}

void do_branch(int condition, int8_t relative)
{
	if (!condition)
		return;
	uint16_t old_pc = pc;
	pc += relative;
	machine_cycle_counter++;
	if ((old_pc & 0xFF00) != (pc & 0xFF00))
		machine_cycle_counter++;
}

uint16_t read_word(uint16_t address)
{
	uint8_t low = read_memory(address);
	uint8_t high = read_memory(address + 1);
	return low | (high << 8);
}

uint8_t debug = 0;

// FOR WINDOWS
#ifdef _WIN32
BITMAPINFO bmi = {0};
uint8_t pasting_something = 0;
uint16_t progress_for_pasting = 0;
uint8_t paste_key_pressed = 0;
#define PASTE_BUFFER 4096
char paste_buffer[PASTE_BUFFER];
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

HWND create_window()
{
	HINSTANCE inst = GetModuleHandle(NULL);
	WNDCLASS wclass = {0};

	wclass.lpfnWndProc = WindowProc;
	wclass.hInstance = inst;
	wclass.lpszClassName = "CSixtyFour - Emulator";
	RegisterClass(&wclass);

	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = 320;
	bmi.bmiHeader.biHeight = -200;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	HWND hwnd = CreateWindowEx(
		0,
		"CSixtyFour - Emulator",
		"CSixtyFour - Emulator",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
		NULL,
		NULL,
		inst,
		NULL);
	if (hwnd == NULL)
	{
		return 0;
	}
	ShowWindow(hwnd, SW_SHOWNORMAL);
	return hwnd;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	RECT rect;
	GetClientRect(hwnd, &rect);

	int width = rect.right - rect.left;
	int height = rect.bottom - rect.top;
	switch (uMsg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;

	case WM_SYSKEYDOWN:
	case WM_KEYDOWN:
		if (wParam == 'V' && (GetKeyState(VK_CONTROL) & 0x8000))
		{
			if (OpenClipboard(NULL))
			{
				HANDLE hData = GetClipboardData(CF_TEXT);

				if (hData)
				{
					char *pszText = (char *)GlobalLock(hData);

					if (pszText)
					{
						size_t len = strlen(pszText);

						if (len >= PASTE_BUFFER)
						{
							MessageBoxA(
								NULL,
								"The clipboard text is too long. Please paste it in chunks of up to 4095 characters.",
								"CSixtyFour - Paste Too Large",
								MB_OK | MB_ICONWARNING);
						}
						else
						{
							memcpy(paste_buffer, pszText, len + 1);
							progress_for_pasting = 0;
							paste_key_pressed = 0;
							pasting_something = 1;
						}

						GlobalUnlock(hData);
					}
				}

				CloseClipboard();
			}

			return 0;
		}
		keyboard_event(wParam, lParam, 1);
		return 0;

	case WM_SYSKEYUP:
	case WM_KEYUP:
		keyboard_event(wParam, lParam, 0);
		return 0;
	case WM_PAINT:
	{

		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hwnd, &ps);

		StretchDIBits(
			hdc,
			0, 0, width, height,
			0, 0, 320, 200,
			FRAMEBUFFER,
			&bmi,
			DIB_RGB_COLORS,
			SRCCOPY);

		EndPaint(hwnd, &ps);
		return 0;
	}
	case WM_KILLFOCUS:
		for (int i = 0; i < 8; i++)
			keyboard_matrix[i] = 0xFF;
		return 0;
	}
	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

#endif

// FETCH + DECODE
int run_6510_cpu(uint8_t *bytes, size_t rom_size)
{
	pc = read_word(0xFFFC);
	/* For functionality test:
	 * pc = 0x0400;
	 * https://github.com/Klaus2m5/6502_65C02_functional_tests
	 */
	uint16_t cycle_counter_for_window = 0;
#ifdef _WIN32
	HWND wnd = create_window();
	LARGE_INTEGER freq, next, now;
	QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&next);
#endif
	while (1)
	{
		while (cycle_counter_for_window < 19656)
		{
			if ((irq_status & irq_mask) != 0 && get_interruptmask() == 0)
			{
				push_stack((pc >> 8) & 0xFF);
				push_stack(pc & 0xFF);
				zero_brk();
				machine_cycle_counter += 7;
				cycle_counter_for_window += 7;
				push_stack(processor_status_register);
				set_interruptmask();
				pc = read_word(0xFFFE);
			}
			struct instruction in = decode_6510_opcode(pc);
			uint8_t opcode_byte = read_memory(pc);
			int cycles_for_timer = machine_cycle_counter;
			pc += in.bytes;
			machine_cycle_counter += in.cycles;
			cycle_counter_for_window += in.cycles;
			switch (in.op)
			{
			case OP_NOP:
				break;
			case OP_CLC:
				zero_carry();
				break;
			case OP_SEC:
				set_carry();
				break;
			case OP_BRK:
				pc += 1;
				push_stack((pc >> 8) & 0xFF);
				push_stack(pc & 0xFF);
				set_brk();
				push_stack(processor_status_register);
				zero_brk();
				set_interruptmask();
				pc = read_word(0xFFFE);
				break;
			// BRANCH
			case OP_BPL:
				do_branch(get_negative() == 0, (int8_t)in.operand);
				break;
			case OP_BMI:
				do_branch(get_negative() == 1, (int8_t)in.operand);
				break;
			case OP_BCC:
				do_branch(get_carry() == 0, (int8_t)in.operand);
				break;
			case OP_BCS:
				do_branch(get_carry() == 1, (int8_t)in.operand);
				break;
			case OP_BNE:
				do_branch(get_zero() == 0, (int8_t)in.operand);
				break;
			case OP_BEQ:
				do_branch(get_zero() == 1, (int8_t)in.operand);
				break;
			case OP_BVC:
				do_branch(get_overflow() == 0, (int8_t)in.operand);
				break;
			case OP_BVS:
				do_branch(get_overflow() == 1, (int8_t)in.operand);
				break;

			case OP_JMP:
				if (in.mode == MODE_IND)
				{
					uint16_t lo_addr = in.operand;
					uint16_t hi_addr = (lo_addr & 0xFF00) | ((lo_addr + 1) & 0x00FF);
					pc = read_memory(lo_addr) | (read_memory(hi_addr) << 8);
				}
				else
				{
					pc = in.operand;
				}
				break;
			case OP_JSR:
				pc -= 1;
				push_stack(pc >> 8);
				push_stack(pc & 0xFF);
				pc = in.operand;
				break;
			case OP_RTS:
			{
				uint8_t low = pop();
				uint8_t high = pop();
				pc = ((uint16_t)high << 8) | low;
				pc++;
				break;
			}
			case OP_LDA:
				accumulator = read_operand(&in);
				update_nz(accumulator);
				break;
			case OP_LDX:
				xregister = read_operand(&in);
				update_nz(xregister);
				break;
			case OP_LDY:
				yregister = read_operand(&in);
				update_nz(yregister);
				break;
			case OP_STA:
				write_memory(effective_address(&in), accumulator);
				break;
			case OP_STX:
				write_memory(effective_address(&in), xregister);
				break;
			case OP_STY:
				write_memory(effective_address(&in), yregister);
				break;
			case OP_ADC:
				do_adc(read_operand(&in));
				break;
			case OP_AND:
				do_and(read_operand(&in));
				break;
			case OP_ORA:
				do_ora(read_operand(&in));
				break;
			case OP_EOR:
				do_eor(read_operand(&in));
				break;
			case OP_SBC:
				do_sbc(read_operand(&in));
				break;
			case OP_CMP:
				do_compare(accumulator, read_operand(&in));
				break;
			case OP_CPX:
				do_compare(xregister, read_operand(&in));
				break;
			case OP_CPY:
				do_compare(yregister, read_operand(&in));
				break;
			case OP_BIT:
				do_bit(read_operand(&in));
				break;
			case OP_INC:
				write_memory(effective_address(&in), read_memory(effective_address(&in)) + 1);
				update_nz(read_memory(effective_address(&in)));
				break;
			case OP_DEC:
				write_memory(effective_address(&in), read_memory(effective_address(&in)) - 1);
				update_nz(read_memory(effective_address(&in)));
				break;
			case OP_INX:
				xregister++;
				update_nz(xregister);
				break;
			case OP_INY:
				yregister++;
				update_nz(yregister);
				break;
			case OP_DEX:
				xregister--;
				update_nz(xregister);
				break;
			case OP_DEY:
				yregister--;
				update_nz(yregister);
				break;
			case OP_ASL:
				if (in.mode == MODE_ACC)
					accumulator = do_asl(accumulator);
				else
				{
					write_memory(
						effective_address(&in),
						do_asl(
							read_memory(
								effective_address(&in))));
				}
				break;
			case OP_LSR:
				if (in.mode == MODE_ACC)
					accumulator = do_lsr(accumulator);
				else
				{
					write_memory(
						effective_address(&in),
						do_lsr(
							read_memory(
								effective_address(&in))));
				}
				break;
			case OP_ROR:
				if (in.mode == MODE_ACC)
					accumulator = do_ror(accumulator);
				else
				{
					write_memory(
						effective_address(&in),
						do_ror(
							read_memory(
								effective_address(&in))));
				}
				break;
			case OP_ROL:
				if (in.mode == MODE_ACC)
					accumulator = do_rol(accumulator);
				else
				{
					write_memory(
						effective_address(&in),
						do_rol(
							read_memory(
								effective_address(&in))));
				}
				break;
			case OP_PHA:
				push_stack(accumulator);
				break;
			case OP_PLA:
				accumulator = pop();
				update_nz(accumulator);
				break;
			case OP_PHP:
				push_stack(processor_status_register | 0x30);
				break;
			case OP_PLP:
				processor_status_register = (pop() & ~0x10) | 0x20;
				break;
			case OP_TAX:
				xregister = accumulator;
				update_nz(xregister);
				break;
			case OP_TAY:
				yregister = accumulator;
				update_nz(yregister);
				break;
			case OP_TXA:
				accumulator = xregister;
				update_nz(accumulator);
				break;
			case OP_TYA:
				accumulator = yregister;
				update_nz(accumulator);
				break;
			case OP_TSX:
				xregister = sp;
				update_nz(xregister);
				break;
			case OP_TXS:
				sp = xregister;
				break;
			case OP_CLI:
				zero_interruptmask();
				break;
			case OP_SEI:
				set_interruptmask();
				break;
			case OP_CLD:
				zero_decimal();
				break;
			case OP_SED:
				set_decimal();
				break;
			case OP_CLV:
				zero_overflow();
				break;
			case OP_RTI:
			{
				processor_status_register = (pop() & ~0x10) | 0x20;
				uint8_t low = pop();
				uint8_t high = pop();
				pc = ((uint16_t)high << 8) | low;
				break;
			}
			case OP_LAX:
				accumulator = read_operand(&in);
				xregister = accumulator;
				update_nz(accumulator);
				break;
			case OP_SAX:
				write_memory(effective_address(&in), accumulator & xregister);
				break;
			case OP_DCP:
			{
				uint16_t address = effective_address(&in);
				uint8_t value = read_memory(address) - 1;
				write_memory(address, value);
				do_compare(accumulator, value);
				break;
			}
			case OP_ISC:
			{
				uint16_t address = effective_address(&in);
				uint8_t value = read_memory(address) + 1;
				write_memory(address, value);
				do_sbc(value);
				break;
			}
			case OP_RRA:
			{
				uint16_t address = effective_address(&in);
				uint8_t value = do_ror(read_memory(address));
				write_memory(address, value);
				do_adc(value);
				break;
			}
			case OP_ARR:
				accumulator = do_ror(accumulator & read_operand(&in));
				(accumulator & 0x40) ? set_carry() : zero_carry();
				(((accumulator >> 6) ^ (accumulator >> 5)) & 1) ? set_overflow() : zero_overflow();
				break;
			case OP_SBX:
			{
				uint8_t value = accumulator & xregister;
				uint8_t operand = read_operand(&in);
				do_compare(value, operand);
				xregister = value - operand;
				break;
			}
			default:
				fprintf(stderr, "Illegal: 0x%02X pc=$%04X\n", opcode_byte, (uint16_t)(pc - 1));
				return -1;
			}
			timer_tick(machine_cycle_counter - cycles_for_timer);
		}
		cycle_counter_for_window = 0;
		render_screen();
		static int frames = 0;
		if (prg_path && ++frames == 150)
		{
			load_prg(prg_path);
			prg_path = NULL;
		}
#ifdef _WIN32
		InvalidateRect(wnd, NULL, FALSE);
		UpdateWindow(wnd);

		if (pasting_something && !(GetKeyState(VK_CONTROL) & 0x8000))
		{
			char ch = paste_buffer[progress_for_pasting];

			if (ch == '\0')
				pasting_something = 0;
			else
			{
				const char *punct = "+-@*:;^,./=";
				const uint8_t scan[] = {0x0C, 0x0D, 0x1A, 0x1B, 0x27, 0x28, 0x2B, 0x33, 0x34, 0x35, 0x56};
				const char *p = strchr(punct, ch);
				WPARAM key = 0;
				LPARAM lp = 0;

				if (p)
					lp = (LPARAM)scan[p - punct] << 16;
				else if (ch == '\n')
					key = VK_RETURN;
				else if (isalnum((unsigned char)ch) || ch == ' ')
					key = toupper((unsigned char)ch);

				paste_key_pressed = !paste_key_pressed;
				keyboard_event(key, lp, paste_key_pressed);
				if (!paste_key_pressed)
					progress_for_pasting++;
			}
		}

		MSG msg;
		while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
				return 0;
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		next.QuadPart += freq.QuadPart * 19656 / 985248;
		QueryPerformanceCounter(&now);
		if (next.QuadPart > now.QuadPart)
			Sleep((DWORD)((next.QuadPart - now.QuadPart) * 1000 / freq.QuadPart));
		else
			next = now;
#endif
	}
}

// FLOPPY DISK SUPPORT
// SIZE OF SECTORS BY EACH ONE = 256 BYTE
struct D64_File
{
	char disk_image[SECTOR_COUNT][SECTOR_SIZE]; // EACH SECTOR IS 256 BYTE
	char error_info[SECTOR_COUNT];				// ERROR INFO IS 1 BYTE FOR EACH SECTOR.
};

// FLOPPY DISK SUPPORT

int main(int argc, char **argv)
{
	if (argv[1] == NULL)
	{
		fprintf(stderr,
				"Please specify a binary for emulate: %s <binary format file>",
				argv[0]);
		return 1;
	}
	prg_path = argv[2];
	struct D64_File f;
	FILE *file = fopen(argv[1], "rb");
	if (file == NULL)
	{
		perror("File open failed on csixtyfour: ");
		return -1;
	}
	size_t rom_size = fread(ROM, 1, ROM_SIZE, file);
	fclose(file);
	run_6510_cpu(ROM, rom_size);
	return 0;
}