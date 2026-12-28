#ifndef SIGNALS_DB_H
#define SIGNALS_DB_H
#include <stdint.h>

typedef struct { const char* protocol; uint32_t address; uint32_t command; const char* brand; } IRSignal;
typedef struct { const char* label; const IRSignal* signals; uint8_t sig_count; uint8_t page; } RemoteButton;

static const IRSignal sig_power[] = {
  {"Samsung32", 0x07000000U, 0x02000000U, "SAMSUNG"},
  {"RC5", 0x00000000U, 0x0C000000U, "GRUNDIG"},
  {"SIRC", 0x01000000U, 0x15000000U, "SONY"},
  {"RC5", 0x01000000U, 0x0C000000U, "TELEFUNKEN"},
  {"NEC", 0x04000000U, 0x08000000U, "VIZIO"},
  {"RC6", 0x00000000U, 0x0C000000U, "PHILLIPS"},
  {"NEC", 0x19000000U, 0x18000000U, "MEDION"},
  {"NEC", 0x49000000U, 0x1A000000U, "OPPO"},
  {"NECext", 0x64460000U, 0x5DA20000U, "FETCH"},
  {"NECext", 0x007F0000U, 0x0AF50000U, "DENVER"},
  {"NEC", 0x00000000U, 0x45000000U, "NEC"},
  {"NEC", 0x00000000U, 0x47000000U, "NEC"}
};

static const IRSignal sig_vol_up[] = {
  {"NECext", 0x007F0000U, 0x1BE40000U, "NECext"},
  {"NECext", 0x007F0000U, 0x1EE10000U, "NECext"},
  {"NECext", 0x027D0000U, 0x0CF30000U, "NECext"},
  {"NECext", 0x027D0000U, 0x0FF00000U, "NECext"},
  {"NECext", 0x00BF0000U, 0x44BB0000U, "NECext"},
  {"NECext", 0x00BF0000U, 0x48B70000U, "NECext"}
};

static const IRSignal sig_vol_down[] = {
  {"NEC", 0x04000000U, 0x03000000U, "NEC"},
  {"NEC", 0x40000000U, 0x1E000000U, "NEC"},
  {"NEC", 0x40000000U, 0x12000000U, "NEC"},
  {"NEC", 0x20000000U, 0x41000000U, "NEC"},
  {"NEC", 0x20000000U, 0x09000000U, "NEC"},
  {"NECext", 0x007F0000U, 0x1AE50000U, "NECext"}
};

static const IRSignal sig_mute[] = {
  {"NEC", 0x04000000U, 0x09000000U, "NEC"},
  {"NEC", 0x04000000U, 0x12000000U, "NEC"},
  {"NEC", 0x40000000U, 0x10000000U, "NEC"},
  {"NEC", 0x40000000U, 0x14000000U, "NEC"},
  {"NEC", 0x20000000U, 0x53000000U, "NEC"},
  {"NEC", 0x20000000U, 0x5A000000U, "NEC"}
};

static const IRSignal sig_ch_up[] = {
  {"NEC", 0x04000000U, 0x00000000U, "NEC"},
  {"NEC", 0x40000000U, 0x1B000000U, "NEC"},
  {"NEC", 0x40000000U, 0x11000000U, "NEC"},
  {"NEC", 0x20000000U, 0x02000000U, "NEC"},
  {"NEC", 0x20000000U, 0x03000000U, "NEC"},
  {"NECext", 0x007F0000U, 0x19E60000U, "NECext"}
};

static const IRSignal sig_ch_down[] = {
  {"NEC", 0x04000000U, 0x01000000U, "NEC"},
  {"NEC", 0x04000000U, 0x1A000000U, "NEC"},
  {"NEC", 0x40000000U, 0x1F000000U, "NEC"},
  {"NEC", 0x40000000U, 0x10000000U, "NEC"},
  {"NEC", 0x01000000U, 0x0D000000U, "NEC"},
  {"NEC", 0x01000000U, 0x05000000U, "NEC"}
};

