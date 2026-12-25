#pragma once
#include "platform.h"
/*Macros*/
#define savepatt1 name, data1[MLV], data1[Mxp], stgProgress, fpo, item, stage, Data_GetSkill(&pla, true), ac, skpt
#define savepatt2 APSN_GetAIrate(&APS), dislike, total_b, wlpattern[0], wlpattern[1] \
, s_rate, dominated, sklXp[0], sklLv[0], sklXp[1], sklLv[1] \
, sklXp[2], sklLv[2], VERSION, unlock_key, firstCont, calcDmg, APSN_GetStreak(&APS), APSN_GetMaxRate(&APS) \
, tb_config_getUnlocked(&cfg), APSN_GetAIdecide(&APS, 0), APSN_GetAIdecide(&APS, 1), APSN_GetAIdecide(&APS, 2), APSN_GetAIdecide(&APS, 3)\
, APSN_GetAIdecide(&APS, 4), APSN_GetAIdecide(&APS, 5), APSN_GetAIdecide(&APS, 6), APSN_GetAIdecide(&APS, 7), APSN_GetAIdecide(&APS, 8)\
, APSN_GetAIdecide(&APS, 9), APSN_GetAIdecide(&APS, 10), APSN_GetAIdecide(&APS, 11), APSN_GetAIdecide(&APS, 12), APSN_GetAIdecide(&APS, 13)\
, APSN_GetAIdecide(&APS, 14), APSN_GetAIdecide(&APS, 15), APSN_GetAIdecide(&APS, 16), APSN_GetAIdecide(&APS, 17), APSN_GetAIdecide(&APS, 18)\
, APSN_GetAIdecide(&APS, 19), APSN_GetAIdecide(&APS, 20)
#define ent if (EnemyManage_GetEi(&EM) == 8)data2[Etier]++;
#define enttier if(data2[Etier] > 5)data2[Etier] = 5;
#define sk1cp if(Data_GetSkill(&pla, false) == 1 && spsk1 > 0)data1[Mskc]++;
/**************/
/*defines*/
enum {
	VERSION = 130,
	CNUM = 25,
	RANK_NUM = 8,
	cMaxn = 0,
	cnown = 1,
	ENAMES = 25,
	READ = 0,
	WRITE = 1,
	LOSE = 1,
	WIN = 2,
	DRAW = 3,
	MLV = 0,
	Mxp = 1,
	Mreborn = 2,
	Mmode = 3,
	Mskc = 4,
	Mill = 5,
	Etier = 0,
	Ecnt = 1,
	Ecnt2 = 2,
	TOTAL_SKL = 3,
	ARGE = 40,
	MAZOKU_SKILL = 20,
	keysize = 0x7ffffffe,
	Nxp = 700,
	ITEMNUM = 18,
	MAX_SKPT = 8000,
};
static const double TO_INT = 0.99999999;
enum {
	E_SKILL_NUM = 12,
};
#define savet1 "TheBattle  %s %d %d %d %ld %lld %d %d %d %d "
#define savet2 "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %lld %lld %d %d %d %d %d %d %d %d %d %d\
 %d %d %d %d %d %d %d %d %d %d %d %d %d %d"
static inline void fcblack(void) { tb_set_color(TB_COLOR_BLACK); }
static inline void fcred(void) { tb_set_color(TB_COLOR_RED); }
static inline void fcgreen(void) { tb_set_color(TB_COLOR_GREEN); }
static inline void fcyellow(void) { tb_set_color(TB_COLOR_YELLOW); }
static inline void fcblue(void) { tb_set_color(TB_COLOR_BLUE); }
static inline void fcmagenta(void) { tb_set_color(TB_COLOR_MAGENTA); }
static inline void fccyan(void) { tb_set_color(TB_COLOR_CYAN); }
static inline void fcwhite(void) { tb_set_color(TB_COLOR_WHITE); }
static inline void fcclear(void) { tb_set_color(TB_COLOR_CLEAR); }

//modes
//#define RELEASE
#define SHOW_PERF
