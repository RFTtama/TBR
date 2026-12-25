#include "TBinclude.h"

TurnMan T;

void TurnMan_Init(TurnMan* self) {
	memset(self, 0, sizeof(*self));

		self->turn = 0;
		self->setturn = MAX_TURN;
}

void TurnMan_PlusTurn(TurnMan* self) {

		self->turn++;
}

int TurnMan_GetTurn(TurnMan* self) {

		return self->turn;
}

int TurnMan_GetSetTurn(TurnMan* self) {

		return self->setturn;
}

int TurnMan_TurnRemains(TurnMan* self) {

		return self->setturn - self->turn;
}

EnemyManage EM;

void EnemyManage_Init(EnemyManage* self) {
	memset(self, 0, sizeof(*self));
	{
		static const char entityname_initial[3][11][ENAMES] = { "ゾンビ", "狂犬", "ゴースト", "裏切者", "記憶の模倣", "悪夢", "邪神", "邪神Ⅱ", "霞んだ記憶", "確認不能", "闇の猟犬",/*stage 0*/
		"フロート", "ナル", "実験体Ⅰ","あの世の使者", "アルジオロジー", "ボイド","フィニート" ,"エル", "霞んだ記憶", "確認不能", "闇の猟犬",/*stage 1*/
		"偽りの希望", "", "", "", "", "", "", "", "霞んだ記憶", "確認不能", "闇の猟犬",/*stage 2*/
	};
		memcpy(self->entityname, entityname_initial, sizeof(self->entityname));
	}
}

int EnemyManage_GetEi(EnemyManage* self) {

	return self->EnemyIden;
}

void EnemyManage_SetEI(EnemyManage* self, int Iden) {

	self->EnemyIden = Iden;
}

void EnemyManage_GetEn(EnemyManage* self, int tag, char charbox[ENAMES]) {
	int i;
	if (tag < 0 || tag >= 3 || self->EnemyIden < 0 || self->EnemyIden >= 11) {
		charbox[0] = '\0';
		return;
	}
	for (i = 0; i < ENAMES - 1 && self->entityname[tag][self->EnemyIden][i] != '\0'; i++) {
		charbox[i] = self->entityname[tag][self->EnemyIden][i];
	}
	charbox[i] = '\0';
}

SGManage SGM;

void SGManage_Init(SGManage* self) {
	memset(self, 0, sizeof(*self));
}

void SGManage_ClearNowSG(SGManage* self, int tag) {

	switch (tag) {
	case All:
		self->NowSG[0] = 0;
		self->NowSG[1] = 0;
		break;

	case Pla:
		self->NowSG[0] = 0;
		break;

	case Ene:
		self->NowSG[1] = 0;
		break;

	default:
		break;
	}
}

void SGManage_SetMaxSG(SGManage* self, short int value, int tag) {

	switch (tag) {
	case All:
		self->MaxSG[0] = value;
		self->MaxSG[1] = value;
		Data_SetCritper(&pla, 100 + value * 5, D_EQUAL);
		Data_SetCritper(&ene, 100 + value * 5, D_EQUAL);
		break;

	case Pla:
		self->MaxSG[0] = value;
		Data_SetCritper(&ene, 100 + value * 5, D_EQUAL);
		break;

	case Ene:
		self->MaxSG[1] = value;
		Data_SetCritper(&pla, 100 + value * 5, D_EQUAL);
		break;

	default:
		break;
	}
}

short int SGManage_GetMaxSG(SGManage* self, int tag) {

	switch (tag) {
	case Pla:
		return self->MaxSG[0];
	case Ene:
		return self->MaxSG[1];
	default:
		return -1;
	}
}

void SGManage_MinuMaxSG(SGManage* self, int tag) {

	switch (tag) {
	case All:
		self->MaxSG[0]--;
		self->MaxSG[1]--;
		break;

	case Pla:
		self->MaxSG[0]--;
		break;

	case Ene:
		self->MaxSG[1]--;
		break;

	default:
		break;
	}
}

void SGManage_PlusMaxSG(SGManage* self, int tag) {

	switch (tag) {
	case All:
		self->MaxSG[0]--;
		self->MaxSG[1]--;
		break;

	case Pla:
		self->MaxSG[0]--;
		break;

	case Ene:
		self->MaxSG[1]--;
		break;

	default:
		break;
	}
	if (self->MaxSG[0] <= 0)self->MaxSG[0] = 1;
	if (self->MaxSG[1] <= 0)self->MaxSG[1] = 1;
}

void SGManage_PlusNowSG(SGManage* self, short int value, int tag) {

	switch (tag) {
	case All:
		self->NowSG[0] += value;
		self->NowSG[1] += value;
		break;

	case Pla:
		self->NowSG[0] += value;
		break;

	case Ene:
		self->NowSG[1] += value;
		break;

	default:
		break;
	}
	if (self->NowSG[0] > self->MaxSG[0])self->NowSG[0] = self->MaxSG[0];
	if (self->NowSG[1] > self->MaxSG[1])self->NowSG[1] = self->MaxSG[1];
	if (self->NowSG[0] <= -1)self->NowSG[0] = -1;
	if (self->NowSG[1] <= -1)self->NowSG[1] = -1;
}