static const IRSignal sig_menu[] = {
  {"NECext", 0x83550000U, 0x9A650000U, "NECext"},
  {"NECext", 0x027D0000U, 0x45BA0000U, "NECext"},
  {"NECext", 0x007F0000U, 0x57A80000U, "NECext"},
  {"NECext", 0x007F0000U, 0x11EE0000U, "NECext"},
  {"NEC", 0x04000000U, 0x43000000U, "NEC"},
  {"NEC", 0x04000000U, 0x4F000000U, "NEC"}
};

static const IRSignal sig_back[] = {
  {"NEC", 0x04000000U, 0x28000000U, "NEC"},
  {"NEC", 0x04000000U, 0x5B000000U, "NEC"},
  {"NEC", 0x20000000U, 0x0A000000U, "NEC"},
  {"NEC", 0x20000000U, 0x40000000U, "NEC"},
  {"NEC", 0x40000000U, 0x44000000U, "NEC"},
  {"NEC", 0x40000000U, 0x30000000U, "NEC"}
};

static const IRSignal sig_ok[] = {
  {"NECext", 0x007F0000U, 0x5AA50000U, "NECext"},
  {"NECext", 0x007F0000U, 0x10EF0000U, "NECext"},
  {"NECext", 0x027D0000U, 0x4AB50000U, "NECext"},
  {"NECext", 0x027D0000U, 0x4AB50000U, "NECext"},
  {"NECext", 0xEAC70000U, 0x2AD50000U, "NECext"},
  {"NEC", 0x04000000U, 0x44000000U, "NEC"}
};

static const IRSignal sig_up[] = {
  {"NECext", 0x007F0000U, 0x5EA10000U, "NECext"},
  {"NECext", 0x007F0000U, 0x0CF30000U, "NECext"},
  {"NECext", 0x83550000U, 0xB04F0000U, "NECext"},
  {"NECext", 0x83550000U, 0x86790000U, "NECext"},
  {"NECext", 0x027D0000U, 0x48B70000U, "NECext"},
  {"NECext", 0x027D0000U, 0x48B70000U, "NECext"}
};

static const IRSignal sig_down[] = {
  {"NECext", 0x007F0000U, 0x0DF20000U, "NECext"},
  {"NECext", 0x007F0000U, 0x56A90000U, "NECext"},
  {"NECext", 0x83550000U, 0xB24D0000U, "NECext"},
  {"NECext", 0x83550000U, 0x87780000U, "NECext"},
  {"NECext", 0x027D0000U, 0x4DB20000U, "NECext"},
  {"NEC", 0x04000000U, 0x41000000U, "NEC"}
};

static const IRSignal sig_left[] = {
  {"NECext", 0x007F0000U, 0x5BA40000U, "NECext"},
  {"NECext", 0x007F0000U, 0x0FF00000U, "NECext"},
  {"NECext", 0xEAC70000U, 0x1EE10000U, "NECext"},
  {"NECext", 0x83550000U, 0xB34C0000U, "NECext"},
  {"NEC", 0x04000000U, 0x07000000U, "NEC"},
  {"NEC", 0x04000000U, 0x47000000U, "NEC"}
};

static const IRSignal sig_right[] = {
  {"NECext", 0x007F0000U, 0x58A70000U, "NECext"},
  {"NECext", 0x007F0000U, 0x0EF10000U, "NECext"},
  {"NECext", 0xEAC70000U, 0x2DD20000U, "NECext"},
  {"NECext", 0xEAC70000U, 0xAD520000U, "NECext"},
  {"NECext", 0x83550000U, 0xB14E0000U, "NECext"},
  {"NEC", 0x04000000U, 0x06000000U, "NEC"}
};

static const IRSignal sig_source[] = {
  {"NEC", 0x04000000U, 0x0B000000U, "NEC"},
  {"NEC", 0x04000000U, 0x2F000000U, "NEC"},
  {"NEC", 0x20000000U, 0x07000000U, "NEC"},
  {"NEC", 0x20000000U, 0x40000000U, "NEC"},
  {"NEC", 0x40000000U, 0x14000000U, "NEC"},
  {"NEC", 0x40000000U, 0x0F000000U, "NEC"}
};

