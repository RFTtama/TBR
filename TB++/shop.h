#pragma once

#define ALLITEMS 10

#define COMMON 30
#define UN_COMMON 24
#define REA 12
#define SUPER_REA 8
#define EPIQ 5
#define LEGENDARY 1
#define MYSTERY_BOX_PRICE 10000
#define SKILL_POWER_UP_PRICE 100000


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
