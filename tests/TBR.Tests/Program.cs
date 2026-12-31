using System.Text.Json;
using TBR;

int failures = 0;
void Check(bool condition, string name)
{
    Console.WriteLine($"{(condition ? "PASS" : "FAIL")}: {name}");
    if (!condition) failures++;
}
void Eq<T>(T expected, T actual, string name) =>
    Check(EqualityComparer<T>.Default.Equals(expected, actual), $"{name} (expected={expected}, actual={actual})");

// MT19937 既知列 (seed 5489)
var mt = new MersenneTwister();
mt.Seed(5489);
Eq(3499211612u, mt.NextUInt32(), "MT19937[0]");
Eq(581869302u, mt.NextUInt32(), "MT19937[1]");
Eq(3890346734u, mt.NextUInt32(), "MT19937[2]");

// randnum: value<=0 は乱数を消費しない
var rng = new GameRandom();
rng.Seed(5489);
Eq(0, rng.Next(0), "randnum(0)");
Eq(0, rng.Next(-5), "randnum(-5)");
Eq((int)(3499211612u % 100), rng.Next(100), "randnum modulo");

// レベル計算: 累計 xp に対するレベル
Eq(1, RankCalculator.LevelFromXp(0), "level xp0");
Eq(1, RankCalculator.LevelFromXp(699), "level xp699");
Eq(2, RankCalculator.LevelFromXp(700), "level xp700");
Eq(3, RankCalculator.LevelFromXp(700 + 1400), "level xp2100");
Eq(15, RankCalculator.LevelFromXp(79452), "level xp79452");

// ランク
Eq(0, RankCalculator.RankIndex(999), "rank 999");
Eq(1, RankCalculator.RankIndex(1000), "rank 1000");
Eq(7, RankCalculator.RankIndex(3000), "rank 3000");
Eq(7, RankCalculator.RankIndex(9999), "rank clamp");
Eq(0.6, RankCalculator.BonusRate(999), "bonus 999");
Eq(3.4, RankCalculator.BonusRate(3000), "bonus 3000");

// アイテム詰め込み往復
var state = new SaveState();
state.ItemCounts[0] = 7;
state.ItemCounts[10] = 3;
state.ItemCounts[17] = 5;
state.PackItems();
long packed = state.ItemPacked;
var state2 = new SaveState { ItemPacked = packed };
state2.UnpackItems();
Eq(7, state2.ItemCounts[0], "item pack [0]");
Eq(3, state2.ItemCounts[10], "item pack [10]");
Eq(5, state2.ItemCounts[17], "item pack [17]");

// セーブ往復（Version 200 / save.json）
string dir = Path.Combine(Path.GetTempPath(), "tbr-tests-" + Guid.NewGuid().ToString("N"));
Directory.CreateDirectory(dir);
try
{
    var io = new ConsoleIo(new StringReader("1\n1\n1\n1\n1\n1\n1\n1\n"), new StringWriter(), useColor: false, useDelay: false);
    var random = new GameRandom();
    random.Seed(42);
    var saves = new SaveRepository(dir, io, random);
    var evaluation = new Evaluation { TotalBattles = 12 };
    var ai = new EnemyAi(random, io) { Evaluation = evaluation, Streak = 3, MaxRate = 1500 };

    var save = new SaveState
    {
        NamePadded = SaveRepository.PadName("たま"),
        Level = 15,
        Xp = 79452,
        StageProgress = 5,
        Points = 79452,
        Stage = 0,
        Skill = 2,
        SkillLevel = 2,
        SkillPoints = 6587,
        UnlockKey = 77232826,
        TotalDamageDealt = 9007199254740993UL,
    };
    save.ItemCounts[1] = 2;
    save.AiDecide[0] = 4;
    save.AiDecide[20] = 99;
    saves.Save(save, ai, evaluation);

    string savePath = Path.Combine(dir, SaveRepository.FileName);
    Check(File.Exists(savePath), "save.json exists");
    Check(!File.Exists(Path.Combine(dir, "LV.tb")), "LV.tb is not created");
    Check(!File.Exists(Path.Combine(dir, "LV2.tb")), "LV2.tb is not created");

    string json = File.ReadAllText(savePath);
    Check(json.Contains("たま"), "save name is readable UTF-8 JSON");
    using JsonDocument document = JsonDocument.Parse(json);
    JsonElement root = document.RootElement;
    Eq(200, root.GetProperty("version").GetInt32(), "save version");
    Eq("たま", root.GetProperty("name").GetString(), "save name");
    Eq(15, root.GetProperty("level").GetInt32(), "save level");
    Eq(2, root.GetProperty("itemCounts")[1].GetInt32(), "save item count");
    Eq(77232826u, root.GetProperty("unlockKey").GetUInt32(), "save unlock key");
    Eq(12, root.GetProperty("totalBattles").GetInt32(), "save total battles");

    // 読み戻し
    var evaluation2 = new Evaluation();
    var ai2 = new EnemyAi(random, io) { Evaluation = evaluation2 };
    SaveState loaded = saves.Load(ai2, evaluation2);
    Eq(15, loaded.Level, "load level");
    Eq(79452, loaded.Xp, "load xp");
    Eq(2, loaded.Skill, "load skill");
    Eq(2, loaded.ItemCounts[1], "load item count");
    Eq("たま", loaded.Name, "load name");
    Eq(12, loaded.TotalBattles, "load total battles");
    Eq(9007199254740993UL, loaded.TotalDamageDealt, "load total damage exactly");
    Eq(4, loaded.AiDecide[0], "load AI decide");
    Eq(0, loaded.AiDecide[20], "AI decide [20] resets on load");
    Eq(3, ai2.Streak, "load AI streak");
    Eq(1500, ai2.MaxRate, "load AI max rate");
    Eq(0x0001000100010001UL, ai2.LogAi[0, 0], "load AI log");

    // 旧バージョンのJSONはリセットされる
    File.WriteAllText(savePath, json.Replace("\"version\": 200", "\"version\": 199"));
    bool oldVersionReset = false;
    try { saves.Load(ai2, evaluation2); }
    catch (GameExitException) { oldVersionReset = true; }
    Check(oldVersionReset, "old version save exits for reset");
    Check(!File.Exists(savePath), "old version save is deleted");

    // 壊れたJSONもリセットされる
    File.WriteAllText(savePath, "{");
    bool corruptReset = false;
    try { saves.Load(ai2, evaluation2); }
    catch (GameExitException) { corruptReset = true; }
    Check(corruptReset, "corrupt JSON exits for reset");
    Check(!File.Exists(savePath), "corrupt JSON is deleted");

    // 旧形式ファイルがあっても読まず、save.jsonを新規作成する
    string legacyPath = Path.Combine(dir, "LV.tb");
    File.WriteAllText(legacyPath, "TheBattle  legacy");
    var newIo = new ConsoleIo(new StringReader("new\n1\n"), new StringWriter(), useColor: false, useDelay: false);
    var newSaves = new SaveRepository(dir, newIo, random);
    var newEvaluation = new Evaluation();
    var newAi = new EnemyAi(random, newIo) { Evaluation = newEvaluation };
    SaveState created = newSaves.Load(newAi, newEvaluation);
    Check(created.IsNew, "legacy save is ignored");
    Eq("new", created.Name, "new save name");
    Check(File.Exists(savePath), "new save.json is created");
    Check(File.Exists(legacyPath), "legacy save file is left untouched");
    Eq(0x0001000100010001UL, newAi.LogAi[0, 0], "new AI log is initialized");
}
finally
{
    Directory.Delete(dir, recursive: true);
}