static const IRSignal sig_input[] = {
  {"NEC", 0x04000000U, 0x08000000U, "NEC"}
};

static const IRSignal sig_home[] = {
  {"NEC", 0x04000000U, 0x7C000000U, "NEC"},
  {"NEC", 0x04000000U, 0x2D000000U, "NEC"},
  {"NEC", 0x20000000U, 0x48000000U, "NEC"},
  {"NEC", 0x20000000U, 0x40000000U, "NEC"},
  {"NEC", 0x01000000U, 0x11000000U, "NEC"},
  {"NEC", 0x01000000U, 0x27000000U, "NEC"}
};

static const IRSignal sig_settings[] = {
  {"NEC", 0x04000000U, 0x43000000U, "NEC"},
  {"NEC", 0x04000000U, 0xE4000000U, "NEC"},
  {"NEC", 0x01000000U, 0x12000000U, "NEC"},
  {"NEC", 0x01000000U, 0x10000000U, "NEC"},
  {"NEC", 0x20000000U, 0x1C000000U, "NEC"},
  {"NEC", 0x20000000U, 0x0A000000U, "NEC"}
};

static const IRSignal sig_guide[] = {
  {"NEC", 0x04000000U, 0xAB000000U, "NEC"},
  {"NEC", 0x04000000U, 0x4C000000U, "NEC"},
  {"NEC", 0x01000000U, 0x13000000U, "NEC"},
  {"NEC", 0x01000000U, 0x4B000000U, "NEC"},
  {"NEC", 0x40000000U, 0x18000000U, "NEC"},
  {"NEC", 0x40000000U, 0x47000000U, "NEC"}
};

static const IRSignal sig_info[] = {
  {"NEC", 0x04000000U, 0xAA000000U, "NEC"},
  {"NEC", 0x04000000U, 0x1B000000U, "NEC"},
  {"NEC", 0x40000000U, 0x16000000U, "NEC"},
  {"NEC", 0x40000000U, 0x0A000000U, "NEC"},
  {"NEC", 0x20000000U, 0x0F000000U, "NEC"},
  {"NEC", 0x20000000U, 0x42000000U, "NEC"}
};

static const IRSignal sig_num0[] = {
  {"NEC", 0x04000000U, 0x10000000U, "NEC"},
  {"NEC", 0x04000000U, 0x00000000U, "NEC"},
  {"NEC", 0x40000000U, 0x00000000U, "NEC"},
  {"NEC", 0x20000000U, 0x1B000000U, "NEC"},
  {"NEC", 0x20000000U, 0x06000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x00FF0000U, "NECext"}
};

static const IRSignal sig_num1[] = {
  {"NEC", 0x04000000U, 0x11000000U, "NEC"},
  {"NEC", 0x04000000U, 0x01000000U, "NEC"},
  {"NEC", 0x40000000U, 0x01000000U, "NEC"},
  {"NEC", 0x20000000U, 0x00000000U, "NEC"},
  {"NEC", 0x20000000U, 0x52000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x01FE0000U, "NECext"}
};

static const IRSignal sig_num2[] = {
  {"NEC", 0x04000000U, 0x12000000U, "NEC"},
  {"NEC", 0x04000000U, 0x02000000U, "NEC"},
  {"NEC", 0x40000000U, 0x02000000U, "NEC"},
  {"NEC", 0x20000000U, 0x10000000U, "NEC"},
  {"NEC", 0x20000000U, 0x12000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x02FD0000U, "NECext"}
};

static const IRSignal sig_num3[] = {
  {"NEC", 0x04000000U, 0x13000000U, "NEC"},
  {"NEC", 0x04000000U, 0x03000000U, "NEC"},
  {"NEC", 0x40000000U, 0x03000000U, "NEC"},
  {"NEC", 0x20000000U, 0x11000000U, "NEC"},
  {"NEC", 0x20000000U, 0x50000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x03FC0000U, "NECext"}
};

