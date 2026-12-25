/*CharData manager made by RFTtama*/
/*RFTtama all rights reserved*/
#pragma once
#ifndef DATA_DEFINED
#define DATA_DEFINED
enum {
	PLUSNUM = 5,
	BOOSTNUM = 2,
	MAX_BOOST = 10,
	D_EQUAL = 0,
	D_PLUS = 1,
	D_MINUS = 2,
	MAXDMG = 200,
};
static const double NORMAL_MAGN = 1.0;
static const double SPECIAL_MAGN = 1.25;
enum {
	RESULT_FREE = 5,
	RESULT_FREE2 = 10,
};
static const double DMG_RESISTANCE = 50.0;
#endif

typedef struct Skills {
	float skillStrength[2][E_SKILL_NUM];
} Skills;

void Skills_Init(Skills* self);
float Skills_GetSkillStrength(Skills* self, int identify, int skillIden);
extern Skills SC;

typedef struct Data {
	int identify;
	int hp;
	int at;
	int avoid;
	int avoidCnt;
	bool dmgBoost;
	bool shield;
	bool revenge;
	int shieldNum;
	int skill;
	double dmgPer;
	short int spDmgPer;
	short int critPer;
	int plusAt;
	int maxHp;
	int boostAt;
	float senses;
	float strength;
	int nowPtn;
	bool sklflg;
	double dmgPerBef;
	bool critFlg;
	double dmgResistance;
	int dmg;
	int calcDmg;
	int kPattern[4];
	int kDmg[4];
	struct Data* companion;
} Data;

void Data_Init(Data* self);
void Data_SetIdentify(Data* self, int identify);
int Data_GetIdentify(Data* self);
void Data_SetComp(Data* self, Data* comp);
int Data_CalcAT(Data* self);
void Data_AppHPlimit(Data* self);
void Data_SetHP(Data* self, int value, int formula);
int Data_GetHP(Data* self);
void Data_SetMaxHP(Data* self, int value, int formula);
int Data_GetMaxHP(Data* self);
float Data_GetHpPer(Data* self);
void Data_SetAT(Data* self, int value, int formula);
int Data_GetAT(Data* self);
void Data_SetPlusAT(Data* self, int value, int formula);
int Data_GetPlusAT(Data* self);
void Data_SetSpDmgPer(Data* self, short int value, int formula);
short int Data_GetSpDmgPer(Data* self);
int Data_Dmgd(Data* self, int at);
void Data_ResetDmg(Data* self);
void Data_Dmg(Data* self);
void Data_SetDmg(Data* self, int value, int formula);
void Data_CalDmg(Data* self);
void Data_SetDmgResistance(Data* self, double value, int formula);
void Data_SetDmgPerBef(Data* self, double value);
double Data_GetDmgPerInc(Data* self);
int Data_GetTotalDmg(Data* self);
int Data_GetDmg(Data* self);
void Data_SetDmgBoost(Data* self, bool Bool);
bool Data_GetDmgBoost(Data* self);
void Data_SetShield(Data* self, bool Bool);
bool Data_GetShield(Data* self);
void Data_SetShieldNum(Data* self, int value, int formula);
int Data_GetShieldNum(Data* self);
void Data_Decr(Data* self);
void Data_SetAvoidTurn(Data* self, int value, int formula);
int Data_GetAvoid(Data* self);
void Data_ResetAvoidCnt(Data* self);
void Data_PlusAvoidCnt(Data* self);
double Data_GetAvoidPer(Data* self);
double Data_GetHealPer(Data* self);
void Data_SetAvoid(Data* self, int value, int formula);
void Data_SetDmgPer(Data* self, double value, int formula);
double Data_GetDmgPer(Data* self);
void Data_SetCritper(Data* self, int value, int formula);
int Data_GetCritPer(Data* self);
void Data_SetSkill(Data* self, int value);
int Data_GetSkill(Data* self, bool truely);
float Data_GetSenses(Data* self);
void Data_CalcStrength(Data* self);
float Data_GetStrength(Data* self);
float Data_CompStrength(Data* self);
int Data_ExpectResult(Data* self);
void Data_SetRevenge(Data* self, bool Bool);
bool Data_GetRevenge(Data* self);
void Data_PatternPlus(Data* self, int ptn);
int Data_GetTotalPattern(Data* self, int ptn);
double Data_GetTotalPatternPer(Data* self, int ptn);
int Data_GetPatternDmg(Data* self, int ptn);
double Data_GetPatternDmgPer(Data* self, int ptn);
int Data_GetNowPtn(Data* self);
bool Data_GetSkillFlg(Data* self);
void Data_SetSkillFlg(Data* self, bool flg);
void Data_AdjustStrong(Data* self);
void Data_Weak(Data* self);
void Data_Boost(Data* self);
void Data_Heal(Data* self);
void Data_Shield(Data* self);
void Data_Atk(Data* self);
void Data_SpAtk(Data* self);
void Data_Ref(Data* self);
void Data_Crit(Data* self);
void Data_Revenge(Data* self);
void Data_ResetDmgPerBef(Data* self);
extern Data pla;
extern Data ene;
