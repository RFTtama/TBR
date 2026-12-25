#include "TBinclude.h"

APSN APS;

void APSN_Init(APSN* self) {
	memset(self, 0, sizeof(*self));
	{
		static const bool screw_initial[4][4] = {
	/*ene*/
	/*pla*/	{false, false, false, true},
			{true, false, false, false},
			{false, false, false, false},
			{false, true, false, false}
	};
		memcpy(self->screw, screw_initial, sizeof(self->screw));
	}
//constructor
		self->AIaccTotal = 0;
		self->AIrate = 0;
		self->ak = NULL;
		self->ak1 = NULL;
		self->ak2 = NULL;
		self->AIacc = 0;
		self->AItotal = 0;
		self->oldRate = 1000;
		self->rateCallFlg = false;
		self->AIoutputFlg = false;
		self->rateClass = 0;
		self->firstCont = 0x0001000100010001;
		for (int a = 0; a < 4; a++) {
			self->kp[a] = 0;
			for (int b = 0; b < 4; b++) {
				self->logAI[a][b] = 0x0001000100010001;
			}
		}
		self->streak = 0;
		self->maxRate = 0;
		self->AIdecide = NULL;
		self->maxDecideSearched = false;
		self->maxDecideValue = -1;
		self->maxDecideIden = -1;
}

double APSN_CalAvoid(APSN* self) {

		bool strike = SGManage_GetSf(&SGM, Pla);
		double avd = Data_GetAvoidPer(&ene);
		double ratio = 0.1;
		if (self->screw[*self->ak1 - 1][*self->ak2] == true) {
			ratio += 1.0;
		}
		unsigned int max[2] = { 999, 0 };
		for (int i = 0; i < 4; i++) {
			if (max[1] < self->kp[i]) {
				max[0] = i;
				max[1] = self->kp[i];
			}
		}
		if (max[0] <= 1 && strike) {
			ratio += 4.0;
		}
		if (avd < 100) {
			ratio -= 1.0;
		}
		if (ratio < 0.0)ratio = 0.0;
		return ratio;
}

short int APSN_GetAk(APSN* self, int tag) {

		short int* k;
		switch (tag) {
		case 0:
			k = self->ak;
			break;
		case 1:
			k = self->ak1;
			break;
		case 2:
			k = self->ak2;
			break;
		default:
			k = NULL;
			tb_strcpy(erstr, sizeof(erstr), "Unknown argment(program error)");
			errorOutput();
			startWait();
			exit(1);
		}
		if (tag < 2) {
			return *k - 1;
		}
		else {
			return *k;
		}
}

void APSN_ReadAIdata(APSN* self) {

		unsigned long long samp;
		unsigned char a;
		if (TurnMan_GetTurn(&T) > 0) {
			samp = self->logAI[APSN_GetAk(self, 1)][APSN_GetAk(self, 2)];
			for (a = 0; a < 4; a++) {
				self->kp[a] = samp & 0xffff;
				samp = samp >> 16;
			}
		}
}

void APSN_ReadAIdataAt(APSN* self, int k1, int k2) {

		unsigned long long samp;
		unsigned char a;
		if (TurnMan_GetTurn(&T) > 0) {
			samp = self->logAI[k1][k2];
			for (a = 0; a < 4; a++) {
				self->kp[a] = samp & 0xffff;
				samp = samp >> 16;
			}
		}
}

void APSN_ResetStreak(APSN* self) {

		self->streak = 0;
}

void APSN_PlusStreak(APSN* self) {

		self->streak++;
}

void APSN_MinusStreak(APSN* self) {

		self->streak--;
}

void APSN_SearchMaxDecide(APSN* self) {

		if (!self->maxDecideSearched) {
			for (int i = DECIDE_NUM - 1; i >= 0; i--) {
				if (APSN_GetAIdecide(self, i) > self->maxDecideValue && APSN_GetAIdecide(self, i) > 0) {
					self->maxDecideIden = i;
					self->maxDecideValue = APSN_GetAIdecide(self, i);
				}
			}
			self->maxDecideSearched = true;
		}
}

void APSN_SetAIdata(APSN* self, short int ak1, short int ak2, unsigned long long data) {

		self->logAI[ak1][ak2] = data;
}