static const IRSignal sig_num4[] = {
  {"NEC", 0x04000000U, 0x14000000U, "NEC"},
  {"NEC", 0x40000000U, 0x04000000U, "NEC"},
  {"NEC", 0x20000000U, 0x13000000U, "NEC"},
  {"NEC", 0x20000000U, 0x4E000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x04FB0000U, "NECext"},
  {"NECext", 0x86050000U, 0x03FC0000U, "NECext"}
};

static const IRSignal sig_num5[] = {
  {"NEC", 0x04000000U, 0x15000000U, "NEC"},
  {"NEC", 0x04000000U, 0x05000000U, "NEC"},
  {"NEC", 0x40000000U, 0x05000000U, "NEC"},
  {"NEC", 0x20000000U, 0x14000000U, "NEC"},
  {"NEC", 0x20000000U, 0x0E000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x05FA0000U, "NECext"}
};

static const IRSignal sig_num6[] = {
  {"NEC", 0x04000000U, 0x16000000U, "NEC"},
  {"NEC", 0x40000000U, 0x06000000U, "NEC"},
  {"NEC", 0x20000000U, 0x15000000U, "NEC"},
  {"NEC", 0x20000000U, 0x4C000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x06F90000U, "NECext"},
  {"NECext", 0x86050000U, 0x05FA0000U, "NECext"}
};

static const IRSignal sig_num7[] = {
  {"NEC", 0x04000000U, 0x17000000U, "NEC"},
  {"NEC", 0x04000000U, 0x07000000U, "NEC"},
  {"NEC", 0x40000000U, 0x07000000U, "NEC"},
  {"NEC", 0x20000000U, 0x17000000U, "NEC"},
  {"NEC", 0x20000000U, 0x4A000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x07F80000U, "NECext"}
};

static const IRSignal sig_num8[] = {
  {"NEC", 0x04000000U, 0x18000000U, "NEC"},
  {"NEC", 0x04000000U, 0x08000000U, "NEC"},
  {"NEC", 0x40000000U, 0x08000000U, "NEC"},
  {"NEC", 0x20000000U, 0x18000000U, "NEC"},
  {"NEC", 0x20000000U, 0x0A000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x08F70000U, "NECext"}
};

static const IRSignal sig_num9[] = {
  {"NEC", 0x04000000U, 0x19000000U, "NEC"},
  {"NEC", 0x04000000U, 0x09000000U, "NEC"},
  {"NEC", 0x40000000U, 0x09000000U, "NEC"},
  {"NEC", 0x20000000U, 0x19000000U, "NEC"},
  {"NEC", 0x20000000U, 0x48000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x09F60000U, "NECext"}
};

static const IRSignal sig_netflix[] = {
  {"NEC", 0x04000000U, 0x56000000U, "NEC"},
  {"NEC", 0x04000000U, 0xEB000000U, "NEC"},
  {"NEC", 0x40000000U, 0x58000000U, "NEC"},
  {"NEC", 0x6E000000U, 0x2A000000U, "NEC"},
  {"NECext", 0xEAC70000U, 0x52AD0000U, "NECext"},
  {"NECext", 0x027D0000U, 0x5FA00000U, "NECext"}
};

static const IRSignal sig_youtube[] = {
  {"NECext", 0x00BF0000U, 0xAA550000U, "NECext"},
  {"NECext", 0x00BF0000U, 0x5AA50000U, "NECext"},
  {"NECext", 0x027D0000U, 0x5DA20000U, "NECext"},
  {"NECext", 0x027D0000U, 0x59A60000U, "NECext"},
  {"NECext", 0x007F0000U, 0x4FB00000U, "NECext"},
  {"NECext", 0x007F0000U, 0x4EB10000U, "NECext"}
};

static const IRSignal sig_disney[] = {
  {"NECext", 0xEAC70000U, 0x0CF30000U, "NECext"},
  {"NECext", 0x00CE0000U, 0xDE210000U, "NECext"},
  {"NECext", 0x027D0000U, 0xA25D0000U, "NECext"},
  {"NEC", 0x04000000U, 0x31000000U, "NEC"},
  {"NEC", 0x04000000U, 0x1F000000U, "NEC"},
  {"Samsung32", 0x07000000U, 0xD1000000U, "Samsung32"}
};

