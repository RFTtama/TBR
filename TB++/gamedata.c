#include "gamedata.h"
#include "ItemClass.h"

const struct itemdata shopItemInitial = {
	.name = { "奇妙な石", "瓶に入った血液", "期限の切れた薬品", "幸せの断片", "復活薬",
		"回復薬", "琥珀のかけら", "救急キット", "お医者さんキット", "魔法のおまじない" },
	.itemper = {
		LEGENDARY, EPIQ, EPIQ, SUPER_REA, SUPER_REA, REA,
		REA, REA, UN_COMMON, UN_COMMON
	},
	.itemPrice = {
		40000, 50000, 36000, 40000, 30000, 25000, 32000, 16000, 16000, 14000
	}
};

const char enemyNameTable[3][11][ENAMES] = {
	"ゾンビ", "狂犬", "ゴースト", "裏切者", "記憶の模倣", "悪夢", "邪神", "邪神Ⅱ", "霞んだ記憶", "確認不能", "闇の猟犬", /*stage 0*/
	"フロート", "ナル", "実験体Ⅰ", "あの世の使者", "アルジオロジー", "ボイド", "フィニート", "エル", "霞んだ記憶", "確認不能", "闇の猟犬", /*stage 1*/
	"偽りの希望", "", "", "", "", "", "", "", "霞んだ記憶", "確認不能", "闇の猟犬", /*stage 2*/
};
