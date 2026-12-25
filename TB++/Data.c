#include "TBinclude.h"

Skills SC;

void Skills_Init(Skills* self) {
	memset(self, 0, sizeof(*self));
	{
		static const float skillStrength_initial[2][E_SKILL_NUM] = {
		{0, 4, 4, 4},
		{0, 5, 4, 4, 5, 5, 7, 3, 7, 5, 7, 7 }
	};
		memcpy(self->skillStrength, skillStrength_initial, sizeof(self->skillStrength));
	}
}

float Skills_GetSkillStrength(Skills* self, int identify, int skillIden) {

		if (identify == 0 && ac > 4) {
			return (self->skillStrength[identify][skillIden] + 2);
		}
		else {
			return self->skillStrength[identify][skillIden];
		}
}

Data pla;
Data ene;

void Data_Init(Data* self) {
	memset(self, 0, sizeof(*self));
//constructor
			self->hp = 1000;
			self->at = 50;
			self->avoid = 1;
			self->avoidCnt = 1;
			self->dmgBoost = false;
			self->shield = false;
			self->revenge = false;
			self->shieldNum = 0;
			self->skill = 0;
			self->dmgPer = 100;
			self->spDmgPer = 0;
			self->critPer = 100;
			self->plusAt = 0;
			self->maxHp = 10000;
			self->boostAt = 0;
			self->senses = 2.0;
			self->strength = 0;
			self->companion = NULL;
			self->dmg = 0;
			self->identify = -1;
			self->calcDmg = 0;
			for (int a = 0; a < 4; a++) {
				self->kPattern[a] = 0;
				self->kDmg[a] = 0;
			}
			self->nowPtn = 0;
			self->sklflg = true;
			self->dmgPerBef = 0;
			self->critFlg = false;
			self->dmgResistance = DMG_RESISTANCE;
}

void Data_SetIdentify(Data* self, int identify) {

			self->identify = identify;
}

int Data_GetIdentify(Data* self) {

			return self->identify;
}

void Data_SetComp(Data* self, Data* comp) {

			self->companion = comp;
}

int Data_CalcAT(Data* self) {

			int trueAT = self->at;
			trueAT += PLUSNUM * (self->plusAt + self->boostAt);
			return trueAT;
}

void Data_AppHPlimit(Data* self) {

			if (self->hp > self->maxHp) {
				self->hp = self->maxHp;
			}
}

void Data_SetHP(Data* self, int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->hp = value;
				break;
			case D_PLUS:
				self->hp += value;
				break;
			case D_MINUS:
				self->hp -= value;
				break;
			}
}

int Data_GetHP(Data* self) {

			return self->hp;
}

void Data_SetMaxHP(Data* self, int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->maxHp = value;
				break;
			case D_PLUS:
				self->maxHp -= value;
				break;
			case D_MINUS:
				self->maxHp -= value;
				break;
			}
			if (self->maxHp < 1) {
				self->maxHp = 1;
			}
}

int Data_GetMaxHP(Data* self) {

			return self->maxHp;
}

float Data_GetHpPer(Data* self) {

			return self->hp / (float)self->maxHp;
}

void Data_SetAT(Data* self, int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->at = value;
				break;
			case D_PLUS:
				self->at += value;
				break;
			case D_MINUS:
				self->at -= value;
				break;
			}
			if (self->at <= 0) {
				self->at = 1;
			}
}

int Data_GetAT(Data* self) {

			return self->at;
}

void Data_SetPlusAT(Data* self, int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->plusAt = value;
				break;
			case D_PLUS:
				self->plusAt += value;
				break;
			case D_MINUS:
				self->plusAt -= value;
				break;
			}
			if (self->plusAt < 0) {
				self->plusAt = 0;
			}
}

int Data_GetPlusAT(Data* self) {

			return self->plusAt + self->boostAt;
}

void Data_SetSpDmgPer(Data* self, short int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->spDmgPer = value;
				break;
			case D_PLUS:
				self->spDmgPer += value;
				break;
			case D_MINUS:
				self->spDmgPer -= value;
				break;
			}
}

short int Data_GetSpDmgPer(Data* self) {

			return self->spDmgPer;
}

