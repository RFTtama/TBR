#include "TBinclude.h"

/* レベル・ランク計算 */



void calLV(int xp, int* lv) {
	*lv = 1;
	while ((xp >= *lv * Nxp)) {
		xp -= *lv * Nxp;
		*lv += 1;
	}
}



void calRankBonus(void) {
	double rankn[RANK_NUM] = { 0.6, 1.0, 1.4, 1.8, 2.2, 2.6, 3.0, 3.4 };
	int oldPoint = totalpo;
	int n = 0;
	for (int i = 1000; i <= 3100; i += 300, n++) {
		if (APSN_GetAIrate(&APS) < i) {
			break;
		}
	}
	fcyellow();
	printf("ランクボーナス *%.1lf", rankn[n]);
	totalpo = (unsigned int)(totalpo * rankn[n]);
	if (oldPoint <= totalpo)printf(" (+%d)\n", totalpo - oldPoint);
	else printf(" (%d)\n", totalpo - oldPoint);
	fcclear();
}



int rank(void)
{
	int n = 0;
	for (int i = 1000; i <= 3100; i += 300, n++) {
		if (APSN_GetAIrate(&APS) < i) {
			break;
		}
	}
	switch (n) {
	case 0:
		break;

	case 1:
		fcgreen();
		break;

	case 2:
		fcwhite();
		break;

	case 3:
		fcyellow();
		break;

	case 4:
		fcwhite();
		break;

	case 5:
		fcblue();
		break;

	case 6:
		fccyan();
		break;

	case 7:
		fcgreen();
		break;

	default:
		fcred();
		break;
	}
	printf("%s\n", rankName[n]);
	fcclear();
	return n;
}



int getRankChange(void) {
	int div, i;
	div = APSN_GetAIrate(&APS) - 1000;
	for (i = 0; i < div; i += 300);
	i -= 300;
	if ((div - i) <= -1 * (div - (i + 300))) {
		return div - i;
	}
	else {
		return div - (i + 300);
	}
}



int getRankDiv(void) {
	int div = 0, n = 0, rate;
	rate = APSN_GetAIrate(&APS);
	for (int i = 1000; i <= 2800; i += 300, n++) {
		if (rate < i) {
			break;
		}
	}
	for (int rateSamp = 999 + (n - 1) * 300; rateSamp < rate; rateSamp += 100) {
		div++;
	}
	return div;
}


int getRank(int value) {
	int n = 0;
	for (int i = 1000; i <= 2800; i += 300, n++) {
		if (value < i) {
			break;
		}
	}
	return n;
}
