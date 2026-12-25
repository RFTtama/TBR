#include "ItemClass.h"
#include "TBdefine.h"
#include "gamedata.h"
#include <string.h>
#include <stdlib.h>

static ItemClass itemStorage[ITEMNUM];
ItemClass* ItemPtr = itemStorage;

void InitItems(void) {
	int i;
	for (i = 0; i < ALLITEMS; i++) {
		tb_strcpy((ItemPtr + i)->name, sizeof((ItemPtr + i)->name), shopItemInitial.name[i]);
		(ItemPtr + i)->price = shopItemInitial.itemPrice[i];
		(ItemPtr + i)->reality = shopItemInitial.itemper[i];
	}
	tb_strcpy((ItemPtr + 0)->description, sizeof((ItemPtr + 0)->description), "奇妙な力を受けて震えている。 水切りをするには手ごろな形。");
}