int Data_Dmgd(Data* self, int at) {

			float per;
			per = (float)at - (float)self->hp / self->maxHp * at;
			return  (at - randnum((int)per));
}

void Data_ResetDmg(Data* self) {

			self->dmg = 0;
			self->calcDmg = 0;
}

void Data_Dmg(Data* self) {

			if (self->calcDmg > 0) {
				self->kDmg[Data_GetNowPtn(self->companion)] += self->calcDmg;
			}
			if ((self->shieldNum > 0) && (self->calcDmg - self->shieldNum > 0) && (self->calcDmg > 0)) {
				self->calcDmg -= self->shieldNum;
				self->shieldNum = 0;
			}
			else if ((self->shieldNum > 0) && (self->calcDmg > 0)) {
				self->shieldNum -= self->calcDmg;
				self->calcDmg = 0;
			}
			self->hp -= self->calcDmg;
}

void Data_SetDmg(Data* self, int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->dmg = value;
				break;
			case D_PLUS:
				self->dmg += value;
				break;
			case D_MINUS:
				self->dmg -= value;
				break;
			}
}

void Data_CalDmg(Data* self) {

			self->calcDmg = self->dmg;
			if (self->calcDmg > 0) {
				self->calcDmg = (int)((self->calcDmg * (self->dmgPer + self->spDmgPer)) / 100);
				if ((self->calcDmg > MAXDMG) && (self->senses > 0.0)) {
					self->calcDmg = MAXDMG;
					self->senses -= 1.0;
				}
				else if ((self->calcDmg >= 100) && (self->senses > 0.0)) {
					self->senses -= (float)0.2;
				}
				if (self->senses < 0.0) {
					self->senses = 0.0;
				}
				if (self->calcDmg <= 0) {
					self->calcDmg = 1;
				}
				Data_SetDmgPer(self, self->calcDmg / self->dmgResistance, D_PLUS);
				if (self->critFlg == true) {
					Data_SetDmgPer(self, self->calcDmg / self->dmgResistance, D_PLUS);
					self->critFlg = false;
				}
			}
}

void Data_SetDmgResistance(Data* self, double value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->dmgResistance = value;
				break;

			case D_PLUS:
				self->dmgResistance += value;
				break;

			case D_MINUS:
				self->dmgResistance -= value;
				if (self->dmgResistance < 1.0) {
					self->dmgResistance = 1.0;
				}
				break;
			}
}

void Data_SetDmgPerBef(Data* self, double value) {

			self->dmgPerBef += value;
}

double Data_GetDmgPerInc(Data* self) {

			return self->dmgPerBef;
}

int Data_GetTotalDmg(Data* self) {

			return self->calcDmg;
}

int Data_GetDmg(Data* self) {

			return self->dmg;
}

void Data_SetDmgBoost(Data* self, bool Bool) {

			self->dmgBoost = Bool;
}

bool Data_GetDmgBoost(Data* self) {

			return self->dmgBoost;
}

void Data_SetShield(Data* self, bool Bool) {

			self->shield = Bool;
}

bool Data_GetShield(Data* self) {

			return self->shield;
}

void Data_SetShieldNum(Data* self, int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->shieldNum = value;
				break;
			case D_PLUS:
				self->shieldNum += value;
				break;
			case D_MINUS:
				self->shieldNum -= value;
				break;
			}
			if (self->shieldNum > 10000) {
				self->shieldNum = 10000;
			}
			if (self->shieldNum < 0) {
				self->shieldNum = 0;
			}
}

int Data_GetShieldNum(Data* self) {

			return self->shieldNum;
}

void Data_Decr(Data* self) {

			if (self->boostAt > 0) {
				self->boostAt = 0;
			}
}

void Data_SetAvoidTurn(Data* self, int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->avoid = value;
				break;
			case D_PLUS:
				self->avoid += value;
				break;
			case D_MINUS:
				self->avoid -= value;
			}
			if (self->avoid < 1) {
				self->avoid = 1;
			}
}

int Data_GetAvoid(Data* self) {

			return self->avoid;
}

void Data_ResetAvoidCnt(Data* self) {

			self->avoidCnt = 0;
}

