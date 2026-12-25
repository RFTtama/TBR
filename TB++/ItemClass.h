#pragma once
enum {
	COMMON = 30,
	UN_COMMON = 24,
	REA = 12,
	SUPER_REA = 8,
	EPIC = 5,
	LEGENDARY = 1,
};

typedef struct ItemClass {
	char name[25];
	char description[255];
	char skillDesc[255];
	int price;
	int reality;
} ItemClass;

void ItemClass_Init(ItemClass* self);

extern ItemClass* ItemPtr;
void InitItems(void);
