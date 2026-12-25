#pragma once

enum {
	ALLITEMS = 10,
};

enum {
	MYSTERY_BOX_PRICE = 10000,
	SKILL_POWER_UP_PRICE = 100000,
};


typedef struct shopManager {
	int abip;
	struct itemdata {
			char name[ALLITEMS][25];
			unsigned char itemper[ALLITEMS];
			int itemPrice[ALLITEMS];
		}id;
} shopManager;

void shopManager_Init(shopManager* self);
void shopManager_resetItemPer(shopManager* self);
void shopManager_shopFunc(shopManager* self);
extern shopManager shop;
