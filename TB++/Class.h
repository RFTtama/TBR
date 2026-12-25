#pragma once
#define G1 700
#define G2 90
#define G3 250
#define MAX_TURN 80
#define All 0
#define Pla 1
#define Ene 2

typedef struct TurnMan {
	int turn;
	int setturn;
} TurnMan;

void TurnMan_Init(TurnMan* self);
void TurnMan_PlusTurn(TurnMan* self);
int TurnMan_GetTurn(TurnMan* self);
int TurnMan_GetSetTurn(TurnMan* self);
int TurnMan_TurnRemains(TurnMan* self);
extern TurnMan T;

typedef struct EnemyManage {
	int EnemyIden;
	char entityname[3][11][ENAMES];
} EnemyManage;

void EnemyManage_Init(EnemyManage* self);
int EnemyManage_GetEi(EnemyManage* self);
void EnemyManage_SetEI(EnemyManage* self, int Iden);
void EnemyManage_GetEn(EnemyManage* self, int tag, char charbox[ENAMES]);
extern EnemyManage EM;

typedef struct SGManage {
	short int MaxSG[2];
	short int NowSG[2];
	bool SF[2];
} SGManage;

void SGManage_Init(SGManage* self);
void SGManage_ClearNowSG(SGManage* self, int tag);
void SGManage_SetMaxSG(SGManage* self, short int value, int tag);
short int SGManage_GetMaxSG(SGManage* self, int tag);
void SGManage_MinuMaxSG(SGManage* self, int tag);
void SGManage_PlusMaxSG(SGManage* self, int tag);
void SGManage_PlusNowSG(SGManage* self, short int value, int tag);
short int SGManage_GetNowSg(SGManage* self, int tag);
double SGManage_GerPer(SGManage* self, int tag);
bool SGManage_GetSf(SGManage* self, int tag);
void SGManage_ClearSF(SGManage* self, int tag);
extern SGManage SGM;

typedef struct DifferentManager {
	int total_b;
	int E1;
	int E2;
	int E3;
	struct ScoreManager {
			float Dominate;
			float Tenacity;
			int Perform;
			float Data0;
			int Data1t3[3];
		}Score;
	bool InitFlg;
} DifferentManager;

void DifferentManager_Init(DifferentManager* self);
void DifferentManager_SetTotal_b(DifferentManager* self, int value);
void DifferentManager_PlusTotal_b(DifferentManager* self);
int DifferentManager_GetTotal_b(DifferentManager* self);
void DifferentManager_SetDomi(DifferentManager* self, float value);
void DifferentManager_SetTena(DifferentManager* self, float value);
void DifferentManager_SetPerf(DifferentManager* self, int value);
void DifferentManager_InitData(DifferentManager* self);
void DifferentManager_InitE(DifferentManager* self, int e1, int e2, int e3);
void DifferentManager_SetData0(DifferentManager* self, float value);
void DifferentManager_SetData(DifferentManager* self, int tag);
void DifferentManager_CalcData(DifferentManager* self);
float DifferentManager_GetDomi(DifferentManager* self);
float DifferentManager_GetTena(DifferentManager* self);
int DifferentManager_GetPerf(DifferentManager* self);
float DifferentManager_CallData0(DifferentManager* self);
int DifferentManager_CallData(DifferentManager* self, int tag);
int DifferentManager_GetE(DifferentManager* self, int tag);
float DifferentManager_GetPerc(DifferentManager* self, int tag);
float DifferentManager_GetTrueDomi(DifferentManager* self);
extern DifferentManager DM;