// ダメージ計算: 回避率・回復率の初期値100%
var combatRandom = new GameRandom();
combatRandom.Seed(1);
var player = new Combatant(0, combatRandom, () => 0);
var enemy = new Combatant(1, combatRandom, () => 0);
player.Companion = enemy;
enemy.Companion = player;
Eq(100.0, player.AvoidPer, "avoid per initial");
Eq(50, player.CalcAt, "calc at initial");
player.AddPlusAt(2);
Eq(60, player.CalcAt, "calc at plus");
enemy.Dmg = 300;
enemy.CalculateDamage();
Eq(200, enemy.CalcDmg, "damage cap 200");
Check(enemy.DmgPer > 100, "dmg per grows");
enemy.ResetDamage();
enemy.ShieldNum = 50;
enemy.Dmg = 80;
enemy.CalculateDamage();
int beforeShield = enemy.CalcDmg;
enemy.ApplyDamage();
Eq(0, enemy.ShieldNum, "shield consumed");
Eq(1000 - (beforeShield - 50), enemy.Hp, "shield absorbs first");

// SG: 最大値設定が相手側の急所倍率を変える旧仕様
var sg = new SgManager(player, enemy);
sg.SetMax(0, 10);
Eq(150, (int)enemy.CritPer, "SG set max affects opponent crit");
sg.SetMax(1, 11);
Eq(155, (int)player.CritPer, "SG enemy max affects player crit");

// AI学習: 初期セルと記録
var aiIo = new ConsoleIo(new StringReader(""), new StringWriter(), useColor: false, useDelay: false);
var aiRandom = new GameRandom();
aiRandom.Seed(7);
var aiEval = new Evaluation();
var aiTest = new EnemyAi(aiRandom, aiIo) { Evaluation = aiEval, Player = player, Enemy = enemy, Sg = sg };
Eq(0x0001000100010001UL, aiTest.LogAi[0, 0], "AI initial cell");
aiTest.Turn = 1;
aiTest.PlayerPrevCommand = 1;
aiTest.EnemyPrevCommand = 0;
aiTest.PlayerSelectedCommand = 2;
aiTest.SaveLearning();
Eq(0x0001000100020001UL, aiTest.LogAi[0, 0], "AI learning increments count");

// AIレート: 勝ちで上がり、境界を1戦で跨がない
aiTest.SetRateClass(BattleResult.Win);
aiTest.CalculateRate();
Check(aiTest.Rate >= 700 && aiTest.Rate <= 3000, "AI rate in range");

Console.WriteLine(failures == 0 ? "ALL TESTS PASSED" : $"{failures} TEST(S) FAILED");
return failures == 0 ? 0 : 1;
