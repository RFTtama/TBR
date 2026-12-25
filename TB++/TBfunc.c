#include "TBinclude.h"

void init(void) {
	int a;
	Skills_Init(&SC);
	Data_Init(&pla);
	Data_Init(&ene);
	TurnMan_Init(&T);
	EnemyManage_Init(&EM);
	SGManage_Init(&SGM);
	DifferentManager_Init(&DM);
	APSN_Init(&APS);
	tb_config_Init(&cfg);
	shopManager_Init(&shop);
	for (a = 0; a < 6; a++) {//init
		data1[a] = 0;
		if (a < 3) {
			data2[a] = 0;
		}
	}
	APSN_ResetAI(&APS);
	for (a = 0; a < 18; a++) {
		itemn[a] = 0;
	}
	for (a = 0; a < TOTAL_SKL; a++) {
		sklXp[a] = 0;
		sklLv[a] = 0;
	}
	dislike = 0;
	/*chardata init*/
	DifferentManager_InitData(&DM);
	DifferentManager_InitE(&DM, G1, G2, G3);
	SGManage_ClearNowSG(&SGM, All);
	Data_SetIdentify(&pla, 0);
	Data_SetIdentify(&ene, 1);
	Data_SetComp(&pla, &ene);
	Data_SetComp(&ene, &pla);
	/*end of chardata init*/
}

void datalimit(int mode) {
	switch (mode) {
	case 0:
		Data_SetMaxHP(&pla, Data_GetHP(&pla) + (Data_GetHP(&pla) * addition[8]) / 100, D_EQUAL);
		Data_SetMaxHP(&ene, Data_GetHP(&ene) + (Data_GetHP(&ene) * addition[9]) / 100, D_EQUAL);
		Data_SetHP(&pla, Data_GetMaxHP(&pla), D_EQUAL);
		Data_SetHP(&ene, Data_GetMaxHP(&ene), D_EQUAL);
		Data_SetAT(&ene, addition[1], D_PLUS);
		Data_SetAvoidTurn(&pla, addition[2], D_PLUS);
		Data_SetAvoidTurn(&ene, addition[3], D_PLUS);
		Data_SetCritper(&pla, addition[4], D_PLUS);
		Data_SetCritper(&ene, addition[5], D_PLUS);
		Data_SetDmgPer(&pla, (float)addition[10], D_PLUS);
		Data_SetDmgPer(&ene, (float)addition[11], D_PLUS);
		if (rageHP[0][0] <= 0) {
			rageHP[0][0] = Data_GetMaxHP(&pla);
		}
		if (rageHP[1][0] <= 0) {
			rageHP[1][0] = Data_GetMaxHP(&ene);
		}
		break;

	case 1:
		Data_AppHPlimit(&pla);
		Data_AppHPlimit(&ene);
		if ((DifferentManager_GetDomi(&DM) >= 1500) && (TurnMan_GetTurn(&T) >= (TurnMan_GetSetTurn(&T) / 4))) {
			Perform(13);
		}
		break;
	}
}

void sk2(void) {
	if (randnum(100) < spsc) {
		printf("\a大地の叫びが敵を切り裂く。\n");
		Data_SetDmg(&ene, (Data_GetAT(&pla) + Data_GetAT(&ene)) * (int)((ac + 1) * 0.05), D_PLUS);
		Data_SetAvoid(&ene, 1, D_PLUS);
		Data_SetDmgResistance(&ene, 5, D_MINUS);
		Perform(19);
		spsc = randnum(51);
	}
	else {
		spsc += MAZOKU_SKILL;
		printf("スキル命中の確率:%d%%\n", spsc - MAZOKU_SKILL);
	}
}

void liker(void) {
}

int dmgd(int hmax, int hp, int AT) {//ダメージ精度演算
	float per;
	per = (float)AT - (float)hp / hmax * AT;
	return AT - randnum((int)per);
}

void itemc(int iflg) {
	int cnt = 0;
	long long itemcnt = item;
	if (iflg == 0) {
		for (cnt = 0; cnt < 18; cnt++) {
			itemn[cnt] = itemcnt & 0x7;
			itemcnt = itemcnt >> 3;
		}
	}
	else {
		item = 0;
		for (cnt = 17; cnt >= 0; cnt--) {
			item = item + itemn[cnt];
			if (cnt != 0) {
				item = item << 3;
			}
		}
	}
}


