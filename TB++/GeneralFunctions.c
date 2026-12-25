#include "TBinclude.h"

char erstr[ER_STR_SIZE];

int randnum(int value)
{
	int randomVal;
	if (value > 0) {
		randomVal = genrand_int32() % value;
	}
	else {
		randomVal = 0;
	}
	return randomVal;
}

void timer(int toTime)
{
	clock_t start, clockt;
	start = clock();
	clockt = clock();      /* time = 1ms.....1s = 1000ms   */
	while (clockt - start <= toTime) {
		clockt = clock();
	}
}

void connum(int* adr_int32) {
	char s[255] = { 0 };
	if (fgets(s, sizeof(s), stdin) == NULL) {
		/* EOF時は0を入れて戻る（未初期化・無限ループ防止） */
		*adr_int32 = 0;
		return;
	}
	*adr_int32 = atoi(s);
}

void connum_int16(short int* adr_int16) {
	short int mem = 0;
	char s[255] = { 0 };
	while (mem < 48 || mem > 57) {
		if (tb_gets(s, sizeof(s)) == NULL) {
			/* EOF時は0を入れて戻る */
			*adr_int16 = 0;
			return;
		}
		mem = (unsigned char)s[0];
	}
	mem -= 48;
	*adr_int16 = mem;
}

void randchar(int c) {
	unsigned char a = 0xff, b;
	time_t t;
	time(&t);
	c--;
	for (int i = 0; i <= c; i++) {
		a = genrand_int32() % 0x06 + 2;
		a = a << 4;
		b = genrand_int32() % 0x10;
		a = a + b;
		switch (a % 3) {
		case 0:
			tb_set_randchar_color(0);
			break;
		case 1:
			tb_set_randchar_color(1);
			break;
		case 2:
			tb_set_randchar_color(2);
		}

		printf("%c", a);
		timer(10);
	}
	SetColor();
	printf("\n");
}

void errorOutput(void) {
	printf("\aError: %s\n\n", erstr);
	FILE* log;
	if(tb_fopen(&log, "ErrorLog.txt", "a") != 0){
		printf("Error: Log output failed\n");
	}
	else {
		fprintf(log, "Error: %s\n\n", erstr);
		tb_fclose(&log);
	}
	startWait();
}