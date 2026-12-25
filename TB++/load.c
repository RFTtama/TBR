#include "TBinclude.h"

/* セーブデータの読み込みと整合性チェック（mainから切り出し） */
void loadGameData(int* decideData) {
	int a, b;
	int skill = 0;
	unsigned long long AIdata = 0;
	unsigned long long firstCont = 0;
	unsigned long long unlockingdata[2] = { 0, 0 };
	int maxRate = 0;
	int unlocked = 0;
	short int dataerrorcheck = 0;
	clock_t safetime, starttime;
	data_check();
	if (tb_fopen(&LV, "LV.tb", "r") == 0) {
		fseek(LV, 11L, SEEK_SET);
		if (fgets(name, 7, LV) == NULL) {
			name[0] = '\0';
		}
		fscanf(LV, "%d%d%d%ld%lld%d%d%d%d",
			&data1[MLV], &data1[Mxp], &stgProgress, &fpo, &item, &stage, &skill, &ac, &skpt);
		Data_SetSkill(&pla, skill);
		for (a = 0; a < 4; a++) {
			for (b = 0; b < 4; b++) {
				//			fscanf(LV, "%lld", &logAI[a][b]);
				fscanf(LV, "%lld", &AIdata);
				APSN_SetAIdata(&APS, a, b, AIdata);
			}
		}
		fscanf(LV, "%d%d%d%d%d%d%d", &rate, &dislike, &total_b, &wlpattern[0], &wlpattern[1], &s_rate, &dominated);
		for (a = 0; a < TOTAL_SKL; a++) {
			fscanf(LV, "%d%d", &sklXp[a], &sklLv[a]);
		}
		fscanf(LV, "%d%d%lld%lld%d%d%d", &oldver, &unlock_key, &firstCont, &calcDmg, &strea, &maxRate, &unlocked);
		for (a = 0; a < 20; a++) {
			fscanf(LV, "%d", &decideData[a]);
		}
		tb_fclose(&LV);
	}
	else {
		outFileError();
	}
	APSN_SetAIrate(&APS, rate);
	DifferentManager_SetTotal_b(&DM, total_b);
	APSN_SetFirstCont(&APS, firstCont);
	APSN_SetStreak(&APS, strea);
	APSN_SetMaxRate(&APS, maxRate);
	tb_config_setUnlocked(&cfg, unlocked);
	/* version updata */
	if (110 > oldver) {
		printf("\nゲームのバージョンが新しくなりました\n\n");
		printf("データをリセットします\n");
		remove("LV.tb");
		remove("LV2.tb");
		startWait();
		exit(1);
	}
	else if (VERSION < oldver) {
		fcred();
		printf("\a\nセーブデータとゲームデータのバージョンが違います\n");
		printf("互換性が確認できないためゲームの起動を中止します\n");
		tb_strcpy(erstr, sizeof(erstr), "Unavailable game version");
		errorOutput();
		startWait();
		fcclear();
		exit(1);
	}
	if (tb_fopen(&LV, "LV.tb", "r") == 0) {
		if (tb_fopen(&LV2, "LV2.tb", "a+") == 0) {
			fseek(LV, 18L, SEEK_SET);
			starttime = clock();
			safetime = starttime;
			a = 0;
			printf("データの整合性を確認します…\n");
			if (unlock_key == 0) {
				tb_strcpy(erstr, sizeof(erstr), "Unknown cipher key");
				errorOutput();
				dataerrorcheck++;
			}
			while (fscanf(LV, "%lld", &unlockingdata[0]) != EOF) {
				a++;
				//fscanf(LV, "%lld", &unlockingdata[0]);
				fscanf(LV2, "%lld", &unlockingdata[1]);
				unlockingdata[1] = unlockingdata[1] ^ unlock_key;
				safetime = clock();
				if (unlockingdata[0] != unlockingdata[1]) {
					tb_strcpy(erstr, sizeof(erstr), "Mismatch data");
					errorOutput();
					dataerrorcheck++;
				}
				if (safetime - starttime > 2000) {
					tb_strcpy(erstr, sizeof(erstr), "Process timed out");
					errorOutput();
					dataerrorcheck++;
					break;
				}
			}
			if (dataerrorcheck > 0)printf("エラー数:%d\n\n", dataerrorcheck);
			tb_fclose(&LV2);
		}
		else {
			outFileError();
		}
		tb_fclose(&LV);
	}
	else {
		outFileError();
	}
	if (dataerrorcheck > 0) {
		printf("エラーが発生したためデータをリセットします\n");
		remove("LV.tb");
		remove("LV2.tb");
		startWait();
		exit(1);
	}
	tb_fclose(&LV2);
	tb_fclose(&LV);
}