void APSN_SetAk(APSN* self, short int* ak1p, short int* ak2p, short int* akp) {

		self->ak1 = ak1p;
		self->ak2 = ak2p;
		self->ak = akp;
}

short int APSN_AIpat(APSN* self) {

		unsigned int total, T;
		double pat[4] = { 0, 0, 0, 0 };
		unsigned char a;
		short int ak1;
		short int ak2;
		unsigned int kpi[4] = { 0, 0, 0, 0 };
		int rate2;
		ak1 = APSN_GetAk(self, 1);
		ak2 = APSN_GetAk(self, 2);
		APSN_ReadAIdata(self);
		kpi[0] = self->kp[3];
		if (ak2 != 1) {
			kpi[1] = self->kp[0];
		}
		else {
			kpi[0] = self->kp[0];
		}
		if (ak2 != 3) {
			kpi[3] = self->kp[1];
		}
		else {
			kpi[1] = self->kp[1];
		}
		kpi[ak2] = 0;
		int max = 0;
		for (int i = 1; i < 4; i++) {
			if (kpi[i] > kpi[max])max = i;
		}
		kpi[2] = (int)(kpi[max] * APSN_CalAvoid(self));
		kpi[ak2] = 0;
		for (a = 0, total = 0; a < 4; a++) {
			total = total + kpi[a];
		}
		rate2 = (int)((rate - 1000) * 0.015);//max:3000 :: 2000 * 0.015 = 30 ::31 /  31 - 1 = 0 :: max strength 
		if (rate2 > -1) {
			for (a = 0; a < 4; a++) {
				kpi[a] += total * (AI_THINK / (1 + rate2) - 1);
#ifdef OVER_WEIGHT_MODE
				kpi[a] *= kpi[a];
#endif
			}
		}
		else {
			for (a = 0; a < 4; a++) {
				kpi[a] += total * (AI_THINK / 1 - 1);
#ifdef OVER_WEIGHT_MODE
				kpi[a] *= kpi[a];
#endif
			}
		}
		kpi[ak2] = 0;
		for (a = 0, total = 0; a < 4; a++) {
			total = total + kpi[a];
		}
		for (a = 0; a < 4; a++) {
			pat[a] = (double)kpi[a] / total * PRECISION;
		}
		if (self->AIoutputFlg) {
			for (a = 0; a < 4; a++) {
				printf("%d :%.0lf%%, ", a + 1, pat[a] / 10.0);
			}
			printf("\n");
		}
		T = randnum(PRECISION) + 1;
		if (pat[0] > (float)T && ak2 != 0) {
			return 0;
		}
		else if (pat[0] + pat[1] >= (float)T && ak2 != 1) {
			return 1;
		}
		else if (pat[0] + pat[1] + pat[2] >= (float)T && ak2 != 2) {
			return 2;
		}
		if (pat[0] + pat[1] + pat[2] + pat[3] >= (float)T && ak2 != 3) {
			return 3;
		}
		else {
			tb_strcpy(erstr, sizeof(erstr), "AI process failed");
			errorOutput();
			exit(1);
		}
}

void APSN_SaveAI(APSN* self) {

		short int ak;
		short int ak1;
		int maxadr[4] = { 0, 0, 0, 0 };
		int ind = 0;
		ak = APSN_GetAk(self, 0);
		ak1 = APSN_GetAk(self, 1);
		APSN_ReadAIdata(self);
		maxadr[0] = 0;
		self->AItotal++;
		for (int i = 1; i < 4; i++) {
			if (self->kp[i] == self->kp[maxadr[ind]]) {
				maxadr[ind + 1] = i;
				ind++;
			}
			if (self->kp[i] > self->kp[maxadr[0]]) {
				maxadr[0] = i;
				ind = 0;
			}
		}
		for (int i = 0; i < ind + 1; i++) {
			if (maxadr[i] == ak) {
				self->AIacc++;
			}
		}
		self->kp[ak]++;
		unsigned long long samp = 0;
		unsigned char a;
		if (TurnMan_GetTurn(&T) > 0) {
			for (a = 0; a < 3; a++) {//kp3 kp2 kp1 kp0
				samp = samp + (unsigned long long)self->kp[3 - a];
				samp = samp << 16;
			}
			samp = samp + self->kp[0];
			self->logAI[APSN_GetAk(self, 1)][APSN_GetAk(self, 2)] = samp;
		}
}

