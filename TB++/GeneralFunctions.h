#pragma once
#include "MT.h"
#include <time.h>
#include <stdio.h>

enum {
	ER_STR_SIZE = 96,
};
extern char erstr[ER_STR_SIZE];

int randnum(int value);
/* 乱数・時間の差し替え（テスト用）。NULLを渡すと既定に戻る。 */
void tb_set_random_source(unsigned long (*source)(void));
void tb_seed_random(unsigned int seed);
void tb_set_clock_source(long (*source)(void));
long tb_now_ms(void);
void timer(int toTime);
void connum(int* adr_int32);
void connum_int16(short int* adr_int16);
void randchar(int c);
void errorOutput(void);
