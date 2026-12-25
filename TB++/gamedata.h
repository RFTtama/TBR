#pragma once
/* ゲームデータ（テーブル）をロジックから分離したもの。
   数値調整はこのファイルのテーブルだけを見ればよい。 */
#include "TBdefine.h"
#include "shop.h"

/* ショップのアイテム初期データ（名前・出現率・価格） */
extern const struct itemdata shopItemInitial;

/* 敵名テーブル [stage][enemy] */
extern const char enemyNameTable[3][11][ENAMES];