static const IRSignal sig_prime[] = {
  {"NEC", 0x04000000U, 0x5C000000U, "NEC"},
  {"NEC", 0x04000000U, 0xEA000000U, "NEC"},
  {"NEC", 0x40000000U, 0x50000000U, "NEC"},
  {"Samsung32", 0x07000000U, 0xF4000000U, "Samsung32"},
  {"NECext", 0xEAC70000U, 0x4BB40000U, "NECext"},
  {"NECext", 0x027D0000U, 0xA15E0000U, "NECext"}
};

static const IRSignal sig_hulu[] = {
  {"NEC", 0x04000000U, 0xF9000000U, "NEC"},
  {"NEC", 0x04000000U, 0x5C000000U, "NEC"},
  {"NECext", 0xEAC70000U, 0x4DB20000U, "NECext"},
  {"NECext", 0x027D0000U, 0xA55A0000U, "NECext"},
  {"Samsung32", 0x07000000U, 0xBB000000U, "Samsung32"},
  {"Samsung32", 0x07000000U, 0xBB000000U, "Samsung32"}
};

static const IRSignal sig_play[] = {
  {"NEC", 0x04000000U, 0xB0000000U, "NEC"},
  {"NEC", 0x04000000U, 0x42000000U, "NEC"},
  {"NEC", 0x40000000U, 0x57000000U, "NEC"},
  {"NEC", 0x40000000U, 0x67000000U, "NEC"},
  {"NEC", 0x50000000U, 0x57000000U, "NEC"},
  {"NEC", 0x50000000U, 0x46000000U, "NEC"}
};

static const IRSignal sig_pause[] = {
  {"NEC", 0x04000000U, 0xBA000000U, "NEC"},
  {"NEC", 0x04000000U, 0x37000000U, "NEC"},
  {"NEC", 0x50000000U, 0x48000000U, "NEC"},
  {"NEC", 0x50000000U, 0x61000000U, "NEC"},
  {"NEC", 0x40000000U, 0x48000000U, "NEC"},
  {"NEC", 0x40000000U, 0x6A000000U, "NEC"}
};

static const IRSignal sig_stop[] = {
  {"NEC", 0x04000000U, 0xB1000000U, "NEC"},
  {"NEC", 0x04000000U, 0x4E000000U, "NEC"},
  {"NEC", 0x01000000U, 0x52000000U, "NEC"},
  {"NEC", 0x01000000U, 0x5A000000U, "NEC"},
  {"NEC", 0x40000000U, 0x54000000U, "NEC"},
  {"NEC", 0x40000000U, 0x68000000U, "NEC"}
};

static const IRSignal sig_rewind[] = {
  {"NECext", 0x027D0000U, 0x16E90000U, "NECext"},
  {"NECext", 0x027D0000U, 0x13EC0000U, "NECext"},
  {"NECext", 0xEAC70000U, 0x34CB0000U, "NECext"},
  {"NECext", 0x00BF0000U, 0x58A70000U, "NECext"},
  {"NEC", 0x04000000U, 0x8F000000U, "NEC"},
  {"NEC", 0x04000000U, 0x4F000000U, "NEC"}
};

static const IRSignal sig_forward[] = {
  {"NECext", 0x027D0000U, 0x17E80000U, "NECext"},
  {"NECext", 0x027D0000U, 0x56A90000U, "NECext"},
  {"NECext", 0x00BF0000U, 0x59A60000U, "NECext"},
  {"NECext", 0x00BF0000U, 0x56A90000U, "NECext"},
  {"NECext", 0xEAC70000U, 0x55AA0000U, "NECext"},
  {"NEC", 0x04000000U, 0x8E000000U, "NEC"}
};

static const IRSignal sig_rec[] = {
  {"Samsung32", 0x07000000U, 0x49000000U, "Samsung32"},
  {"NEC", 0x01000000U, 0x57000000U, "NEC"},
  {"NEC", 0x01000000U, 0x43000000U, "NEC"},
  {"NEC", 0x04000000U, 0xBD000000U, "NEC"},
  {"NEC", 0x04000000U, 0x34000000U, "NEC"},
  {"NEC", 0x08000000U, 0xCC000000U, "NEC"}
};

