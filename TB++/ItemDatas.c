#include "ItemClass.h"
#include "TBdefine.h"
#include <string.h>
#include <stdlib.h>

static ItemClass itemStorage[ITEMNUM];
ItemClass* ItemPtr = itemStorage;

void InitItems(void) {
	tb_strcpy((ItemPtr + 0)->name, sizeof((ItemPtr + 0)->name), "奇妙な石");
	tb_strcpy((ItemPtr + 0)->description, sizeof((ItemPtr + 0)->description), "奇妙な力を受けて震えている。 水切りをするには手ごろな形。");
}
