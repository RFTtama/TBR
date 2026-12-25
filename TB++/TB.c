/*start of FILEs*/
#include"TBinclude.h"

/*****************/
int main(void)
{
	/* variable */
	int a, b, c;
	short int plaCommand = 10;
	short int eneCommand = 10;
	short int plaCommandBef = 10;
	short int eneCommandBef = 10;
	short int plaSelectedCommand = 10;
	unsigned char plaCruciFlg = 0;//not escape
	char charbox[ENAMES];
	unsigned char enemyVariety = 0;
	unsigned char strongBossTier = 0;
	char shadowBossFlg = 0;
	//unsigned char bond = 0;
	const unsigned char Eparge[] = { 10, 10, 20, 20, 20, 20, 19, 19 };
	unsigned int pen = 0;
	char spsk1 = 0;
	unsigned char deadflag = 0;
	unsigned char Mres[3] = { 1, 0, 1 };
	bool rageflg[2] = { false, false };
	unsigned char nofi = 0;//number of item
	int pain = 0;
	//	unsigned char end = 0;
	bool set_flg = false;
	char wl = 0;
	unsigned long long unlockingdata[2] = { 0, 0 };
	clock_t safetime, starttime;
	short int dataerrorcheck = 0;
	unsigned long long AIdata;
	int skill;
	unsigned long long firstCont = 0;
	int maxRate = 0;
	int AIdecide = 0;
	int unlocked = 0;
	int decideData[DECIDE_NUM];
	int oldLvl;
	int argePer = ARGE;
	/********************/
	/* file pointer */
	/********************/
	init();
	APSN_SetAIdecide(&APS, decideData);
	APSN_InitAIdecide(&APS);
	init_genrand((unsigned int)time(NULL));
	APSN_SetAk(&APS, &plaCommandBef, &eneCommandBef, &plaSelectedCommand);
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
		fcred;
		printf("\a\nセーブデータとゲームデータのバージョンが違います\n");
		printf("互換性が確認できないためゲームの起動を中止します\n");
		tb_strcpy(erstr, sizeof(erstr), "Unavailable game version");
		errorOutput();
		startWait();
		fcclear;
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
	/*処理終了*/
	if (DifferentManager_GetTotal_b(&DM) % 5 == 0 && DifferentManager_GetTotal_b(&DM) > 0) {
		if (--dislike < 0) {
			dislike = 0;
		}
	}
	if (dislike >= 4) {
		remove("LV.tb");
		remove("LV2.tb");
		printf("\a\n複数回に及ぶ不正が確認されたため、ゲームデータをリセットします\n");
		startWait();
		exit(1);
	}
	else if (dislike >= 1) {
		fcyellow;
		printf("\a\nプレイ中にゲームを閉じるのは不正行為とみなされます\n");
		fcclear;
	}
	if (stage == 0) {
		printf("浅域\n");
	}
	else if (stage == 1) {
		printf("中域\n");
	}
	else if (stage == 2) {
		printf("深域\n");
	}
	if (tb_config_getUnlocked(&cfg) == 1) {
		fcyellow;
		printf("Developer mode\n");
		fcclear;
	}
	if (Data_GetSkill(&pla, true) != 0) {
		printf("別のスキルを選択しますか?\n");
		printf("Yes:0 No:else\n");
		connum(&a);
	}
	else {
		a = 0;
	}
	if (a == 0) {
		Data_SetSkill(&pla, 0);
		ac = 0;
		skpt = 0;
		dataSave();
	}
	if (Data_GetSkill(&pla, true) == 0) {
		printf("キャラクターの族性スキルを選択してください。\n\n");
		printf("1:\"竜族 Lv:%d\" 火炎放射を選択した場合効果が発動する。\n", sklLv[0]);
		printf("効果: 相手にダメージを与え、自分の能力が弱体化する。\nこの能力は1回の対戦で1回使え、攻撃を命中させる度に威力が上昇する。\n\n");
		printf("2:\"魔族 Lv:%d\" 特殊攻撃を命中させた際に効果が発動する。\n", sklLv[1]);
		printf("効果: 当たった相手にダメージを与え能力を弱体化させるスキルを発動する。命中率はスキル発動に失敗する度に上昇する。\nこの能力発動時に命中率はリセットされる。\n\n");
		printf("3:\"機械族 Lv:%d\" 連続で攻撃を命中させると効果が発動する。\n", sklLv[2]);
		printf("効果: シールドを獲得する。\nこの値は連続で攻撃を命中させる度に増加する。\n\n");
		a = 0;
		do {
			connum(&skill);
			Data_SetSkill(&pla, skill);
			switch (Data_GetSkill(&pla, true)) {
			case 1:
				printf("\aあなたは\"竜族\"を選択しました。\n");
				ac = sklLv[0];
				skpt = sklXp[0];
				a = 1;
				break;
			case 2:
				printf("\aあなたは\"魔族\"を選択しました。\n");
				ac = sklLv[1];
				skpt = sklXp[1];
				a = 1;
				break;
			case 3:
				printf("\aあなたは\"機械族\"を選択しました。\n");
				ac = sklLv[2];
				skpt = sklXp[2];
				a = 1;
				break;
			}
		} while (!a);
		dataSave();
	}
	itemc(READ);
	printf("\n");

	int strongBossSpawnChance = 0;

	if (stage == 2) {
		randchar(24);
		timer(100);
		enemyVariety = 1;
		strongBossSpawnChance = 20;//5.00%
	}
	else if (stgProgress < 1) {
		printf("*Ⅰ*\n");
		enemyVariety = 2;
		strongBossSpawnChance = 100;//1.00%
	}
	else if (stgProgress < 2) {
		printf("*Ⅱ*\n");
		enemyVariety = 3;
		strongBossSpawnChance = 90;//1.11%
	}
	else if (stgProgress < 3) {
		printf("*Ⅲ*\n");
		enemyVariety = 4;
		strongBossSpawnChance = 80;//1.25%
	}
	else if (stgProgress < 4) {
		printf("*Ⅳ*\n");
		enemyVariety = 5;
		strongBossSpawnChance = 70;//1.43%
	}
	else if (stgProgress < 5) {
		printf("*Ⅴ*\n");
		enemyVariety = 6;
		strongBossSpawnChance = 60;//1.67%
	}
	else if (stgProgress < 6) {
		printf("**Ⅵ**\n");
		enemyVariety = 7;
		strongBossSpawnChance = 50;//2.00%
	}
	else {
		printf("***FINAL***\n");
		enemyVariety = 8;
		strongBossSpawnChance = 40;//2.50%
	}
	calLV(data1[Mxp], &data1[MLV]);
	oldLvl = data1[MLV];
	printf("\nレベル:%d\n\n", data1[MLV]);
	timer(300);
	Data_SetShieldNum(&ene, 0, D_EQUAL);
	do{
		a = menu();
		switch (a) {
		case 1:
			break;

		case 2:
			shopManager_shopFunc(&shop);
			if (tb_fopen(&LV, "LV.tb", "r") == 0) {
				fseek(LV, 17L, SEEK_SET);
				fscanf(LV, "%d%d%d%d%lld%d%d%d%d",
					&data1[MLV], &data1[Mxp], &stgProgress, &fpo, &item, &stage, &skill, &ac, &skpt);
				tb_fclose(&LV);
			}
			else {
				outFileError();
			}
			Data_SetSkill(&pla, skill);
			break;

		case 3:
			if (tb_config_getUnlocked(&cfg) == 1) {
				fcyellow;
				printf("警告:開発者モードです");
			}
			printf("\n------------------------\n");
			printf("バージョン: %d\n", VERSION);
			printf("キャラネーム: %s\n", name);
			printf("レベル: %d\n", data1[MLV]);
			printf("ステージ: %d\n", stage + 1);
			printf("進行度: %d\n", stgProgress);
			printf("ポイント: %d\n", fpo);
			printf("ランク: ");
			rank();
			if (tb_config_getUnlocked(&cfg) == 1)fcyellow;
			printf("区分け: %d\n", getRankDiv());
			printf("確定ランク: %s\n", rankName[APSN_GetMaxAIdecideRank(&APS)]);
			printf("区分け: %d\n", APSN_GetMaxAIdecideRankDiv(&APS));
			printf("スキル: %d\n", Data_GetSkill(&pla, true));
			printf("スキルレベル: %d\n", (ac + 1));
			printf("スキルポイント: %.0f%%\n", (skpt / (float)MAX_SKPT * 100.0));
			printf("アイテムデータ: %llx\n", item);
			printf("合計プレイ回数: %d\n", total_b);
			printf("平均支配率: %.2lf%%\n", (double)dominated / total_b / 10.0);
			printf("最高評価取得数: %d\n", s_rate);
			printf("勝利数: %d\n", wlpattern[0]);
			printf("勝率: %.2lf%%\n", (double)wlpattern[0] / total_b * 100.0);
			printf("与えたダメージ: %lld\n", calcDmg);
			printf("平均ダメージ: %.2lf\n", (double)calcDmg / total_b);
			printf("ストリーク: %d\n", APSN_GetStreak(&APS));
			printf("切断数: %d\n", dislike);
			printf("------------------------\n\n");
			fcclear;
			break;

		case 4:
			tb_config_TB_cmd_mode(&cfg);
			break;

		default:
			break;
		}
	} while (a == 3);
	Data_SetHP(&pla, 1000, D_EQUAL);
	Data_SetAT(&pla, 50 + (data1[MLV] - 1), D_EQUAL);
	if (item > 0) {
		printf("アイテムを使用しますか? Yes=0\n");
		connum(&a);
		if (a == 0) {
			printf("どのアイテムを使用しますか?\n");
			for (a = 0; a < 11; a++) {
				if (itemn[a] > 0) {
					printf("%d:%s 個数:%x\n", a, flavor[a], itemn[a]);
				}
			}
			a = 0;
			connum(&a);
			printf("\n");
			timer(100);
			switch (a) {
			case 0:
				if (itemn[0] >= 1) {
					data1[Mreborn] = 2;
					itemn[0]--;
					nofi = 1;
					printf("ダメージ倍率10%%減少&2回復活可能!!\n");
				}
				break;
			case 1:
				if (itemn[1] - 1 >= 0) {
					itemn[1]--;
					nofi = 2;
					printf("取得経験値及びポイント100%%増加!!\n");
				}
				break;
			case 2:
				if (itemn[2] - 1 >= 0) {
					itemn[2]--;
					nofi = 3;
					printf("回復率20%%増加!!\n");
				}
				break;
			case 3:
				if (itemn[3] - 1 >= 0) {
					strongBossSpawnChance = 3;
					itemn[3]--;
					nofi = 4;
					printf("霞んだ記憶出現確率上昇!!\n");
				}
				break;
			case 4:
				if (itemn[4] - 1 >= 0) {
					data1[Mreborn] = 2;
					itemn[4]--;
					nofi = 5;
					printf("体力が0以下になったときに2回復活!!\n");
				}
				break;
			case 5:
				if (itemn[5] - 1 >= 0) {
					itemn[5]--;
					nofi = 6;
					printf("HPが50%%減少した際に10%%回復!!\n");
				}
				break;
			case 6:
				if (itemn[6] - 1 >= 0) {
					itemn[6]--;
					nofi = 7;
					printf("急所攻撃に必要なSGが1減った!!\n");
				}
				break;
			case 7:
				if (itemn[7] - 1 >= 0) {
					itemn[7]--;
					nofi = 8;
					printf("HPが20%%以下の時最大HP固定!!\n");
				}
				break;
			case 8:
				if (itemn[8] - 1 >= 0) {
					itemn[8]--;
					nofi = 9;
					printf("HPが10%%増加!!\n");
				}
				break;
			case 9:
				if (itemn[9] - 1 >= 0) {
					printf("天に向かって祈りを捧げた…\n");
					timer(700);
					if (randnum(2) == 0) {
						data1[Mreborn] = data1[Mreborn] + 1;
						printf("願いがかなったような気がした…\n");
					}
					else {
						printf("願いは何者かによってかき消された…\n");
						shadowBossFlg = 1;
						nofi = 10;
					}
					timer(500);
				}
				itemn[9]--;
				break;
			case 10:
				if (itemn[10] - 1 >= 0) {
					itemn[10]--;
					nofi = 11;
					APSN_SetAIoutputFlg(&APS, true);
					printf("相手の行動が読めそうだ!!\n");
				}
			default:
				break;
			}
		}
	}
	itemc(WRITE);
	dataSave();
	unsigned char eneNameTag = stage;
	printf("\n");
	switch (Data_GetSkill(&pla, true)) {
	case 1:
		spsk1 = 1;
		fccyan;
		printf("\"竜族\"");
		fcwhite;
		printf(" 火炎放射を選択した場合効果が発動する。\n");
		printf("相手に");
		fcgreen;
		printf("\"%s\"", sk1flaze[ac]);
		fcwhite;
		printf("ダメージを与え、自分の能力が弱体化する。\nこの能力は1回の対戦で1回使え、攻撃を命中させる度に威力が上昇する。\n");
//		SG[0][0] = 10;
		SGManage_SetMaxSG(&SGM, 10, Pla);
		break;
	case 2:
		fccyan;
		printf("\"魔族\"");
		fcwhite;
		printf(" 特殊攻撃を命中させた際に効果が発動する。\n");
		printf("当たった相手に");
		fcgreen;
		printf("\"%s\"", sk1flaze[ac]);
		fcwhite;
		printf("ダメージを与え能力を弱体化するスキルを発動する。命中率はスキル発動に失敗する度に%d%%上昇する。\nこの能力発動時に命中率はリセットされる。\n", MAZOKU_SKILL);
//		SG[0][0] = 10;
		SGManage_SetMaxSG(&SGM, 10, Pla);
		break;
	case 3:
		fccyan;
		printf("\"機械族\"");
		fcwhite;
		printf(" 連続で攻撃を命中させると効果が発動する。\n");
		printf("1ポイントのシールドを獲得する。\nこの値は連続で攻撃を命中させると1ポイントずつ増加し、最大");
		fcgreen;
		printf("\"%d\"", (ac + 1));
		fcwhite;
		printf("増加する。\n");
//		SG[0][0] = 10;
		SGManage_SetMaxSG(&SGM, 10, Pla);
		break;
	default:
		break;
	};
	fcclear;
//	if (nofi == 7)SG[0][0]--;
	if (nofi == 7)SGManage_SetMaxSG(&SGM, SGManage_GetMaxSG(&SGM, Pla) - 1, Pla);
	printf("\n");
	liker();

	data1[MLV] = 1;
	if (data1[Mmode] == 1) {
		Data_SetShield(&pla, false);
		Data_SetShieldNum(&pla, 10000, D_EQUAL);
	}
	calLV(data1[Mxp], &data1[MLV]);
	printf("_/_/_/_/_/_/_/_/_/_/_/_/_/\n");
	if (s_rate < 1) {
		fcclear;
	}
	else if (s_rate < 2) {
		fccyan;
	}
	else if (s_rate < 6) {
		fcblue;
	}
	else if (s_rate < 21) {
		fcgreen;
	}
	else if (s_rate < 51) {
		fcyellow;
	}
	else {
		fcred;
	}
	printf("%s", name);
	fcclear;
	printf("のプロフィール\n");
	printf("HP:%d  AT:%d  LV:%d\n", Data_GetHP(&pla), Data_GetAT(&pla), data1[MLV]);
	printf("_/_/_/_/_/_/_/_/_/_/_/_/_/\n");
	startWait();
	printf("\r");
	t = time(NULL);
	tb_localtime(&tm, &t);
	if ((shadowBossFlg == 1) && (randnum(10) == 0)) {
		printf("\a");
		randchar(24);
		printf("\n");
		Data_SetHP(&ene, 1000, D_EQUAL);
		Data_SetAT(&ene, 1, D_EQUAL);
		Data_SetPlusAT(&ene, 20, D_EQUAL);
		rageHP[1][0] = 1000;
		Data_SetSkill(&ene, 6);
		Data_SetDmgPer(&ene, 0, D_EQUAL);
		Data_SetCritper(&ene, 0, D_EQUAL);
		EnemyManage_SetEI(&EM, 9);
		Data_SetCritper(&pla, 850, D_PLUS);
//		SG[1][0] = 4;
		SGManage_SetMaxSG(&SGM, 5, Ene);
	}
	else if ((randnum(200) == 0) && ((tm.tm_hour >= 21) && (tm.tm_hour <= 4))) {
		randchar(24);
		printf("\a\n");
		Data_SetHP(&ene, 2000, D_EQUAL);
		Data_SetAT(&ene, 60, D_EQUAL);
		Data_SetShield(&ene, true);
		rageHP[1][0] = 2000;
		Data_SetSkill(&ene, 10);
		EnemyManage_SetEI(&EM, 10);
//		SG[1][0] = 4;
		SGManage_SetMaxSG(&SGM, 4, Ene);
	}
	else if (randnum(strongBossSpawnChance) == 0) {//霞んだ記憶
		printf("\a_/_/BOSS_/_/\n");
		Data_SetHP(&ene, 1, D_EQUAL);
		Data_SetAT(&ene, 1, D_EQUAL);
		Data_SetShieldNum(&ene, 10000, D_EQUAL);
		rageHP[1][0] = 2000;
		EnemyManage_SetEI(&EM, 8);
		Data_SetCritper(&ene, 150, D_PLUS);
//		SG[1][0] = 16;
		SGManage_SetMaxSG(&SGM, 16, Ene);
	}
	else {
		for (a = 0, b = 0; a < enemyVariety; a++) {
			b = b + Eparge[a];
		}
		c = randnum(b);
		a = 0;
		b = 0;
		while (1) {
			b = b + Eparge[a];
			if (c < b) {
				enemyVariety = a;
				break;
			}
			a++;
		}
		switch (stage) {
		case 0:
			switch (enemyVariety) {
			case 0://ゾンビ
				Data_SetHP(&ene, 900, D_EQUAL);
				Data_SetAT(&ene, 50, D_EQUAL);
//				SG[1][0] = 11;
				if (stgProgress >= 1)Data_SetSkill(&ene, 3);
				SGManage_SetMaxSG(&SGM, 11, Ene);
				break;

			case 1://狂犬
				Data_SetHP(&ene, 800, D_EQUAL);
				Data_SetAT(&ene, 60, D_EQUAL);
//				SG[1][0] = 13;
				if (stgProgress >= 1)Data_SetSkill(&ene, 3);
				SGManage_SetMaxSG(&SGM, 13, Ene);
				break;

			case 2://ゴースト
				Data_SetHP(&ene, Data_GetHP(&pla), D_EQUAL);
				Data_SetAT(&ene, 50, D_EQUAL);
				Data_SetShieldNum(&ene, 250, D_EQUAL);
				rageHP[1][0] = Data_GetHP(&ene) + Data_GetShieldNum(&ene);
				if (stgProgress >= 2)Data_SetSkill(&ene, 7);
//				SG[1][0] = 12;
				SGManage_SetMaxSG(&SGM, 12, Ene);
				break;

			case 3://裏切者
				Data_SetHP(&ene, 1300, D_EQUAL);
				Data_SetAT(&ene, 50, D_EQUAL);
				if (stgProgress >= 3)Data_SetSkill(&ene, 1);
//				SG[1][0] = 11;
				SGManage_SetMaxSG(&SGM, 11, Ene);
				break;

			case 4://記憶の模倣
				Data_SetHP(&ene, Data_GetHP(&pla), D_EQUAL);
				Data_SetAT(&ene, Data_GetAT(&pla), D_EQUAL);
				Data_SetSkill(&ene, randnum(2) + 1);
//				SG[1][0] = 10;
				SGManage_SetMaxSG(&SGM, 10, Ene);
				break;

			case 5://悪夢
				Data_SetHP(&ene, 1000, D_EQUAL);
				Data_SetAT(&ene, 80, D_EQUAL);
				Data_SetPlusAT(&ene, 2, D_EQUAL);
				if (stgProgress >= 5)Data_SetSkill(&ene, 3);
//				SG[1][0] = 12;
				SGManage_SetMaxSG(&SGM, 12, Ene);
				break;

			case 6://邪神
				printf("\a_/_/Boss_/_/");
				Data_SetHP(&ene, 1400, D_EQUAL);
				Data_SetAT(&ene, 90, D_EQUAL);
//				SG[1][0] = 13;
				SGManage_SetMaxSG(&SGM, 13, Ene);
				break;

			case 7://邪神Ⅱ
				printf("\a_/_/Boss_/_/");
				Data_SetHP(&ene, 1600, D_EQUAL);
				Data_SetAT(&ene, 90, D_EQUAL);
				Data_SetSkill(&ene, 1);
//				SG[1][0] = 15;
				SGManage_SetMaxSG(&SGM, 15, Ene);
				break;
			}
			break;
		case 1:
			switch (enemyVariety) {
			case 0://フロート
				Data_SetHP(&ene, Data_GetHP(&pla) / 2, D_EQUAL);
				Data_SetAT(&ene, Data_GetAT(&pla), D_EQUAL);
				Data_SetSkill(&ene, 5);
				Data_SetShieldNum(&ene, Data_GetHP(&pla) / 2 + Data_GetHP(&pla) % 2, D_EQUAL);
				rageHP[1][0] = Data_GetHP(&ene) * 2;
//				SG[1][0] = 12;
				SGManage_SetMaxSG(&SGM, 12, Ene);
				break;
			case 1://ナル
				Data_SetHP(&ene, 1200, D_EQUAL);
				Data_SetAT(&ene, 70, D_EQUAL);
				Data_SetSkill(&ene, 2);
//				SG[1][0] = 9;
				SGManage_SetMaxSG(&SGM, 9, Ene);
				break;
			case 2://実験体Ⅰ
				Data_SetHP(&ene, 1000, D_EQUAL);
				Data_SetAT(&ene, 90, D_EQUAL);
				Data_SetSkill(&ene, 1);
//				SG[1][0] = 20;
				SGManage_SetMaxSG(&SGM, 20, Ene);
				break;
			case 3://あの世の使者
				Data_SetHP(&ene, 1300, D_EQUAL);
				Data_SetAT(&ene, 80, D_EQUAL);
				Data_SetSkill(&ene, 3);
//				SG[1][0] = 13;
				SGManage_SetMaxSG(&SGM, 13, Ene);
				break;
			case 4://アルジオロジー
				Data_SetHP(&ene, 1600, D_EQUAL);
				Data_SetAT(&ene, 60, D_EQUAL);
				Data_SetSkill(&ene, 8);
//				SG[1][0] = 16;
				SGManage_SetMaxSG(&SGM, 16, Ene);
				break;
			case 5://ボイド
				Data_SetHP(&ene, 1000, D_EQUAL);
				Data_SetAT(&ene, 20, D_EQUAL);
				Data_SetShieldNum(&ene, 1200, D_EQUAL);
				Data_SetSkill(&ene, 4);
//				SG[1][0] = 20;
				SGManage_SetMaxSG(&SGM, 20, Ene);
				break;
			case 6://フィニート
				printf("\a_/_/Boss_/_/");
				Data_SetHP(&ene, 2000, D_EQUAL);
				Data_SetAT(&ene, 100, D_EQUAL);
				Data_SetSkill(&ene, 2);
//				SG[1][0] = 17;
				SGManage_SetMaxSG(&SGM, 17, Ene);
				break;
			case 7://エル
				printf("\a_/_/Boss_/_/");
				Data_SetHP(&ene, 2000, D_EQUAL);
				Data_SetAT(&ene, 10, D_EQUAL);
				Data_SetSkill(&ene, 7);
//				SG[1][0] = 20;
				SGManage_SetMaxSG(&SGM, 20, Ene);
				break;
			}
			break;

		case 3://偽りの希望
			switch (enemyVariety) {
			case 0:
				printf("\a_/_/Boss_/_/");
				Data_SetHP(&ene, 2000, D_EQUAL);
				Data_SetAT(&ene, 80, D_EQUAL);
				Data_SetSkill(&ene, 9);
				data2[Ecnt] = 1;
				data2[Ecnt2] = 1;
//				SG[1][0] = 15;
				SGManage_SetMaxSG(&SGM, 15, Ene);
				break;
			}
			break;
		}
		EnemyManage_SetEI(&EM, enemyVariety);
	}
	EnemyManage_GetEn(&EM, eneNameTag, charbox);
	timer(100);
	Data_SetDmgBoost(&pla, true);
	Data_SetShield(&pla, true);
	Data_SetDmgBoost(&ene, true);
	Data_SetShield(&ene, true);
	Data_CalcStrength(&pla);
	Data_CalcStrength(&ene);
	if (APSN_GetAIrate(&APS) < 1000) {
		Data_SetRevenge(&pla, true);
		Data_SetDmgBoost(&ene, false);
		Data_SetShield(&ene, false);
		fcyellow;
		printf("\n難易度調整");
		fcwhite;
		printf("\nプレイヤー\n");
		fcyellow;
		printf("圏外ランクのため全ての能力を有効\n\n");
		fcclear;

	}
	printf("\n_/_/_/_/_/_/_/_/_/_/_/_/_/\n");
	printf("敵データ\nName:%s HP:%d  AT:%d\n", charbox, Data_GetHP(&ene), Data_GetAT(&ene));
	printf("スキル:%s\n", eskname[Data_GetSkill(&ene, false)]);
	printf("_/_/_/_/_/_/_/_/_/_/_/_/_/\n\n");
	fccyan;
	printf("\"%s\" ", eskname[Data_GetSkill(&ene, false)]);
	fcwhite;
	printf("%s\n\n", eskchips[Data_GetSkill(&ene, false)]);
	fcclear;
	printf("結果予想: %s\n\n", expect[Data_ExpectResult(&pla)]);
#ifdef RELEASE
	dislike++;
#endif
	dataSave();//途中セーブ
#ifdef RELEASE
	dislike--;
#endif
	timer(400);
	printf("対戦を始めます\n");
	startWait();
	printf("\n");
	for (a = 0; a < 12; a++) {
		addition[a] = 0;
	}
	/*アイテム処理*/
	if (nofi == 1)addition[10] -= 10;
	if (nofi == 3)addition[6] += 20;
	if (nofi == 9)addition[8] += 10;
	if ((stage == 0) && (EnemyManage_GetEi(&EM) == 7)) {
		addition[7] = -50;
	}
	if (EnemyManage_GetEi(&EM) == 9) {
		addition[7] = -100;
	}
		datalimit(0);
		timer(700);
		while (1) {
		if (errno != 0) {
			int erNum = errno;
			tb_strerror(erstr, sizeof(erstr), erNum);
			printf("Error Num: %d\n", erNum);
			errorOutput();
			exit(1);
		}
		/*if (end == 1) {
			fc_lyellow;
		}
		else*/
		SetColor();
		/* 霞んだ記憶処理 */
		if ((EnemyManage_GetEi(&EM) == 8) && (data2[Etier] != strongBossTier)) {
			fcyellow;
			if (data2[Etier] == 1) {//ティア2
				Data_SetHP(&ene, 1000, D_EQUAL);
				Data_SetMaxHP(&ene, Data_GetHP(&ene), D_EQUAL);
				Data_SetAT(&ene, 60, D_EQUAL);
				Data_SetShieldNum(&ene, 1000, D_EQUAL);
				printf("\a霞んだ記憶は徐々に力を付けている…\n");
			}
			else if (data2[Etier] == 2) {//ティア3
				Data_SetShield(&ene, true);
				printf("\a霞んだ記憶にシールド再生能力が付与された\n");
			}
			else if (data2[Etier] == 3) {//ティア4
				Data_SetDmgBoost(&ene, true);
				printf("\a霞んだ記憶にダメージブーストが付与された\n");
			}
			else if (data2[Etier] == 4) {//ティア5
				Data_SetSkillFlg(&pla, false);
				printf("\aスキルが無効化された。\n");
			}
			strongBossTier = data2[Etier];
			SetColor();
		}
		if ((data2[Etier] >= 5) && (EnemyManage_GetEi(&EM) == 8)) {
			data2[Etier] = 5;
			Data_SetHP(&ene, 10, D_PLUS);
			Data_AppHPlimit(&ene);
			if (Data_GetHpPer(&ene) == 1.0) {
				Data_SetPlusAT(&ene, 5, D_EQUAL);
				fcred;
				printf("霞んだ記憶はその身に絶大なパワーを宿している…\n");
				SetColor();
			}
			else {
				Data_SetPlusAT(&ene, 0, D_EQUAL);
			}
		}
		printf("\n");
		//		if (end == 1)printf("<バグ発生>\n");
		printf("ターン:%d\n", TurnMan_GetTurn(&T));
		printf("_/_/_/_/_/%sのステータス HP:%d[%d](%.1lf%%) AT:%d", name, Data_GetHP(&pla), Data_GetShieldNum(&pla), (double)Data_GetHpPer(&pla) * 100.0, Data_GetAT(&pla));
		if (Data_GetPlusAT(&pla) > 0) {
			fcred;
			printf("+%d", Data_GetPlusAT(&pla) * PLUSNUM);
			SetColor();
		}
		if (Data_GetDmgBoost(&pla))printf(" [△]");
		if (Data_GetShield(&pla))printf(" [□]");
		if (Data_GetRevenge(&pla))printf(" [▽]");
		printf(" _/_/_/_/_/");
		printf("\n_/_/_/_/_/%sのステータス HP:%d[%d](%.1lf%%) AT:%d", charbox, Data_GetHP(&ene), Data_GetShieldNum(&ene), (double)Data_GetHpPer(&ene) * 100.0, Data_GetAT(&ene));
		if (Data_GetPlusAT(&ene) > 0) {
			fcred;
			printf("+%d", Data_GetPlusAT(&ene) * PLUSNUM);
			SetColor();
		}
		if (Data_GetDmgBoost(&ene))printf(" [△]");
		if (Data_GetShield(&ene))printf(" [□]");
		if (Data_GetRevenge(&ene))printf(" [▽]");
		if (EnemyManage_GetEi(&EM) == 8) {
			if (data2[Etier] >= 5) {
				printf(" Tier:5");
			}
			else {
				printf(" Tier:%d", data2[Etier] + 1);
			}
		}
		printf(" _/_/_/_/_/\n\n");
		/*if (end == 0)*/printf("\t%sダメージ倍率:\t%.0lf%%(+%.0lf%%)\t敵ダメージ倍率:\t%.0lf%%(+%.0lf%%)\n", name, floor(Data_GetDmgPer(&pla)),floor(Data_GetDmgPerInc(&pla)), floor(Data_GetDmgPer(&ene)), floor(Data_GetDmgPerInc(&ene)));
		printf("\t      急所倍率:\t\t%d%%\t\t敵急所倍率:\t%d%%\n", Data_GetCritPer(&pla), Data_GetCritPer(&ene));
		printf("\t      回復率:\t\t%.0lf%%\t\t回復率:\t\t%.0lf%%\n", floor(Data_GetHealPer(&pla)), floor(Data_GetHealPer(&ene)));
		printf("\t      正気度:\t\t%s\t\t正気度:\t\t%s\n\n", sensesFlavor[(int)(Data_GetSenses(&pla) + TO_INT)], sensesFlavor[(int)(Data_GetSenses(&ene) + TO_INT)]);
		printf("%s:", name);
		Data_ResetDmgPerBef(&pla);
		Data_ResetDmgPerBef(&ene);
		for (a = 1; a <= 10; a++) {
			if (((Data_GetShieldNum(&pla) / (float)Data_GetMaxHP(&pla)) * 10.0 >= 11 - a) && (Data_GetShieldNum(&pla) > 0)) {
				fccyan;
				printf("━━");
				SetColor();
			}
			else if (Data_GetHpPer(&pla) * 10.0 >= a) {
				fcgreen;
				printf("━━");
			}
			else {
				fcclear;
				printf("━━");
			}
		}
		SetColor();
		printf("  %s:", charbox);
		for (a = 1; a <= 10; a++) {
			if (((Data_GetShieldNum(&ene) / (float)Data_GetMaxHP(&ene)) * 10.0 >= 11 - a) && (Data_GetShieldNum(&ene) > 0)) {
				fccyan;
				printf("━━");
				SetColor();
			}
			else if (Data_GetHpPer(&ene) * 10.0 >= a) {
				fcgreen;
				printf("━━");
			}
			else {
				fcclear;
				printf("━━");
			}
		}
		SetColor();
		printf("\n");
		printf("    SG:");
		for (a = 1; a <= 10; a++) {
			if ((SGManage_GerPer(&SGM, Pla) * 100) >= ((double)a * 10)) {
				if (SGManage_GerPer(&SGM, Pla) >= 1.0) {
					fcred
				}
				else {
					fccyan;
				}
				printf("━━");
			}
			else {
				fcclear;
				printf("━━");
			}
		}
		SetColor();
		for (a = 0; a < strlen(charbox); a++) {
			printf(" ");
		}
		printf("SG:");
		for (a = 1; a <= 10; a++) {
			if ((SGManage_GerPer(&SGM, Ene) * 100) >= ((double)a * 10)) {
				if (SGManage_GerPer(&SGM, Ene) >= 1.0) {
					fcred
				}
				else {
					fccyan;
				}
				printf("━━");
			}
			else
			{
				fcclear;
				printf("━━");
			}
		}
		SetColor();
		printf("\n");
		/* 行動選択 */
		if (TurnMan_GetTurn(&T) > 0 && stgProgress > 0) {
//			eneCommand = AIpat(plaCommandBef - 1, eneCommandBef);
			eneCommand = APSN_AIpat(&APS);
		}
		else {
			while (eneCommandBef == eneCommand) {
				eneCommand = randnum(4);
			}
		}
		do {
			printf("行動選択\n通常攻撃");
			if (!SGManage_GetSf(&SGM, Pla)) {
				printf("(%.0lf)", Data_CalcAT(&pla) * NOMAL_MAGN * (Data_GetDmgPer(&ene) / 100.0));
			}
			else {
				fcyellow;
				printf("(%.0lf)", Data_CalcAT(&pla) * NOMAL_MAGN * (Data_GetDmgPer(&ene) / 100.0) * (Data_GetCritPer(&ene) / 100.0));
				SetColor();
			}
			printf(" :1 特殊攻撃");
			if (!SGManage_GetSf(&SGM, Pla)) {
				printf("(%.0lf)", Data_CalcAT(&pla) * SPECL_MAGN * (Data_GetDmgPer(&ene) / 100.0));
			}
			else {
				fcyellow;
				printf("(%.0lf)", Data_CalcAT(&pla) * SPECL_MAGN * (Data_GetDmgPer(&ene) / 100.0) * (Data_GetCritPer(&ene) / 100.0));
				SetColor();
			}
			printf(" : 2 回避行動");
			if (!plaCruciFlg) {
				printf("(%.0lf%%)", Data_GetAvoidPer(&pla));
			}
			else {
				printf("(0%%)");
			}
			printf(" : 3 特殊攻撃壁");
			printf("(%.0lf)", Data_GetAT(&ene) * SPECL_MAGN * (Data_GetDmgPer(&ene) / 100.0));
			printf(" : 4");
			if ((Data_GetSkill(&pla, false) == 1) && (spsk1 > 0)) {
				printf(" 火炎放射:5(+%d)", data1[Mskc]);
			}
			printf("\n");
			connum_int16(&plaCommand);
			if ((plaCommand == 5) && (Data_GetSkill(&pla, false) == 1) && (spsk1 > 0)) {
				break;
			}
		} while ((plaCommand == plaCommandBef) || (plaCommand < 1) || (plaCommand > 4));
		if (plaCommand == 5) {
			printf("%sは火炎放射を使った!!\n", name);
			float dmgcntr = 0.0;
			for (a = 1; a <= data1[Mskc]; a++) {
				dmgcntr = (float)(dmgcntr + (((ac * 0.1) + 0.20) / a) * Data_GetAT(&pla));
			}
			Data_SetDmg(&ene, (int)(dmgcntr), D_EQUAL);
			spsk1 = -1;
			data1[Mskc] = -1;
			plaCommand = 2;
		}
		Data_PatternPlus(&pla, plaCommand - 1);
		Data_PatternPlus(&ene, eneCommand);
		/*
		if (randnum(100) <= (99 - dislike) / 2) {
			printf("プレイヤーと%sは息がぴったりだ!!\n", name);
			c14;
			bond = 1;
		}
		*/
		plaSelectedCommand = plaCommand;
		if (TurnMan_GetTurn(&T) > 0) {
//			SaveAI(plaCommandBef - 1, eneCommandBef);
			APSN_SaveAI(&APS);
		}
		plaCommandBef = plaCommand;
		eneCommandBef = eneCommand;
/*		if (SG[0][1] == SG[0][0]) {
			chardata[0].Fs = true;
		}
		if (SG[1][1] == SG[1][0]) {
			chardata[1].Fs = true;
		}*/
		/******************************************************************************************************************/
		if ((plaCommand == 1) && (eneCommand == 0)) {//通常　通常
			Data_Atk(&ene);
			Data_Atk(&pla);
			sk1cp;
			printf("%sの通常攻撃!! %sの通常攻撃!!\n", name, charbox);
			Data_Decr(&pla);
			Data_Decr(&ene);
			Perform(2);
			c23ptc();
		}
		else if ((plaCommand == 1) && (eneCommand == 1)) {//通常　特殊
			Data_SpAtk(&ene);
			Data_Boost(&pla);
			ent;
			enttier;
			printf("%sの通常攻撃!! しかし%sは距離を取っている…\n%sの特殊攻撃!!\n", name, charbox, charbox);
			Data_Decr(&ene);
			decc23();
		}
		else if ((plaCommand == 1) && (eneCommand == 2)) {//通常　回避
			if (randnum(100) < Data_GetAvoidPer(&ene)) {
				Data_Heal(&ene);
				if (Data_GetDmg(&ene) < 0)Data_SetDmg(&ene, Data_GetDmg(&ene) / 2, D_EQUAL);
				Data_Shield(&ene);
				Data_Boost(&pla);
				printf("%sの通常攻撃!! しかし%sの回避行動によって回避された。\n", name, charbox);
				decc23();
				Perform(20);
			}
			else {
				Data_Atk(&pla);
				sk1cp;
				printf("%sの通常攻撃!! %sは回避に失敗した!!\n", name, charbox);
				Data_Decr(&pla);
				Perform(2);
				Perform(21);
				c23ptc();
			}
		}
		else if ((plaCommand == 1) && (eneCommand == 3)) {//通常　壁
			Data_Atk(&pla);
			sk1cp;
			printf("%sの通常攻撃!! %sは攻撃反射に失敗した!!\n", name, charbox);
			Data_Decr(&pla);
			Perform(2);
			c23ptc();
		}
		/******************************************************************************************************************/
		else if ((plaCommand == 2) && (eneCommand == 0)) {//特殊　通常
			if (spsk1 < 0) {
				printf("%sは%sの灼熱の炎で燃やされている!!\n", charbox, name);
				Data_Weak(&pla);
				Data_Decr(&pla);
				spsk1 = 0;
			}
			else {
				Data_SpAtk(&pla);
				if ((Data_GetSkill(&pla, false) == 2)) {
					sk2();
				}
				Data_Boost(&ene);
				sk1cp;
				printf("%sの特殊攻撃!! %sの攻撃は距離があって届かない!!\n", name, charbox);
				Data_Decr(&pla);
				Perform(2);
				c23ptc();
			}
		}
		else if ((plaCommand == 2) && (eneCommand == 1)) {//特殊　特殊
			if (spsk1 < 0) {
				printf("%sは%sの灼熱の炎で燃やされている!!\n", charbox, name);
				Data_Weak(&pla);
				Data_Decr(&pla);
				spsk1 = 0;
			}
			else {
				Data_SpAtk(&ene);
				Data_SpAtk(&pla);
				if ((Data_GetSkill(&pla, false) == 2)) {
					sk2();
				}
				ent;
				enttier;
				sk1cp;
				printf("%sの特殊攻撃!! %sの特殊攻撃!!\n", name, charbox);
				Data_Decr(&pla);
				Data_Decr(&ene);
				Perform(2);
				c23ptc();
			}
		}
		else if ((plaCommand == 2) && (eneCommand == 2)) {//特殊　回避
			if (spsk1 < 0) {
				printf("%sは%sの灼熱の炎で燃やされている!!\n", charbox, name);
				Data_Weak(&pla);
				Data_Decr(&pla);
				spsk1 = 0;
			}
			else {
				if (randnum(100) < Data_GetAvoidPer(&ene) / 2) {
					Data_Heal(&ene);
					Data_Shield(&ene);
					if (Data_GetDmg(&ene) < 0)Data_SetDmg(&ene, Data_GetDmg(&ene) / 3, D_EQUAL);
					Data_Boost(&pla);
					printf("%sの特殊攻撃!! しかし%sの回避行動によって回避された。\n", name, charbox);
					decc23();
					Perform(20);
				}
				else {
					Data_SpAtk(&pla);
					if ((Data_GetSkill(&pla, false) == 2)) {
						sk2();
					}
					sk1cp;
					printf("%sの特殊攻撃!! %sは回避に失敗した!!\n", name, charbox);
					Data_Decr(&pla);
					Perform(2);
					Perform(21);
					c23ptc();
				}
			}
		}
		else if ((plaCommand == 2) && (eneCommand == 3)) {//特殊　壁
			if (spsk1 < 0) {
				printf("%sは%sの灼熱の炎で燃やされている!!\n", charbox, name);
				Data_Weak(&pla);
				Data_Decr(&pla);
				spsk1 = 0;
			}
			else {
				Data_Ref(&ene);
				if (data1[Mill] != 1)Data_Boost(&pla);
				painin();
				printf("%sの特殊攻撃!! しかし%sの特殊攻撃壁によって反射された。\n", name, charbox);
				decc23();
			}
		}
		/******************************************************************************************************************/
		else if ((plaCommand == 3) && (eneCommand == 0)) {//回避　通常
			if (randnum(100) < (Data_GetAvoidPer(&pla)) && !plaCruciFlg) {
				Data_Shield(&pla);
				Data_Heal(&pla);
				if (Data_GetDmg(&pla) < 0)Data_SetDmg(&pla, Data_GetDmg(&pla) / 2, D_EQUAL);
				Data_Boost(&ene);
				espain();
				printf("%sの通常攻撃!! しかし%sは攻撃を回避した!!\n", charbox, name);
				Perform(3);
				Perform(24);
			}
			else {
				Data_Atk(&ene);
				printf("%sの通常攻撃!! %sは回避に失敗した。\n", charbox, name);
				Data_Decr(&ene);
			}
		}
		else if ((plaCommand == 3) && (eneCommand == 1)) {//回避　特殊
			ent;
			enttier;
			if (randnum(100) < Data_GetAvoidPer(&pla) / 2 && !plaCruciFlg) {
				Data_Shield(&pla);
				Data_Heal(&pla);
				if (Data_GetDmg(&pla) < 0)Data_SetDmg(&pla, Data_GetDmg(&pla) / 3, D_EQUAL);
				Data_Boost(&ene);
				espain();
				printf("%sの特殊攻撃!! %sは回避した!!\n", charbox, name);
				Perform(3);
				Perform(24);
			}
			else {
				Data_SpAtk(&ene);
				printf("%sの特殊攻撃!! %sは回避に失敗してしまった。\n", charbox, name);
				Data_Decr(&ene);
			}
		}
		else if ((plaCommand == 3) && (eneCommand == 2)) {//回避　回避
			Data_Heal(&pla);
			Data_Heal(&ene);
			Data_Shield(&pla);
			Data_Shield(&ene);
			espain();
			printf("%sと%sの回避行動… お互いに睨みあっている。\n", name, charbox);
			Perform(24);
		}
		else if ((plaCommand == 3) && (eneCommand == 3)) {//回避　壁
			Data_Shield(&pla);
			Data_Heal(&pla);
			painin();
			printf("%sの回避行動!! %sは特殊反射の構えに入っている。\n", name, charbox);
			Perform(24);
		}
		/******************************************************************************************************************/
		else if ((plaCommand == 4) && (eneCommand == 0)) {//壁　通常
			Data_Atk(&ene);
			printf("%sは特殊反射の構えに入っている… %sの通常攻撃!!\n", name, charbox);
			Data_Decr(&ene);
		}
		else if ((plaCommand == 4) && (eneCommand == 1)) {//壁　特殊
			Data_Ref(&pla);
			Data_Boost(&ene);
			printf("%sの特殊攻撃!! しかし%sの特殊反射壁によって反射した!!\n", charbox, name);
			Perform(4);
		}
		else if ((plaCommand == 4) && (eneCommand == 2)) {//壁　回避
			Data_Heal(&ene);
			Data_Shield(&ene);
			printf("%sは特殊反射の構えに入っている… %sは回避運動をしている…\n", name, charbox);
		}
		else if ((plaCommand == 4) && (eneCommand == 3)) {//壁　壁
			painin();
			printf("お互いに睨みあっている\n");
		}
		/******************************************************************************************************************/
		if ((TurnMan_TurnRemains(&T)) <= 5 && (TurnMan_TurnRemains(&T) >= 0)) {
			printf("\n\aセットまであと%dターン\n\n", TurnMan_TurnRemains(&T));
		}
		if (TurnMan_TurnRemains(&T) == 0) {
			printf("\nセット!!\n");
			set_flg = true;
		}
		if ((plaCommandBef == 1) || (plaCommandBef == 2))pen++; else pen = 0;
		if (pen > 4) { 
			Perform(25);
		}
		//		if ((TurnMan_GetTurn(&T) <= 0) && (end == 1))end = 0, dmg[0] = 100000000, dmg[1] = 100000000, totalpo = totalpo + 3000, chardata[0].Dmgper = 1000, chardata[1].Dmgper = 1000, turn = 75;
		/*敵スキル処理*/
		switch (Data_GetSkill(&ene, false)) {
		case 0:
			break;
		case 1:
			if (Data_GetDmg(&ene) > 0) {
				Data_SetPlusAT(&ene, 1, D_PLUS);
				if (Data_GetPlusAT(&ene) > 10) {
					Data_SetPlusAT(&ene, 10, D_EQUAL);
				}
				Data_SetDmgPer(&ene, 2, D_PLUS);
			}
			break;
		case 2:
			timer(1);
			if ((Data_GetDmg(&pla) > 0) && ((eneCommandBef == 0) || (eneCommandBef == 1))) {
				if (randnum(2) == 0 || data2[Ecnt] == 0) {
					data2[Ecnt]++;
					printf("%sは力をためている…\n", charbox);
				}
				else {
					for (a = 0, b = Data_GetAT(&ene); a < data2[Ecnt]; a++) {
						b = (int)(b * 1.5);
					}
					data2[Ecnt] = 0;
					Data_SetDmg(&pla, Data_Dmgd(&ene, b), D_PLUS);
					printf("%sは力を開放した。\n", charbox);

				}
			}
			break;
		case 3:
			break;
		case 4:
			timer(1);
			if (Data_GetDmg(&pla) > 0) {
				if (randnum(100) <= data2[Ecnt]) {
					Mres[0] = 0;
					Data_SetDmg(&pla, Data_GetHP(&pla) + Data_GetShieldNum(&pla), D_EQUAL);
					printf("%sのスキルにより%sは即死した。\n", charbox, name);
				}
				else {
					data2[Ecnt]++;
					printf("闇の霧の濃度:%d%%\n", data2[Ecnt]);
				}
			}
			break;
		case 5:
			break;
		case 6:
			Data_SetPlusAT(&ene, 1, D_PLUS);
			Data_SetCritper(&ene, 2, D_PLUS);
			break;
		case 7:
			if (Data_GetDmg(&ene) > 0) {
				Data_SetDmgPer(&ene, 1, D_MINUS);
			}
			break;
		case 8:
			if ((((eneCommandBef == 0) || (eneCommandBef == 1)) && (Data_GetDmg(&pla) > 0))) {
				if (randnum(100) <= argePer) {
					if ((data1[Mill] != 0) && (data1[Mill] != 4)) {
						data1[Mill] = 4;
						plaCruciFlg = 1;
						illcnt = 2;
						printf("錯乱症が発症した。\n");
					}
					else if (data1[Mill] != 4) {
						timer(1);
						while ((a = randnum(3)) == (data1[Mill] - 1));
						if (a == 0) {
							illcnt = 3;
							data1[Mill] = 1;
							printf("衰弱症が発症した。\n");
						}
						else if (a == 1) {
							illcnt = 2;
							data1[Mill] = 2;
							printf("吐血症が発症した。\n");
						}
						else if (a == 2) {
							illcnt = 4;
							data1[Mill] = 3;
							printf("壊死症が発症した。\n");
						}
					}
					argePer -= 2;
				}
			}
			if (data1[Mill] == 1) {
				printf("力が衰えてゆく…\n");
				Data_SetAT(&pla, 2, D_MINUS);
				illcnt--;
				if (illcnt <= 0) {
					data1[Mill] = 0;
					illcnt = 0;
					printf("衰弱症が完治した!!\n");
				}
			}
			else if (data1[Mill] == 2) {
				printf("体力が衰えてゆく…\n");
				Data_SetDmg(&pla, (int)(Data_GetHP(&pla) * 0.1), D_PLUS);
				illcnt--;
				if (illcnt <= 0) {
					data1[Mill] = 0;
					illcnt = 0;
					printf("吐血症が完治した!!\n");
				}
			}
			else if (data1[Mill] == 3) {
				printf("思うように体が動かない…\n");
				plaCruciFlg = 1;
				illcnt--;
				if (illcnt <= 0) {
					data1[Mill] = 0;
					illcnt = 0;
					plaCruciFlg = 0;
					printf("壊死症が完治した。\n");
				}
			}
			else if (data1[Mill] == 4) {
				randchar(36);
				printf("\n");
				plaCruciFlg = 1;
				if ((Data_GetDmg(&pla) >= 0) && (Data_GetDmg(&ene) >= 0)) {
					Data_SetDmg(&pla, Data_GetDmg(&pla) + Data_GetDmg(&ene), D_EQUAL);
					Data_SetDmg(&ene, 0, D_EQUAL);
				}
				else if ((Data_GetDmg(&pla) < 0) && (Data_GetDmg(&ene) <= 0)) {
					Data_SetDmg(&ene, Data_GetDmg(&pla) + Data_GetDmg(&ene), D_EQUAL);
					Data_SetDmg(&pla, 0, D_EQUAL);
				}
				else if ((Data_GetDmg(&pla) <= 0) && (Data_GetDmg(&ene) >= 0)) {
					a = Data_GetDmg(&pla);
					Data_SetDmg(&pla, Data_GetDmg(&ene), D_EQUAL);
					Data_SetDmg(&ene, a, D_EQUAL);
				}
				illcnt--;
				if (illcnt <= 0) {
					data1[Mill] = 0;
					illcnt = 0;
					plaCruciFlg = 0;
					printf("錯乱症が完治した。\n");
				}
			}
			break;
		case 9:
			Data_SetShieldNum(&ene, 10, D_PLUS);
			break;
		case 10:
			break;
		case 11:
			if (randnum((int)(Data_GetHpPer(&pla) * 200.0)) == 0 && Data_GetDmg(&pla) > 0) {
				printf("凄まじい衝撃波は%sを吹き飛ばした。\n", name);
				Mres[0] = 0;
				Data_SetDmg(&pla, Data_GetHP(&pla) + Data_GetShieldNum(&pla), D_EQUAL);
			}
			break;
		}
		Data_Revenge(&pla);
		Data_Revenge(&ene);
		/*if (end != 1)*/TurnMan_PlusTurn(&T);//ターン増加
//		if (end == 1)turn--;//ターン減少
		if (Data_GetDmg(&pla) > 0) {
			DifferentManager_SetData(&DM, 2);
		}
		if (Data_GetDmg(&ene) > 0) {
			DifferentManager_SetData(&DM, 1);
		}
		DifferentManager_CalcData(&DM);
		if (Data_GetDmg(&pla) > 0) {
			rageHP[0][1] = rageHP[0][1] + Data_GetDmg(&pla);
		}
		if (Data_GetDmg(&ene) > 0) {
			rageHP[1][1] = rageHP[1][1] + Data_GetDmg(&ene);
		}
		if ((SGManage_GetSf(&SGM, Ene)) && ((eneCommandBef == 0) || (eneCommandBef == 1)) && (Data_GetDmg(&pla) > 0)) {
			fcred;
			printf("\a%sは怯んだ!!\n", name);
			SetColor();
			Data_Crit(&pla);
			SGManage_ClearSF(&SGM, Ene);
		}
		else if ((SGManage_GetSf(&SGM, Ene)) && ((eneCommandBef == 0) || (eneCommandBef == 1))) {
			SGManage_ClearSF(&SGM, Ene);
		}
		if ((SGManage_GetSf(&SGM, Pla)) && ((plaCommandBef == 1) || (plaCommandBef == 2)) && (Data_GetDmg(&ene) > 0)) {
			fcred;
			printf("\a%sは怯んだ!!\n", charbox);
			SetColor();
			Data_Crit(&ene);
			Perform(5);
			pain = 0;
			SGManage_ClearSF(&SGM, Pla);
		}
		else if ((SGManage_GetSf(&SGM, Pla)) && ((plaCommandBef == 1) || (plaCommandBef == 2))) {
			SGManage_ClearSF(&SGM, Pla);
		}
		if ((Data_GetSkill(&ene, false) == 10) && (Data_GetDmg(&ene) > 0))pain = pain + (int)(Data_GetDmg(&ene) * 0.1);
		if (slowpain == 1)Data_SetDmg(&pla, pain, D_PLUS), printf("苦しみが%sを襲う!!\n", name);
		if (slowpain == 2)slowpain = 1;
		if ((Data_GetSkill(&ene, false) == 5) && (Data_GetDmg(&ene) > 50) && (Data_GetShieldNum(&ene) > 0)) {
			printf("敵のスキルによりダメージが吸収された!!\n");
			Data_SetDmg(&ene, 50, D_EQUAL);
			data2[Ecnt]++;
		}
		Data_CalDmg(&pla);
		Data_CalDmg(&ene);
		if (Data_GetTotalDmg(&ene) >= 200) {
			Perform(18);
		}
		else if (Data_GetTotalDmg(&ene) >= 100) {
			Perform(17);
		}
		if (Data_GetTotalDmg(&pla) > 0) {
			printf("%sに", name);
			if (Data_GetTotalDmg(&pla) >= 200) {
				fcred;
			}
			else if (Data_GetTotalDmg(&pla) >= 100) {
				fcyellow;
			}
			printf("%d", Data_GetTotalDmg(&pla));
			SetColor();
			printf("ダメージ!!");
		}
		else if (Data_GetTotalDmg(&pla) < 0) {
			printf("%sは", name);
			fccyan;
			printf("%d", Data_GetTotalDmg(&pla) * -1);
			SetColor();
			printf("回復!!");
		}
		printf("\n");
		if (Data_GetTotalDmg(&ene) > 0) {
			printf("%sに", charbox);
			if (Data_GetTotalDmg(&ene) >= 200) {
				fcred;
			}
			else if (Data_GetTotalDmg(&ene) >= 100) {
				fcyellow;
			}
			printf("%d", Data_GetTotalDmg(&ene));
			SetColor();
			printf("ダメージ!!");
		}
		else if (Data_GetTotalDmg(&ene) < 0) {
			printf("%sは", charbox);
			fccyan;
			printf("%d", Data_GetTotalDmg(&ene) * -1);
			SetColor();
			printf("回復!!");
		}
		printf("\n");
		/*****************************************ダメージ処理************************************************/
		Data_Dmg(&pla);
		Data_Dmg(&ene);
		if (Data_GetDmg(&ene) > 0) {
			calcDmg += Data_GetTotalDmg(&ene);
		}
		Data_ResetDmg(&pla);
		Data_ResetDmg(&ene);
		if (Data_GetHpPer(&pla) == 1.0) { Perform(6); }
		/*********************************************end****************************************************/
		if ((nofi == 6) && ((Data_GetHpPer(&pla)) <= 0.5)) {
			Data_SetHP(&pla, (int)(Data_GetMaxHP(&pla) * 0.1), D_PLUS);
			nofi = 0;
			printf("アイテムの能力でHPを回復!!\n");
		}
		if ((nofi == 8) && ((Data_GetHpPer(&pla)) <= 0.2)) {
			Data_SetMaxHP(&pla, Data_GetHP(&pla), D_EQUAL);
			nofi = 0;
			printf("アイテムの能力で最大HPを固定!!\n");
		}
		if (Data_GetHP(&pla) + Data_GetShieldNum(&pla) < (Data_GetAT(&ene) * Data_GetDmgPer(&pla) / 100)) { Perform(7); }
		if ((rageHP[0][0] <= rageHP[0][1]) && rageflg[0] == false && Data_GetHP(&pla) > 0) {
			Data_SetDmgPer(&ene, 50, D_PLUS);
			Data_SetCritper(&ene, 25, D_PLUS);
			rageflg[0] = true;
			rageflg[1] = true;
			printf("\a%sは激怒した!!\n", name);
			Perform(10);
		}
		if ((rageHP[1][0] <= rageHP[1][1]) && rageflg[1] == false && Data_GetHP(&ene) > 0) {
			Data_SetDmgPer(&pla, 50, D_PLUS);
			Data_SetCritper(&pla, 25, D_PLUS);
			rageflg[0] = true;
			rageflg[1] = true;
			printf("\a%sは激怒した!!\n", charbox);
		}
		if ((Data_GetSkill(&ene, false) == 3) && (Data_GetHP(&ene) <= Data_GetMaxHP(&ene) / 2)) {
			Data_SetAT(&ene, Data_GetAT(&ene) / 2, D_PLUS);
			Data_SetMaxHP(&ene, Data_GetHP(&ene), D_EQUAL);
			printf("%sは分裂した!!\n", charbox);
		}
		datalimit(1);
		if (reborneflg == 1)reborneflg = 0;
		if ((Data_GetHP(&pla) <= 0) && (data1[Mreborn] > 0)) {
			printf("\a%sは復活した!!\n", name);
			Data_SetHP(&pla, 1, D_EQUAL);
			data1[Mreborn] = data1[Mreborn] - 1;
			reborneflg = 1;
		}
		//bond = 0;
		/*		if (((chardata[0].Dmgper + spdp <= 0) || (chardata[1].Dmgper <= 0)) && end != 1) {
					end = 1;
					turn = turn / 4;
					printf("\aバグ発生!!\n");
				}*/
		Data_PlusAvoidCnt(&pla);
		Data_PlusAvoidCnt(&ene);
		SGManage_PlusNowSG(&SGM, 1, Pla);
		SGManage_PlusNowSG(&SGM, 1, Ene);
		timer(450);
		/********************************************************************/
		/********************************************************************/
		if ((Data_GetHP(&pla) <= 0 || Data_GetHP(&ene) <= 0) || set_flg) {
			fcclear;
			if (EnemyManage_GetEi(&EM) == 9) {
				dislike = dislike - 1;
				randchar(1000);
				dataSave();
				exit(1);
			}
			if (Data_GetHP(&pla) <= 0 && Data_GetHP(&ene) > 0) {
				wl = LOSE;
			}
			else if (Data_GetHP(&ene) <= 0 && Data_GetHP(&pla) > 0) {
				wl = WIN;
			}
			else if ((Data_GetHP(&pla) <= 0 && Data_GetHP(&ene) <= 0) || (set_flg)) {
				wl = DRAW;
			}
			APSN_CalcStreak(&APS, wl);
			if (wl > 0) {
				DifferentManager_PlusTotal_b(&DM);
				switch (wl) {
				case LOSE:
					fccyan;
					printf("\nlose\n");
					fcclear;
					if ((rageHP[1][0] - (Data_GetHP(&ene) + Data_GetShieldNum(&ene))) / rageHP[1][0] < 1.0) {
						DifferentManager_SetTena(&DM, (float)(rageHP[1][0] - (Data_GetHP(&ene) + Data_GetShieldNum(&ene))) / rageHP[1][0] * 100);
					}
					else {
						DifferentManager_SetTena(&DM, 100.0);
					}
					break;

				case WIN:
					fcred;
					printf("\nwin\n");
					fcclear;
					Perform(8);
					Perform(16);
					if ((Data_GetSkill(&pla, false) == 1) && (spsk1 == 0)) {
						Perform(15);
					}
					liker();
					DifferentManager_SetTena(&DM, (float)(Data_GetHP(&pla) + Data_GetShieldNum(&pla)) / Data_GetMaxHP(&pla) * 100);
					break;

				case DRAW:
					fcwhite;
					printf("\ndraw\n");
					fcclear;
					liker();
					DifferentManager_SetTena(&DM, 0.0);
					break;
				}
				printf("\a評価:\n");
				printf("\"支配\":");
				for (a = 1; a <= 10; a++) {
					timer(50);
					if (DifferentManager_GetTrueDomi(&DM) < DifferentManager_GetE(&DM, 1)) {
						if (DifferentManager_GetPerc(&DM, 0) * 10.0 >= (float)a) {
							fcgreen;
							printf("━━");
							fcclear;
						}
						else {
							fcclear;
							printf("━━");
						}
					}
					else {
						fcgreen;
						printf("━━");
						fcclear;
					}
				}
				printf("%dpts/%dpts", (int)DifferentManager_GetTrueDomi(&DM), DifferentManager_GetE(&DM, 1));
				printf("\n\"執念\":");
				for (a = 1; a <= 10; a++) {
					timer(50);
					if (DifferentManager_GetPerc(&DM, 1) * 10 >= (float)a) {
						fcgreen;
						printf("━━");
						fcclear;
					}
					else {
						fcclear;
						printf("━━");
					}
				}
				printf("%dpts/%dpts", (int)DifferentManager_GetTena(&DM), DifferentManager_GetE(&DM, 2));
				printf("\n\"演出\":");
				for (a = 1; a <= 10; a++) {
					timer(50);
					if (DifferentManager_GetPerc(&DM, 2) * 10 >= (float)a) {
						fcgreen;
						printf("━━");
						fcclear;
					}
					else {
						fcclear;
						printf("━━");
					}
				}
				printf("%dpts/%dpts\n", DifferentManager_GetPerf(&DM), DifferentManager_GetE(&DM, 3));
				b = 0;
				if (DifferentManager_GetTrueDomi(&DM) >= DifferentManager_GetE(&DM, 1))b++;
				if (DifferentManager_GetTena(&DM) >= DifferentManager_GetE(&DM, 2))b++;
				if (DifferentManager_GetPerf(&DM) >= DifferentManager_GetE(&DM, 3))b++;
				if (b >= 3)s_rate++;
				dominated += (int)DifferentManager_GetDomi(&DM);
				APSN_SetRateClass(&APS, wl);
				/*ポイント計算*/
				totalpo = (unsigned int)((DifferentManager_GetDomi(&DM) + DifferentManager_GetPerf(&DM) * 10) * (1.0 + DifferentManager_GetTena(&DM) / 100));
				/**************/
				if (nofi == 2)totalpo = totalpo * 2, printf("アイテムの効果で取得経験値+100%%\n");
				if ((wl != WIN) && (b >= 3)) {
					if ((((stgProgress > 0) && (EnemyManage_GetEi(&EM) == stgProgress + 1)) || ((stgProgress == 0) && (EnemyManage_GetEi(&EM) <= 1))) && (stgProgress <= 6)) {
						stgProgress++;
						printf("奥に進んだ!!\n");
					}
				}
				//				data.s0 = data.s0 + skpt;
				DifferentManager_SetData0(&DM, DifferentManager_CallData0(&DM) + skpt);
				skpt = (int)DifferentManager_CallData0(&DM);
				if ((skpt > MAX_SKPT) && (ac >= 4)) {
					skpt = MAX_SKPT;
					fcyellow;
					printf("\n\a＊");
					fcclear;
					printf("経験値によってこれ以上スキルレベルは上がりません。\n");
					fccyan;
					printf("\"ショップ\"");
					fcclear;
					printf("の");
					fccyan;
					printf("\"スキル強化\"");
					fcclear;
					printf("を利用してください。\n\n");
				}
				else {
					while (skpt > MAX_SKPT) {
						if (ac >= 4) {
							ac = 4;
							skpt = MAX_SKPT;
							break;
						}
						printf("\aスキルレベルがアップしました。\n\n");
						skpt -= MAX_SKPT;
						ac++;
					}
				}
				switch (wl) {
				case LOSE:
					printf("\a敵の勝利… 敵HP:%d\n", Data_GetHP(&ene));
					wlpattern[1]++;
					break;

				case WIN:
					if ((((stgProgress > 0) && (EnemyManage_GetEi(&EM) == stgProgress + 1)) || ((stgProgress == 0) && (EnemyManage_GetEi(&EM) <= 1))) && (stgProgress <= 6)) {
						stgProgress++;
						printf("奥に進んだ!!\n");
					}
					if (EnemyManage_GetEi(&EM) == 7) {//次ステージへ
						printf("記憶の深層に足を進める…\n");
						nextStage();
						stage++;
					}
					if (EnemyManage_GetEi(&EM) == 8) {
						if (itemn[10] < 7)itemn[10]++;
						printf("喜楽の記憶を手に入れた!!\n");
					}
					printf("\a%sの勝利!! 残りHP:%d\n", name, Data_GetHP(&pla));
					wlpattern[0]++;
					break;

				case DRAW:
					printf("\a引き分け\n");
					break;
				}
				if (stgProgress > 6)stgProgress = 6;
				printf("ランク: ");
				int oldRank = rank();
				printf("区分け: ");
				fcyellow;
				printf("%d\n\n", getRankDiv());
				fcclear;
				calRankBonus();
				data1[Mxp] += totalpo;
				int oldPo = fpo;
				fpo += totalpo;
				printf("現在のポイント:%d +%d\n\n", fpo, fpo - oldPo);
				printf("スキルレベル:%d\n", (ac + 1));
				printf("スキルポイント:%.0f%%\n\n", (skpt / (float)MAX_SKPT * 100.0));
				sklLv[Data_GetSkill(&pla, true) - 1] = ac;
				sklXp[Data_GetSkill(&pla, true) - 1] = skpt;
				a = 0;
				calLV(data1[Mxp], &data1[MLV]);
				printf("現在のLV:%d (+%d)\n\n", data1[MLV], (data1[MLV] - oldLvl));
				printf("\n");
				if (wl == WIN) {
					if (stage == 3) {
						printf("ボスを倒した!!\a\n");
						stgProgress = 0;
					}
				}
				timer(1000);
				printf("データの保存中…\n");
				itemc(WRITE);
				dataSave();
#ifdef OUT_AI_RATE
				printf("\nAIレート:%d\n", APSN_GetAIrate(&APS));
				printf("変動:");
				if (APSN_GetAIDiff(&APS) >= 0) {
					fcgreen;
					printf("+%d\n", APSN_GetAIDiff(&APS));
					fcclear;
				}
				else {
					fcred;
					printf("%d\n", APSN_GetAIDiff(&APS));
					fcclear;
				}
				if (getRankChange() < 0) {
					printf("ランク昇格まで:");
					fcgreen;
					printf("%d\n\n", getRankChange() * -1);
					fcclear;
				}
				else {
					printf("ランク降格まで:");
					fcred;
					printf("%d\n\n", getRankChange());
					fcclear;
				}
#endif
				printf("戦績適用後のランク\n");
				int newRank = rank();
				if (oldRank != newRank) {
					printf("%s", rankText[newRank]);
				}
				printf("区分け: ");
				fcyellow;
				printf("%d\n\n", getRankDiv());
				fcclear;
				timer(2000);
				break;
			}
		}
	}
	startWait();
	exit(1);
}