static const IRSignal sig_red[] = {
  {"NEC", 0x00000000U, 0x58000000U, "NEC"},
  {"NEC", 0x00000000U, 0x19000000U, "NEC"},
  {"NEC", 0x04000000U, 0x72000000U, "NEC"},
  {"NEC", 0x04000000U, 0x08000000U, "NEC"},
  {"NEC", 0x20000000U, 0x5C000000U, "NEC"},
  {"NECext", 0x00EF0000U, 0x04FB0000U, "NECext"}
};

static const IRSignal sig_green[] = {
  {"NEC", 0x00000000U, 0x59000000U, "NEC"},
  {"NEC", 0x00000000U, 0x1B000000U, "NEC"},
  {"NEC", 0x04000000U, 0x71000000U, "NEC"},
  {"NEC", 0x04000000U, 0x14000000U, "NEC"},
  {"NEC", 0x20000000U, 0x5D000000U, "NEC"},
  {"NECext", 0x00EF0000U, 0x05FA0000U, "NECext"}
};

static const IRSignal sig_yellow[] = {
  {"NEC", 0x04000000U, 0x63000000U, "NEC"},
  {"NEC", 0x04000000U, 0x1E000000U, "NEC"},
  {"NEC", 0x00000000U, 0x1C000000U, "NEC"},
  {"NEC", 0x00000000U, 0x42000000U, "NEC"},
  {"NEC", 0x20000000U, 0x5E000000U, "NEC"},
  {"NECext", 0x00EF0000U, 0x14EB0000U, "NECext"}
};

static const IRSignal sig_blue[] = {
  {"NEC", 0x00000000U, 0x45000000U, "NEC"},
  {"NEC", 0x00000000U, 0x11000000U, "NEC"},
  {"NEC", 0x04000000U, 0x61000000U, "NEC"},
  {"NEC", 0x04000000U, 0x06000000U, "NEC"},
  {"NEC", 0x20000000U, 0x5F000000U, "NEC"},
  {"NECext", 0x00EF0000U, 0x06F90000U, "NECext"}
};

static const IRSignal sig_aspect[] = {
  {"NECext", 0x027D0000U, 0x52AD0000U, "NECext"},
  {"NECext", 0x027D0000U, 0x47B80000U, "NECext"},
  {"NECext", 0x00300000U, 0x13EC0000U, "NECext"},
  {"NECext", 0x83550000U, 0x8A750000U, "NECext"},
  {"NEC", 0x04000000U, 0x79000000U, "NEC"},
  {"NEC", 0x04000000U, 0x77000000U, "NEC"}
};

static const IRSignal sig_cc[] = {
  {"NEC", 0x04000000U, 0x39000000U, "NEC"},
  {"NEC", 0x04000000U, 0x50000000U, "NEC"},
  {"NEC", 0x38000000U, 0x11000000U, "NEC"},
  {"NEC", 0x38000000U, 0x53000000U, "NEC"},
  {"NEC", 0x01000000U, 0x41000000U, "NEC"},
  {"NEC", 0x01000000U, 0x5A000000U, "NEC"}
};

static const IRSignal sig_text[] = {
  {"NEC", 0x04000000U, 0x20000000U, "NEC"},
  {"NEC", 0x01000000U, 0x53000000U, "NEC"},
  {"NEC", 0x01000000U, 0x13000000U, "NEC"},
  {"NEC", 0x40000000U, 0x17000000U, "NEC"},
  {"NEC", 0x40000000U, 0x54000000U, "NEC"},
  {"RC5", 0x01000000U, 0x3C000000U, "RC5"}
};

static const IRSignal sig_sleep[] = {
  {"NEC", 0x04000000U, 0x0E000000U, "NEC"},
  {"NEC", 0x04000000U, 0x1A000000U, "NEC"},
  {"NEC", 0x20000000U, 0x4E000000U, "NEC"},
  {"NEC", 0x20000000U, 0x1F000000U, "NEC"},
  {"NEC", 0x38000000U, 0x0D000000U, "NEC"},
  {"NECext", 0xEAC70000U, 0x629D0000U, "NECext"}
};

