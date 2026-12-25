#pragma once
enum {
	TB_COMMAND_NUM = 13,
};

typedef struct tb_config {
	FILE* cfgfile;
	char cmdVer[6];
	char commandList[TB_COMMAND_NUM][30];
	bool unlocked;
	int distributionFrequency;
} tb_config;

void tb_config_Init(tb_config* self);
void tb_config_drawLine(tb_config* self);
void tb_config_TB_cmd_mode(tb_config* self);
void tb_config_setUnlocked(tb_config* self, int num);
int tb_config_getUnlocked(tb_config* self);
extern tb_config cfg;