void Data_PlusAvoidCnt(Data* self) {

			if (++self->avoidCnt > self->avoid) {
				self->avoidCnt = self->avoid;
			}
}

double Data_GetAvoidPer(Data* self) {

			double per = 100.0;
			for (int i = 0; i < self->avoid; i++) {
				per /= 2.0;
			}
			for (int i = 0; i < self->avoidCnt; i++) {
				per *= 2.0;
			}
			return per;
}

double Data_GetHealPer(Data* self) {

			double per = 100.0;
			for (int i = 0; i < self->avoid; i++) {
				per /= 2.0;
			}
			for (int i = 0; i < self->avoidCnt; i++) {
				per *= 2.0;
			}
			return per;
}

void Data_SetAvoid(Data* self, int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->avoid = value;
				break;
			case D_PLUS:
				self->avoid += value;
				break;
			case D_MINUS:
				self->avoid -= value;
				break;
			}
}

void Data_SetDmgPer(Data* self, double value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->dmgPer = value;
				break;
			case D_PLUS:
				Data_SetDmgPerBef(self, value);
				self->dmgPer += value;
				break;
			case D_MINUS:
				self->dmgPer -= value;
			}
}

double Data_GetDmgPer(Data* self) {

			return self->dmgPer;
}

void Data_SetCritper(Data* self, int value, int formula) {

			switch (formula) {
			case D_EQUAL:
				self->critPer = value;
				break;
			case D_PLUS:
				self->critPer += value;
				break;
			case D_MINUS:
				self->critPer -= value;
				break;
			}
			if (self->critPer < 100) {
				self->critPer = 100;
			}
}

int Data_GetCritPer(Data* self) {

			return self->critPer;
}

void Data_SetSkill(Data* self, int value) {

			self->skill = value;
}

int Data_GetSkill(Data* self, bool truely) {

			if (!truely && !Data_GetSkillFlg(self)) {
				return 0;
			}
			else {
				return self->skill;
			}
}

float Data_GetSenses(Data* self) {

			return self->senses;
}

void Data_CalcStrength(Data* self) {

			self->strength = (float)self->hp / 100;
			self->strength += self->shieldNum / 100;
			self->strength += (self->at + self->plusAt) / (float)7.5;
			self->strength += self->dmgBoost * 2;
			self->strength += self->shield * 2;
			self->strength += self->revenge * 3;
			self->strength += Skills_GetSkillStrength(&SC, Data_GetIdentify(self), Data_GetSkill(self, false));
}

float Data_GetStrength(Data* self) {

			return self->strength;
}

float Data_CompStrength(Data* self) {

			return Data_GetStrength(self) - Data_GetStrength(self->companion);
}

int Data_ExpectResult(Data* self) {

			if (self->strength > Data_GetStrength(self->companion) + RESULT_FREE) {
				return 2;
			}
			else if (self->strength > Data_GetStrength(self->companion)) {
				return 1;
			}
			else if (self->strength + RESULT_FREE < Data_GetStrength(self->companion)) {
				return 4;
			}
			else if (self->strength < Data_GetStrength(self->companion)) {
				return 3;
			}
			else {
				return 0;
			}
}

void Data_SetRevenge(Data* self, bool Bool) {

			self->revenge = Bool;
}

bool Data_GetRevenge(Data* self) {

			return self->revenge;
}

void Data_PatternPlus(Data* self, int ptn) {

			self->kPattern[ptn]++;
			self->nowPtn = ptn;
}

int Data_GetTotalPattern(Data* self, int ptn) {

			return self->kPattern[ptn];
}

double Data_GetTotalPatternPer(Data* self, int ptn) {

			double sum = 0;
			for (int cnt = 0; cnt < 4; cnt++) {
				sum += self->kPattern[cnt];
			}
			return self->kPattern[ptn] / sum;
}

int Data_GetPatternDmg(Data* self, int ptn) {

			return self->kDmg[ptn];
}

double Data_GetPatternDmgPer(Data* self, int ptn) {

			double sum = 0;
			for (int cnt = 0; cnt < 4; cnt++) {
				sum += self->kDmg[cnt];
			}
			return self->kDmg[ptn] / sum;
}

int Data_GetNowPtn(Data* self) {

			return self->nowPtn;
}

