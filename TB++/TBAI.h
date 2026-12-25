#pragma once
/*AI Pattern Systems made by RFTtama*/
/*RFTtama all rights recieved*/

/*define*/
//#define CHECK_AI_RATE
#define OUT_AI_RATE

#define PLUS 0
#define MINU 1
#define PRECISION 1000//To increase this value increases precision
#define AI_THINK 31//Ability of think. Increase this value makes AI weaker //dont change this value
#define AI_WIN_POINT 75.0//point
#define AI_LOST_POINT 60.0
#define AI_RATE_MAX 3000
#define AI_RATE_MIN 700
#define RESULT_RATIO 0.10
#define AIADJ_MIN 0.00
#define STREAK_POINTS 5
#define DECIDE_NUM 21
/********/

/* AI pattern systems new*/

typedef struct APSN {
	unsigned long long logAI[4][4];
	unsigned long long firstCont;
	short int* ak1;
	short int* ak2;
	short int* ak;
	unsigned int kp[4];
	int AIrate;
	int oldRate;
	int rateClass;
	int AIacc;
	int AItotal;
	double AIaccTotal;
	bool rateCallFlg;
	bool AIoutputFlg;
	int streak;
	int maxRate;
	int* AIdecide;
	bool maxDecideSerched;
	int maxDecideValue;
	int maxDecideIden;
	bool screw[4][4];
} APSN;

void APSN_Init(APSN* self);
double APSN_CalAvoid(APSN* self);
short int APSN_GetAk(APSN* self, int tag);
void APSN_ReadAIdata(APSN* self);
void APSN_ReadAIdataAt(APSN* self, int k1, int k2);
void APSN_ResetStreak(APSN* self);
void APSN_PlusStreak(APSN* self);
void APSN_MinusStreak(APSN* self);
void APSN_SerchMaxDecide(APSN* self);
void APSN_SetAIdata(APSN* self, short int ak1, short int ak2, unsigned long long data);
void APSN_SetAk(APSN* self, short int* ak1p, short int* ak2p, short int* akp);
short int APSN_AIpat(APSN* self);
void APSN_SaveAI(APSN* self);
void APSN_ResetAI(APSN* self);
unsigned long long APSN_AIout(APSN* self, short int ak1, short int ak2);
void APSN_SetAIrate(APSN* self, int rate);
int APSN_GetOldRate(APSN* self);
int APSN_GetAIrate(APSN* self);
void APSN_SetRateClass(APSN* self, int value);
void APSN_CalAIrate(APSN* self);
int APSN_GetAIDiff(APSN* self);
double APSN_GetAIacc(APSN* self);
void APSN_SetAIoutputFlg(APSN* self, bool boolean);
double APSN_GetReleasePer(APSN* self);
void APSN_SetFirstCont(APSN* self, unsigned long long fc);
unsigned long long APSN_GetFirstCont(APSN* self);
void APSN_SetStreak(APSN* self, int stre);
int APSN_GetStreak(APSN* self);
void APSN_CalcStreak(APSN* self, int wl);
void APSN_SetMaxRate(APSN* self, int value);
int APSN_GetMaxRate(APSN* self);
void APSN_SetAIdecide(APSN* self, int* pt);
int APSN_GetAIdecide(APSN* self, int args);
void APSN_AddAIdecideData(APSN* self);
int APSN_GetMaxAIdecideRate(APSN* self);
int APSN_GetMaxAIdecideRateValue(APSN* self);
int APSN_GetMaxAIdecide(APSN* self);
void APSN_InitAIdecide(APSN* self);
int APSN_GetMaxAIdecideRank(APSN* self);
int APSN_GetMaxAIdecideRankDiv(APSN* self);
extern APSN APS;
