#include "TBinclude.h"

/* セーブデータの保存・チェック */


void dataSave(){
	int errorcheck = 0, a, b;
	unsigned long long lockeddata = 0;
	clock_t safetime, starttime;
	total_b = DifferentManager_GetTotal_b(&DM);
	if (tb_fopen(&LV, "LV.tb", "w") == 0) {
		fprintf(LV, savet1, savepatt1);
		APSN_CalAIrate(&APS);
		for (a = 0; a < 4; a++) {
			for (b = 0; b < 4; b++) {
				fprintf(LV, "%lld ", APSN_AIout(&APS, a, b));
			}
		}
		unsigned long long firstCont = APSN_GetFirstCont(&APS);
		fprintf(LV, savet2, savepatt2);
		tb_fclose(&LV);
	}
	else {
		outFileError();
	}
	if (tb_fopen(&LV, "LV.tb", "r") == 0) {
		fseek(LV, 18L, SEEK_SET);
		starttime = clock();
		safetime = starttime;
		if (tb_fopen(&LV2, "LV2.tb", "w") == 0) {
			fcred();
			if (unlock_key == 0) {
				tb_strcpy(erstr, sizeof(erstr), "Unknown cipher key");
				errorOutput();
				errorcheck++;
			}
			while (fscanf(LV, "%lld", &lockeddata) != EOF) {
				fprintf(LV2, "%lld ", lockeddata ^ unlock_key);
				safetime = clock();
				if (safetime - starttime > 2000) {
					tb_strcpy(erstr, sizeof(erstr), "Process timed out");
					errorOutput();
					errorcheck++;
					break;
				}
			}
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
	fcclear();
	if (errorcheck > 0) {
		printf("エラーが発生したためデータをリセットします\n");
		remove("LV.tb");
		remove("LV2.tb");
		startWait();
		exit(1);
	}
}


void data_check(void)
{
	char data[10] = { 0 };
	char moto[] = { "TheBattle" };
	int len = 0;
	int a;
	printf("セーブデータのチェックをします。\n");
	timer(300);
	if (tb_fopen(&LV, "LV.tb", "a") != 0) {
		outFileError();
	}
	tb_fclose(&LV);
	if (tb_fopen(&LV, "LV.tb", "r") == 0) {
		if (fgets(data, sizeof(data), LV) == NULL) {
			data[0] = '\0';
		}
		tb_fclose(&LV);
		if (!strcmp(data, moto)) {
			printf("セーブデータが見つかりました。\n");
		}
		else {
			printf("\aセーブデータが無い可能性があります。\nセーブデータを初期化します。");
			initFlg = true;
			do {
				printf("キャラクターの名前は何ですか？ 6文字以内で入力してください。(全角3文字)\n");
				tb_gets(name, sizeof(name));
				len = (int)strlen(name);
			} while (len > 6);
			for (len = 0; len < 6; len++) {
				if (name[len] == '\0') {
					for (a = len; a < 6; a++) {
						name[a] = ' ';
					}
					break;
				}
				name[6] = '\0';
			}
			unlock_key = randnum(keysize) + 1;
			oldver = VERSION;
			startWait();
			dataSave();
		}
	}
	else {
		outFileError();
	}
}


void outFileError(void) {
	int erNum = errno;
	tb_strerror(erstr, sizeof(erstr), erNum);
	printf("Error Num: %d\n", erNum);
	errorOutput();
	startWait();
	exit(-1);
}
