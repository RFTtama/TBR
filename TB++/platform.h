#pragma once
/* プラットフォーム依存（Windowsコンソール・MSVC固有関数）をここに閉じ込める層。
   ゲーム側のコードは windows.h や *_s 系関数を直接使わず、このヘッダの関数を使う。 */
#include <stdio.h>
#include <time.h>

typedef enum TbColor {
	TB_COLOR_BLACK,
	TB_COLOR_RED,
	TB_COLOR_GREEN,
	TB_COLOR_YELLOW,
	TB_COLOR_BLUE,
	TB_COLOR_MAGENTA,
	TB_COLOR_CYAN,
	TB_COLOR_WHITE,
	TB_COLOR_CLEAR
} TbColor;

void tb_set_color(TbColor color);
/* randchar用の特殊な文字属性（WindowsのCOMMON_LVB_GRID_*） */
void tb_set_randchar_color(int kind);

/* MSVCの *_s 系関数の代替。戻り値はfopen_sと同じく成功時0。 */
int tb_fopen(FILE** file, const char* path, const char* mode);
/* 閉じてNULLを入れる。二重close防止用。 */
void tb_fclose(FILE** file);
void tb_strcpy(char* dest, size_t dest_size, const char* src);
char* tb_gets(char* buf, size_t buf_size);
void tb_localtime(struct tm* out, const time_t* timep);
void tb_strerror(char* buf, size_t buf_size, int errnum);