bool Data_GetSkillFlg(Data* self) {

			return self->sklflg;
}

void Data_SetSkillFlg(Data* self, bool flg) {

			self->sklflg = flg;
}

void Data_AdjustStrong(Data* self) {

			bool nsklflg[3] = { false, false, false };
			const float strength = Data_CompStrength(self);
			const char cname[2][16] = { "プレイヤー", "敵" };
			if (strength <= -7) {
				Data_SetRevenge(self, true);
				Data_SetDmgBoost(self, true);
				Data_SetShield(self, true);
				for (int i = 0; i < 3; i++) {
					nsklflg[i] = true;
				}
			}
			else if (strength <= -4) {
				Data_SetDmgBoost(self, true);
				Data_SetShield(self, true);
				nsklflg[0] = true;
				nsklflg[1] = true;
			}
			else if (strength <= -2) {
			switch (randnum(2)) {
				case 0:
					Data_SetDmgBoost(self, true);
					nsklflg[0] = true;
					break;
				case 1:
					Data_SetShield(self, true);
					nsklflg[1] = true;
					break;
				}
			}
			if (nsklflg[0] || nsklflg[1] || nsklflg[2]) {
				fcyellow();
				printf("\n難易度調整");
				fcwhite();
				printf("\n%s\n", cname[Data_GetIdentify(self)]);
				fcyellow();
				if (nsklflg[0]) {
					printf("ダメージブースト[△]有効\n");
				}
				if (nsklflg[1]) {
					printf("シールドブースト[□]有効\n");
				}
				if (nsklflg[2]) {
					printf("リベンジブースト[▽]有効\n");
				}
				printf("\n");
				fcclear();
			}
}

void Data_Weak(Data* self) {

			Data_SetAT(self, 1, D_EQUAL);
			Data_SetDmgBoost(self, false);
			Data_SetShield(self, false);
			Data_SetShieldNum(self, 0, D_EQUAL);
			Data_Decr(self);
			Data_SetPlusAT(self, 0, D_EQUAL);
			Data_SetDmgPer(self, 500.0, D_PLUS);
			Data_SetAvoid(self, 5, D_PLUS);
			Data_ResetAvoidCnt(self);
}

void Data_Boost(Data* self) {

			if (self->dmgBoost == true) {
				if (self->boostAt + BOOSTNUM > MAX_BOOST) {
					self->boostAt = MAX_BOOST;
				}
				else {
					self->boostAt += BOOSTNUM;
				}
			}
}

void Data_Heal(Data* self) {

			Data_SetDmg(self, ((int)((Data_GetAT(self) * Data_GetHealPer(self)) / 100) * -1), D_PLUS);
			Data_SetAvoidTurn(self, 1, D_PLUS);
			Data_ResetAvoidCnt(self);
}

void Data_Shield(Data* self) {

			if (self->shield == true) {
				self->shieldNum += 10;
			}
}

void Data_Atk(Data* self) {

			Data_SetDmg(self->companion, Data_Dmgd(self, (int)(Data_CalcAT(self) * NORMAL_MAGN)), D_PLUS);
}

void Data_SpAtk(Data* self) {

			Data_SetDmg(self->companion, Data_Dmgd(self, (int)(Data_CalcAT(self) * SPECIAL_MAGN)), D_PLUS);
}

void Data_Ref(Data* self) {

			Data_SetDmg(self->companion, Data_Dmgd(self->companion, (int)(Data_GetAT(self->companion) * SPECIAL_MAGN)), D_PLUS);
}

void Data_Crit(Data* self) {

			float fdmg = (float)self->dmg;
			if (fdmg > 0) {
				fdmg *= Data_GetCritPer(self) / (float)100.0;
				Data_SetDmg(self, (int)fdmg, D_EQUAL);
				self->critFlg = true;
			}
}

void Data_Revenge(Data* self) {

			if (self->revenge == true && Data_GetHpPer(self) < 0.3) {
				Data_SetDmgBoost(self, false);
				self->boostAt = 0;
				Data_SetShield(self, false);
				Data_SetDmg(self, -10, D_PLUS);
			}
}

void Data_ResetDmgPerBef(Data* self) {

			self->dmgPerBef = 0;
}