short int SGManage_GetNowSg(SGManage* self, int tag) {

	switch (tag) {
	case Pla:
		return self->NowSG[0];
		break;

	case Ene:
		return self->NowSG[1];
		break;

	default:
		return 0;
	}
}

double SGManage_GerPer(SGManage* self, int tag) {

	return (double)self->NowSG[tag - 1] / self->MaxSG[tag - 1];
}

bool SGManage_GetSf(SGManage* self, int tag) {

	switch (tag) {
	case Pla:
		if (self->MaxSG[0] == self->NowSG[0]) {
			self->SF[0] = true;
		}
		break;

	case Ene:
		if (self->MaxSG[1] == self->NowSG[1]) {
			self->SF[1] = true;
		}
		break;

	default:
		break;
	}
	return self->SF[tag - 1];
}

void SGManage_ClearSF(SGManage* self, int tag) {

	switch (tag) {
	case All:
		self->SF[0] = false;
		self->SF[1] = false;
		self->NowSG[0] = -1;
		self->NowSG[1] = -1;
		break;

	case Pla:
		self->SF[0] = false;
		self->NowSG[0] = -1;
		break;

	case Ene:
		self->SF[1] = false;
		self->NowSG[1] = -1;
		break;

	default:
		break;
	}
}

DifferentManager DM;

void DifferentManager_Init(DifferentManager* self) {
	memset(self, 0, sizeof(*self));
	self->InitFlg = false;

		self->total_b = 0;
		self->E1 = 0;
		self->E2 = 0;
		self->E3 = 0;
		self->Score.Dominate = 0;
		self->Score.Tenacity = 0;
		self->Score.Perform = 0;
		self->Score.Data0 = 0;
		for (int a = 0; a < 3; a++) {
			self->Score.Data1t3[a] = 0;
		}
}

void DifferentManager_SetTotal_b(DifferentManager* self, int value) {

	self->total_b = value;
}

void DifferentManager_PlusTotal_b(DifferentManager* self) {

	self->total_b++;
}

int DifferentManager_GetTotal_b(DifferentManager* self) {

	return self->total_b;
}

void DifferentManager_SetDomi(DifferentManager* self, float value) {

	self->Score.Dominate = value;
}

void DifferentManager_SetTena(DifferentManager* self, float value) {

	self->Score.Tenacity = value;
}

void DifferentManager_SetPerf(DifferentManager* self, int value) {

	self->Score.Perform += value;
	if (self->Score.Perform < 0)self->Score.Perform = 0;
}

void DifferentManager_InitData(DifferentManager* self) {

	self->Score.Data0 = 0.0;
	self->Score.Data1t3[0] = 1;
	self->Score.Data1t3[1] = 1;
	self->Score.Data1t3[2] = 1000;
	self->Score.Perform = 0;
}

void DifferentManager_InitE(DifferentManager* self, int e1, int e2, int e3) {

	self->E1 = e1;
	self->E2 = e2;
	self->E3 = e3;
}

void DifferentManager_SetData0(DifferentManager* self, float value) {

	self->Score.Data0 = value;
}

void DifferentManager_SetData(DifferentManager* self, int tag) {

	self->Score.Data1t3[tag - 1]++;
}

void DifferentManager_CalcData(DifferentManager* self) {

	DifferentManager_SetData0(self, (float)DifferentManager_CallData(self, 1) / DifferentManager_CallData(self, 2));
	DifferentManager_SetData0(self, DifferentManager_CallData0(self) * DifferentManager_CallData(self, 3));
	DifferentManager_SetDomi(self, DifferentManager_CallData0(self));
}

float DifferentManager_GetDomi(DifferentManager* self) {

	return self->Score.Dominate;
}

float DifferentManager_GetTena(DifferentManager* self) {

	return self->Score.Tenacity;
}

int DifferentManager_GetPerf(DifferentManager* self) {

	return self->Score.Perform;
}

float DifferentManager_CallData0(DifferentManager* self) {

	return self->Score.Data0;
}

int DifferentManager_CallData(DifferentManager* self, int tag) {

	return self->Score.Data1t3[tag - 1];
}

int DifferentManager_GetE(DifferentManager* self, int tag) {

	switch (tag) {
	case 1:
		return self->E1;

	case 2:
		return self->E2;

	case 3:
		return self->E3;

	default:
		return 0;
	}
}

float DifferentManager_GetPerc(DifferentManager* self, int tag) {

	switch (tag) {
	case 0:
		return (float)DifferentManager_GetTrueDomi(self) / self->E1;

	case 1:
		return (float)DifferentManager_GetTena(self) / self->E2;

	case 2:
		return (float)DifferentManager_GetPerf(self) / self->E3;

	default:
		return 0.0;
	}
}

float DifferentManager_GetTrueDomi(DifferentManager* self) {

	if (DifferentManager_GetDomi(self) > 1000) {
		return self->Score.Dominate - 1000;
	}
	else {
		return 0.0;
	}
}