static const IRSignal sig_timer[] = {
  {"NECext", 0x837A0000U, 0x1C000000U, "NECext"},
  {"NECext", 0x01FE0000U, 0x04FB0000U, "NECext"},
  {"NECext", 0x07FD0000U, 0x0BF40000U, "NECext"},
  {"NEC", 0xFF000000U, 0x47000000U, "NEC"},
  {"NEC", 0x00000000U, 0x46000000U, "NEC"},
  {"RC5", 0x00000000U, 0x26000000U, "RC5"}
};

static const IRSignal sig_3d[] = {
  {"NEC", 0x04000000U, 0xDC000000U, "NEC"},
  {"NEC", 0x04000000U, 0x1E000000U, "NEC"},
  {"NEC", 0x31000000U, 0x82000000U, "NEC"},
  {"NEC", 0x01000000U, 0x08000000U, "NEC"},
  {"NECext", 0x00300000U, 0x8D720000U, "NECext"},
  {"NECext", 0x00300000U, 0x9C630000U, "NECext"}
};

static const IRSignal sig_audio[] = {
  {"NECext", 0x84E00000U, 0x659A0000U, "NECext"},
  {"NECext", 0x027D0000U, 0x50AF0000U, "NECext"},
  {"NECext", 0x86050000U, 0x48B70000U, "NECext"},
  {"NEC", 0x04000000U, 0x91000000U, "NEC"},
  {"NEC", 0x04000000U, 0x0A000000U, "NEC"},
  {"NEC", 0x38000000U, 0x1A000000U, "NEC"}
};

static const IRSignal sig_sound[] = {
  {"NEC", 0x80000000U, 0x08000000U, "NEC"},
  {"NEC", 0x00000000U, 0x18000000U, "NEC"},
  {"NEC", 0x04000000U, 0x52000000U, "NEC"},
  {"NECext", 0x0AF10000U, 0x02FD0000U, "NECext"},
  {"NECext", 0x007F0000U, 0x47B80000U, "NECext"},
  {"NECext", 0x84E00000U, 0x827D0000U, "NECext"}
};

static const IRSignal sig_picture[] = {
  {"NEC", 0x04000000U, 0x67000000U, "NEC"},
  {"NEC", 0x04000000U, 0x4D000000U, "NEC"},
  {"NEC", 0x38000000U, 0x51000000U, "NEC"},
  {"NEC", 0xA0000000U, 0x52000000U, "NEC"},
  {"NECext", 0x86050000U, 0x49B60000U, "NECext"},
  {"NECext", 0x33000000U, 0x0CF30000U, "NECext"}
};

static const IRSignal sig_fav[] = {
  {"NEC", 0x04000000U, 0x1E000000U, "NEC"},
  {"NEC", 0x01000000U, 0x38000000U, "NEC"},
  {"NEC", 0x01000000U, 0x5B000000U, "NEC"},
  {"NEC", 0x20000000U, 0x45000000U, "NEC"},
  {"NEC", 0x20000000U, 0x07000000U, "NEC"},
  {"NECext", 0x027D0000U, 0x17E80000U, "NECext"}
};

static const IRSignal sig_search[] = {
  {"Samsung32", 0x07000000U, 0x73000000U, "Samsung32"},
  {"NEC", 0x04000000U, 0x78000000U, "NEC"},
  {"NEC", 0x04000000U, 0x43000000U, "NEC"},
  {"NECext", 0x64460000U, 0x34CB0000U, "NECext"},
  {"NECext", 0x00BF0000U, 0x41BE0000U, "NECext"},
  {"RC6", 0x00000000U, 0xB4000000U, "RC6"}
};

