/* 純粋な計算部分の最小テスト。失敗したら非0で終了する。 */
#include <stdio.h>
#include <assert.h>
#include "../TB++/TBinclude.h"

static unsigned long fixedRandom(void) { return 7; }
static long fakeClockValue = 0;
static long fakeClock(void) { return fakeClockValue += 100; }

int main(void) {
	/* 乱数の差し替え */
	tb_set_random_source(fixedRandom);
	assert(randnum(10) == 7);
	assert(randnum(0) == 0);
	assert(randnum(-5) == 0);
	tb_set_random_source(NULL);
	tb_seed_random(12345);
	{
		int first = randnum(1000000);
		tb_seed_random(12345);
		assert(randnum(1000000) == first); /* 同じ種なら同じ列 */
	}

	/* 時間の差し替え: timerが即座に終わる */
	tb_set_clock_source(fakeClock);
	timer(150);
	tb_set_clock_source(NULL);

	/* Data: 初期化と基本計算 */
	{
		Data pla, ene;
		Data_Init(&pla);
		Data_Init(&ene);
		Data_SetComp(&pla, &ene);
		Data_SetComp(&ene, &pla);
		assert(Data_GetHP(&pla) == 1000);
		assert(Data_GetAT(&pla) == 50);
		Data_SetHP(&pla, 100, D_MINUS);
		assert(Data_GetHP(&pla) == 900);
		Data_SetAT(&pla, 0, D_EQUAL);
		assert(Data_GetAT(&pla) == 1); /* 下限1 */
		/* 攻撃で相手にダメージが入る */
		Data_SetAT(&pla, 50, D_EQUAL);
		tb_set_random_source(fixedRandom);
		Data_Atk(&pla);
		assert(Data_GetDmg(&ene) > 0);
		tb_set_random_source(NULL);
	}

	/* TurnMan */
	{
		TurnMan t;
		TurnMan_Init(&t);
		assert(TurnMan_GetTurn(&t) == 0);
		TurnMan_PlusTurn(&t);
		assert(TurnMan_GetTurn(&t) == 1);
		assert(TurnMan_TurnRemains(&t) == TurnMan_GetSetTurn(&t) - 1);
	}

	/* SGManage */
	{
		SGManage sgm;
		SGManage_Init(&sgm);
		Skills_Init(&SC);
		Data_Init(&pla);
		Data_Init(&ene);
		SGManage_SetMaxSG(&sgm, 10, All);
		assert(SGManage_GetMaxSG(&sgm, Pla) == 10);
		SGManage_PlusNowSG(&sgm, 99, Pla);
		assert(SGManage_GetNowSg(&sgm, Pla) == 10); /* 上限で止まる */
		assert(SGManage_GetSf(&sgm, Pla) == true);
		SGManage_ClearSF(&sgm, Pla);
		assert(SGManage_GetNowSg(&sgm, Pla) == -1);
	}

	/* DifferentManager */
	{
		DifferentManager dm;
		DifferentManager_Init(&dm);
		DifferentManager_InitData(&dm);
		DifferentManager_SetData(&dm, 1);
		DifferentManager_CalcData(&dm);
		assert(DifferentManager_CallData(&dm, 1) == 2);
		assert(DifferentManager_GetDomi(&dm) > 0);
	}

	/* アイテムデータ */
	InitItems();
	assert(ItemPtr[0].price == 40000);
	assert(ItemPtr[1].name[0] != '\0');

	printf("all tests passed\n");
	return 0;
}