void APSN_ResetAI(APSN* self) {

		int a, b;
		for (a = 0; a < 4; a++) {
			for (b = 0; b < 4; b++) {
				self->logAI[a][b] = 0x0001000100010001;
			}
		}
}

unsigned long long APSN_AIout(APSN* self, short int ak1, short int ak2) {

		return self->logAI[ak1][ak2];
}

void APSN_SetAIrate(APSN* self, int rate) {

		if (initFlg) {
			self->oldRate = 1000;
		}
		else if (rate < AI_RATE_MIN) {
			self->oldRate = AI_RATE_MIN;
		}
		else {
			self->oldRate = rate;
		}
}

int APSN_GetOldRate(APSN* self) {

		return self->oldRate;
}

int APSN_GetAIrate(APSN* self) {

		if (self->AIrate == 0) {
			return self->oldRate;
		}
		else {
			return self->AIrate;
		}
}

void APSN_SetRateClass(APSN* self, int value) {

		double mem1, mem3 = 0;
		if (value == LOSE)value = -1;
		if (value == WIN)value = 1;
		if (value == DRAW)value = 0;
		if (value == 1) {
			mem1 = value * AI_WIN_POINT;
		}
		else if (value == -1) {
			mem1 = value * AI_LOST_POINT;
		}
		else {
			mem1 = value;
		}
		if (APSN_GetStreak(self) > 1) {
			mem1 += APSN_GetStreak(self) * STREAK_POINTS;
		}
#ifdef CHECK_AI_RATE
		printf("Base:%.1lf\n", mem1);
#endif
		for (int i = 1; i < 3; i++) {
			if (DifferentManager_GetPerc(&DM, i) <= 1.0) {
				mem3 += DifferentManager_GetPerc(&DM, i);
			}
			else {
				mem3 += 1.0;
			}
		}
		mem3 /= 2.0;//calc average of performance
#ifdef CHECK_AI_RATE
		printf("Perform ratio:%.2lf\n", mem3);
#endif
		if (value != 0) {
			if (DifferentManager_GetPerc(&DM, 0) <= 1.0) {
				mem3 *= DifferentManager_GetPerc(&DM, 0);
			}
			else {
				mem3 *= 1.0;
			}
		}
#ifdef CHECK_AI_RATE
		printf("Dom:%.2lf\n", DifferentManager_GetPerc(&DM, 0));
		printf("Perform ratio included dom:%.2lf\n", mem3);
#endif
		if (value == -1) {
			mem1 *= 1.0 - mem3;
		}
		else {
			mem1 *= mem3;
		}
#ifdef CHECK_AI_RATE
		printf("Base included perform ratio:%.2lf\n", mem1);
#endif
		self->AIaccTotal = (double)self->AIacc / self->AItotal;
		if (self->AIaccTotal <= 0.15) {
			APSN_ResetAI(self);
		}
#ifdef CHECK_AI_RATE
		printf("Accrate:%.2lf\n", self->AIaccTotal);
		printf("Final points:%.2lf\n", mem1);
#endif
		double aiAdj = 1.0;
		if (value == 1) {//advt
			aiAdj -= Data_CompStrength(&pla) * RESULT_RATIO;
		}
		else if (value == -1) {//dadv
			aiAdj += Data_CompStrength(&pla) * RESULT_RATIO;
		}
		if (aiAdj < AIADJ_MIN) {
			aiAdj = AIADJ_MIN;
		}
		mem1 *= aiAdj;
#ifdef CHECK_AI_RATE
		printf("Included advt: % .2lf\n", mem1);
#endif
		self->rateClass = (int)mem1;
		self->rateCallFlg = true;
}

void APSN_CalAIrate(APSN* self) {

		if (self->rateCallFlg) {
			int result = 0;
			int rateDiv = (self->oldRate - 1000) / 300;
			result += self->oldRate;
			result += self->rateClass;
			if (result > AI_RATE_MAX) {
				self->AIrate = AI_RATE_MAX;//determine self->AIrate
			}
			else if (result < AI_RATE_MIN) {
				self->AIrate = AI_RATE_MIN;
			}
			else {
				self->AIrate = result;
			}
			if (self->AIrate > 1000) {
				if ((self->oldRate - 1000) % 300 != 299 && self->rateClass > 0 && ((self->AIrate - 1000) / 300) != rateDiv) {
					rateDiv = (self->AIrate - 1000) / 300;
					self->AIrate = 1000 + 300 * rateDiv - 1;
				}
				else if ((self->oldRate - 1000) % 300 != 0 && self->rateClass < 0 && ((self->AIrate - 1000) / 300) != rateDiv) {
					self->AIrate = 1000 + 300 * rateDiv;
				}
			}
			if (self->AIrate > APSN_GetMaxRate(self)) {
				APSN_SetMaxRate(self, self->AIrate);
			}
			APSN_AddAIdecideData(self);
		}
}

