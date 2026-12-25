#pragma once
#include "MT.h"
#include <time.h>
#include <stdio.h>

enum {
	ER_STR_SIZE = 96,
};
extern char erstr[ER_STR_SIZE];

int randnum(int value);
void timer(int toTime);
void connum(int* adr_int32);
void connum_int16(short int* adr_int16);
void randchar(int c);
void errorOutput(void);
