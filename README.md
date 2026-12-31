# TBR

ターン制コンソールRPG。敵AIがプレイヤーの行動パターンを学習し、
AIレート・ランク・評価（支配／執念／演出）・報酬・ショップに連動します。

旧C版からC#（.NET 8）へ設計し直したものです。ゲーム動作・表示文言は
維持していますが、Version 200からはセーブデータをJSONファイル
（`save.json`）に保存し、旧形式（`LV.tb` / `LV2.tb`）とは互換性がありません。

## 実行

.NET 8 SDK が必要です。

```sh
dotnet run --project src/TBR/TBR.csproj
```

セーブファイル `save.json` はカレントディレクトリに作成されます。
旧形式の `LV.tb` / `LV2.tb` は読み込まれません。
1回の実行で1戦闘まで進み、結果と報酬を保存して終了します。

## テスト

```sh
dotnet run --project tests/TBR.Tests/TBR.Tests.csproj
```

`save.json` の読み書き・Version 200・壊れたJSONと旧バージョンの
リセット・旧形式を読み込まないこと、MT19937の乱数列、
レベル・ランク計算、ダメージ計算、敵AIの学習・レート計算を検証します。

## 構成

| ファイル | 役割 |
| --- | --- |
| `src/TBR/Game.cs` | ゲーム進行・戦闘・報酬（旧 TB.c） |
| `src/TBR/Combatant.cs` | プレイヤー／敵ステータスとダメージ計算、SG管理 |
| `src/TBR/EnemyAi.cs` | 敵AIの行動学習とAIレート |
| `src/TBR/SaveData.cs` | `save.json` の読み書きと検証 |
| `src/TBR/Shop.cs` | ショップ（不思議な箱・気まぐれショップ・スキル強化） |
| `src/TBR/CommandMode.cs` | コマンドモード（上級者向け） |
| `src/TBR/Evaluation.cs` | 評価（支配・執念・演出）とレベル・ランク計算 |
| `src/TBR/GameText.cs` | アイテム名・敵名・スキル説明などの文言 |
| `src/TBR/MersenneTwister.cs` | MT19937乱数（旧版と同じ列を再現） |
| `src/TBR/ConsoleIo.cs` | コンソール入出力（色・入力・ウェイト） |

## 旧版との差異

動作互換を優先し、旧版の仕様（SG最大値設定が相手側の急所倍率を変える点、
AIレート帯ヒストグラムの21件目が毎回0に戻る点、闇の猟犬の出現時刻条件が
到達不能な点など）はそのまま保持しています。変更したのは次の点です。

- Versionを200にし、セーブデータを `save.json` に変更する（旧形式とは互換なし。
  `LV2.tb` のXOR鏡像による整合性チェックも廃止）
- 入力EOF時に無限ループせず終了する
- AIレート3100以上でランク配列の範囲外になる旧不具合を上限に丸める
- 名前はUTF-8で6バイト以内（旧版はShift_JIS前提の6バイト）
- 到達不能だった `Mmode==1` の分岐、`tb_config.cfg` の未使用設定、
  `Battle.txt` ログは移植していない