int APSN_GetAIDiff(APSN* self) {

		return (self->AIrate - self->oldRate);
}

double APSN_GetAIacc(APSN* self) {

		return self->AIaccTotal;
}

void APSN_SetAIoutputFlg(APSN* self, bool boolean) {

		self->AIoutputFlg = boolean;
}

double APSN_GetReleasePer(APSN* self) {

		double per;
		per = (APSN_GetAIrate(self) - 1000.0) / 2000.0;
		if (per < 0.0) {
			per = 0.0;
		}
		return per;
}

void APSN_SetFirstCont(APSN* self, unsigned long long fc) {

		self->firstCont = fc;
}

unsigned long long APSN_GetFirstCont(APSN* self) {

		return self->firstCont;
}

void APSN_SetStreak(APSN* self, int stre) {

		self->streak = stre;
}

int APSN_GetStreak(APSN* self) {

		return self->streak;
}

void APSN_CalcStreak(APSN* self, int wl) {

		if (self->streak == 0) {
			if (wl == WIN) {
				APSN_PlusStreak(self);
			}
			else if (wl == LOSE) {
				APSN_MinusStreak(self);
			}
		}
		else if (self->streak > 0) {
			if (wl == WIN) {
				APSN_PlusStreak(self);
			}
			else if (wl == LOSE) {
				APSN_ResetStreak(self);
				APSN_MinusStreak(self);
			}
			else {
				APSN_ResetStreak(self);
			}
		}
		else if (self->streak < 0) {
			if (wl == WIN) {
				APSN_ResetStreak(self);
				APSN_PlusStreak(self);
			}
			else if (wl == LOSE) {
				APSN_MinusStreak(self);
			}
			else {
				APSN_ResetStreak(self);
			}
		}
		else {
			APSN_ResetStreak(self);
		}
}

void APSN_SetMaxRate(APSN* self, int value) {

		self->maxRate = value;
}

int APSN_GetMaxRate(APSN* self) {

		return self->maxRate;
}

void APSN_SetAIdecide(APSN* self, int* pt) {

		self->AIdecide = pt;
}

int APSN_GetAIdecide(APSN* self, int args) {

		return *(self->AIdecide + args);
}

void APSN_AddAIdecideData(APSN* self) {

		if (APSN_GetAIrate(self) >= 1000) {
			if (*(self->AIdecide + ((APSN_GetAIrate(self) - 1000) / 100)) < 20) {
				*(self->AIdecide + ((APSN_GetAIrate(self) - 1000) / 100)) += 1;
			}
		}
}

int APSN_GetMaxAIdecideRate(APSN* self) {

		APSN_SearchMaxDecide(self);
		return (1000 + self->maxDecideIden * 100);
}

int APSN_GetMaxAIdecideRateValue(APSN* self) {

		APSN_SearchMaxDecide(self);
		return self->maxDecideValue;
}

int APSN_GetMaxAIdecide(APSN* self) {

		APSN_SearchMaxDecide(self);
		return self->maxDecideIden;
}

void APSN_InitAIdecide(APSN* self) {

		for (int i = 0; i < DECIDE_NUM; i++) {
			*(self->AIdecide + i) = 0;
		}
}

int APSN_GetMaxAIdecideRank(APSN* self) {

		int rate = APSN_GetMaxAIdecideRate(self);
		if (rate >= 1000) {
			return ((rate - 1000) / 300 + 1);
		}
		else {
			return 0;
		}
}

int APSN_GetMaxAIdecideRankDiv(APSN* self) {

		int rate = APSN_GetMaxAIdecideRate(self);
		if (rate >= 1000) {
			return ((rate - 1000) % 300 / 100 + 1);
		}
		else {
			return 0;
		}
}