static const IRSignal sig_apps[] = {
  {"NECext", 0x02FF0000U, 0x3DC20000U, "NECext"},
  {"NECext", 0x64460000U, 0x33CC0000U, "NECext"},
  {"NECext", 0x00BF0000U, 0x5FA00000U, "NECext"},
  {"NEC", 0x04000000U, 0x0F000000U, "NEC"},
  {"NEC", 0x04000000U, 0x7C000000U, "NEC"},
  {"NEC", 0x06000000U, 0x9F000000U, "NEC"}
};

static const IRSignal sig_freeze[] = {
  {"NECext", 0x83550000U, 0x926D0000U, "NECext"},
  {"NECext", 0x83550000U, 0x99660000U, "NECext"},
  {"NECext", 0x84E00000U, 0x9E610000U, "NECext"},
  {"NECext", 0x00300000U, 0x03FC0000U, "NECext"},
  {"NEC", 0x32000000U, 0x8B000000U, "NEC"},
  {"NEC", 0x32000000U, 0x06000000U, "NEC"}
};

static const RemoteButton remote_buttons[] = {
  {"POWER", sig_power, 12, 0},
  {"VOL+", sig_vol_up, 6, 1},
  {"VOL-", sig_vol_down, 6, 1},
  {"MUTE", sig_mute, 6, 1},
  {"CH+", sig_ch_up, 6, 1},
  {"CH-", sig_ch_down, 6, 1},
  {"MENU", sig_menu, 6, 2},
  {"BACK", sig_back, 6, 2},
  {"OK", sig_ok, 6, 2},
  {"UP", sig_up, 6, 2},
  {"DOWN", sig_down, 6, 2},
  {"LEFT", sig_left, 6, 2},
  {"RIGHT", sig_right, 6, 2},
  {"SOURCE", sig_source, 6, 3},
  {"INPUT", sig_input, 1, 3},
  {"HOME", sig_home, 6, 3},
  {"SETUP", sig_settings, 6, 3},
  {"GUIDE", sig_guide, 6, 3},
  {"INFO", sig_info, 6, 3},
  {"0", sig_num0, 6, 4},
  {"1", sig_num1, 6, 4},
  {"2", sig_num2, 6, 4},
  {"3", sig_num3, 6, 4},
  {"4", sig_num4, 6, 4},
  {"5", sig_num5, 6, 4},
  {"6", sig_num6, 6, 4},
  {"7", sig_num7, 6, 4},
  {"8", sig_num8, 6, 4},
  {"9", sig_num9, 6, 4},
  {"NFLX", sig_netflix, 6, 5},
  {"YT", sig_youtube, 6, 5},
  {"DPLUS", sig_disney, 6, 5},
  {"PRIME", sig_prime, 6, 5},
  {"HULU", sig_hulu, 6, 5},
  {"PLAY", sig_play, 6, 6},
  {"PAUSE", sig_pause, 6, 6},
  {"STOP", sig_stop, 6, 6},
  {"REW", sig_rewind, 6, 6},
  {"FFWD", sig_forward, 6, 6},
  {"REC", sig_rec, 6, 6},
  {"RED", sig_red, 6, 7},
  {"GRN", sig_green, 6, 7},
  {"YEL", sig_yellow, 6, 7},
  {"BLU", sig_blue, 6, 7},
  {"RATIO", sig_aspect, 6, 7},
  {"CC", sig_cc, 6, 7},
  {"TXT", sig_text, 6, 7},
  {"SLEEP", sig_sleep, 6, 7},
  {"TIMER", sig_timer, 6, 7},
  {"3D", sig_3d, 6, 7},
  {"AUDIO", sig_audio, 6, 7},
  {"SOUND", sig_sound, 6, 7},
  {"PIC", sig_picture, 6, 7},
  {"FAV", sig_fav, 6, 7},
  {"SRCH", sig_search, 6, 7},
  {"APPS", sig_apps, 6, 7},
  {"FRZ", sig_freeze, 6, 7}
};

#define REMOTE_BUTTON_COUNT 57
#define NUM_PAGES 8

static const char* const page_names[NUM_PAGES] = {
  "POWER","VOLUME","NAVI","SOURCE","NUMBERS","STREAM","MEDIA","TOOLS"
};

#endif