void startWait(void)
{
	int swc;
	while (1) {
		printf("1を入力してください:");
		connum(&swc);
		if (swc == 1) {
			break;
		}
	}
}

char menu(void)
{
	int yncnt;
	printf("1:対戦\n2:ショップ\n3:データ\n4:コマンド(上級者向け)\n");
	connum(&yncnt);
	return yncnt;
}


void story(char st[256], int delay) {
	int a = 0;
	while (a < 255 && st[a] != '\0') {
		putchar(st[a]);
		a++;
		timer(delay);
	}
}

void SetColor(void) {
	if (reborneflg == 1) {
		fccyan();
	}
	else if (Data_GetHpPer(&pla) < 0.1) {
		fcred();
	}
	else if (Data_GetHpPer(&pla) < 0.25) {
		fcyellow();
	}
	else {
		fcclear();
	}
}

void Perform(int tag) {
	struct Cat {
		char String[CNUM][16];
		int Point[CNUM];
	}Cat = { {
			"", "命中", "回避", "反射", "急所", "耐久", "耐久", "勝利", "", "逆上", "発動",
			"遮断", "支配", "信頼", "終了", "高速", "軽傷", "重傷", "破壊", "妨害", "捕捉", "無効",
			"追撃", "回復", "不純"
		}, {
			0, 4, 3, 5, 6, 2, 2, 20, 0, -30, 5,
			5, 2, 2, 5, 0, 4, 7, 2, 1, 3, 3,
			0, 1, -10
		} };
	switch (tag) {
	case 16:
		if (40 - TurnMan_GetTurn(&T) >= 0) {
			if (40 - TurnMan_GetTurn(&T) >= 10) {
#ifdef SHOW_PERF
				printf("<%s> %dpts\n", Cat.String[tag - 1], 100 - TurnMan_GetTurn(&T));
#endif
				DifferentManager_SetPerf(&DM, 100 - TurnMan_GetTurn(&T));
			}
			else {
#ifdef SHOW_PERF
				printf("<%s> %dpts\n", Cat.String[tag - 1], 100 - TurnMan_GetTurn(&T) * 2);
#endif
				DifferentManager_SetPerf(&DM, 100 - TurnMan_GetTurn(&T) * 2);
			}
		}
		break;

	case 23:
		if (c23pt > 0) {
#ifdef SHOW_PERF
			printf("<%s> %dpts\n", Cat.String[tag - 1], c23pt);
#endif
			DifferentManager_SetPerf(&DM, c23pt);
		}
		break;

	default:
#ifdef SHOW_PERF
		printf("<%s> %dpts\n", Cat.String[tag - 1], Cat.Point[tag - 1]);
#endif
		DifferentManager_SetPerf(&DM, Cat.Point[tag - 1]);
		break;
	}
}


void nextStage(void) {
	fpo = 0;
	item = 0;
	for (int i = 0; i < ITEMNUM; i++) {
		itemn[i] = 0;
	}
	stgProgress = 0;
	for (int i = 0; i < TOTAL_SKL; i++) {
		sklXp[i] = 0;
		sklLv[i] = 0;
	}
	ac = 0;
	skpt = 0;
	data1[MLV] = 0;
	data1[Mxp] = 0;
	stageUpFlg = true;
}

void c23ptc(void) {
	c23pt++;
	if (c23pt > 5) {
		c23pt = 5;
	}
	if ((Data_GetSkill(&pla, false) == 3) && (c23pt > 0)) {
		printf("スキルによりシールドが");
		fccyan();
		printf("%d", 1 + (1 * data1[Mskc]));
		SetColor();
		printf("増加した!!\n");
		Data_SetShieldNum(&pla, 1 + (1 * data1[Mskc]), D_PLUS);
		if (++data1[Mskc] > ac + 1) {
			data1[Mskc] = ac + 1;
		}
	}
	Perform(23);
}

void decc23(void) {
	c23pt = -1;
	if (Data_GetSkill(&pla, false) == 3) {
		data1[Mskc] = 0;
	}
}

void painin(void) {
	if (Data_GetSkill(&ene, false) == 10) {
		slowpain = 2;
		printf("苦しみの呪いをかけられた!!回避行動で解除しよう!!\n");
	}
}

void espain(void) {
	if (slowpain > 0) {
		slowpain = 0;
		printf("苦しみの呪いを解除した!!\n");
	}
}
