#include "platform.h"
#include <string.h>
#include <errno.h>

void tb_fclose(FILE** file) {
	if (file != NULL && *file != NULL) {
		fclose(*file);
		*file = NULL;
	}
}

#ifdef _WIN32
#include <windows.h>

void tb_set_color(TbColor color) {
	WORD attr;
	switch (color) {
	case TB_COLOR_BLACK:   attr = FOREGROUND_INTENSITY; break;
	case TB_COLOR_RED:     attr = FOREGROUND_INTENSITY | FOREGROUND_RED; break;
	case TB_COLOR_GREEN:   attr = FOREGROUND_INTENSITY | FOREGROUND_GREEN; break;
	case TB_COLOR_YELLOW:  attr = FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN; break;
	case TB_COLOR_BLUE:    attr = FOREGROUND_INTENSITY | FOREGROUND_BLUE; break;
	case TB_COLOR_MAGENTA: attr = FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_BLUE; break;
	case TB_COLOR_CYAN:    attr = FOREGROUND_INTENSITY | FOREGROUND_BLUE | FOREGROUND_GREEN; break;
	case TB_COLOR_WHITE:   attr = FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_GREEN; break;
	case TB_COLOR_CLEAR:
	default:               attr = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_GREEN; break;
	}
	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attr);
}

void tb_set_randchar_color(int kind) {
	WORD attr = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_GREEN
		| BACKGROUND_RED | BACKGROUND_INTENSITY | FOREGROUND_INTENSITY;
	switch (kind) {
	case 0: attr |= COMMON_LVB_GRID_LVERTICAL; break;
	case 1: attr |= COMMON_LVB_GRID_RVERTICAL; break;
	default: attr |= COMMON_LVB_GRID_HORIZONTAL; break;
	}
	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attr);
}

int tb_fopen(FILE** file, const char* path, const char* mode) {
	return fopen_s(file, path, mode);
}

void tb_strcpy(char* dest, size_t dest_size, const char* src) {
	strcpy_s(dest, dest_size, src);
}

char* tb_gets(char* buf, size_t buf_size) {
	char* result = gets_s(buf, buf_size);
	if (result == NULL && buf_size > 0) {
		buf[0] = '\0';
	}
	return result;
}

void tb_localtime(struct tm* out, const time_t* timep) {
	localtime_s(out, timep);
}

void tb_strerror(char* buf, size_t buf_size, int errnum) {
	strerror_s(buf, buf_size, errnum);
}

#else /* 非Windows: ANSIエスケープと標準Cで代替する */

void tb_set_color(TbColor color) {
	const char* code;
	switch (color) {
	case TB_COLOR_BLACK:   code = "\033[90m"; break;
	case TB_COLOR_RED:     code = "\033[91m"; break;
	case TB_COLOR_GREEN:   code = "\033[92m"; break;
	case TB_COLOR_YELLOW:  code = "\033[93m"; break;
	case TB_COLOR_BLUE:    code = "\033[94m"; break;
	case TB_COLOR_MAGENTA: code = "\033[95m"; break;
	case TB_COLOR_CYAN:    code = "\033[96m"; break;
	case TB_COLOR_WHITE:   code = "\033[97m"; break;
	case TB_COLOR_CLEAR:
	default:               code = "\033[0m"; break;
	}
	fputs(code, stdout);
}

void tb_set_randchar_color(int kind) {
	(void)kind;
	fputs("\033[97;101m", stdout);
}

int tb_fopen(FILE** file, const char* path, const char* mode) {
	*file = fopen(path, mode);
	return (*file != NULL) ? 0 : errno;
}

void tb_strcpy(char* dest, size_t dest_size, const char* src) {
	if (dest_size == 0) return;
	strncpy(dest, src, dest_size - 1);
	dest[dest_size - 1] = '\0';
}

char* tb_gets(char* buf, size_t buf_size) {
	char* result = fgets(buf, (int)buf_size, stdin);
	if (result == NULL && buf_size > 0) {
		buf[0] = '\0';
	}
	if (result != NULL) {
		buf[strcspn(buf, "\r\n")] = '\0';
	}
	return result;
}

void tb_localtime(struct tm* out, const time_t* timep) {
	localtime_r(timep, out);
}

void tb_strerror(char* buf, size_t buf_size, int errnum) {
	const char* message = strerror(errnum);
	tb_strcpy(buf, buf_size, message != NULL ? message : "unknown error");
}

#endif
