using System.Text;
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

// セーブ往復（旧形式）
string dir = Path.Combine(Path.GetTempPath(), "tbr-tests-" + Guid.NewGuid().ToString("N"));
Directory.CreateDirectory(dir);
try
{
    var io = new ConsoleIo(new StringReader("1\n1\n1\n1\n1\n1\n1\n1\n"), new StringWriter(), useColor: false, useDelay: false);
    var random = new GameRandom();
    random.Seed(42);
    var saves = new SaveRepository(dir, io, random);
    var evaluation = new Evaluation();
    var ai = new EnemyAi(random, io) { Evaluation = evaluation };

    var save = new SaveState
    {
        NamePadded = SaveRepository.PadName("tama"),
        Level = 15,
        Xp = 79452,
        StageProgress = 5,
        Points = 79452,
        Stage = 0,
        Skill = 2,
        SkillLevel = 2,
        SkillPoints = 6587,
        UnlockKey = 77232826,
    };
    save.ItemCounts[1] = 2;
    save.PackItems();
    saves.Save(save, ai, evaluation);

    byte[] lv = File.ReadAllBytes(Path.Combine(dir, "LV.tb"));
    Eq("TheBattle", Encoding.ASCII.GetString(lv, 0, 9), "save header");
    Eq("tama  ", Encoding.UTF8.GetString(lv, 11, 6), "save name field");
    string numbersText = Encoding.ASCII.GetString(lv, 18, lv.Length - 18);
    long[] numbers = SaveRepository.ParseNumbers(numbersText);
    Eq(15L, numbers[0], "save level");
    Eq(79452L, numbers[1], "save xp");
    Eq(130L, numbers[38], "save version");
    Eq(77232826L, numbers[39], "save unlock key");

    string mirrorText = File.ReadAllText(Path.Combine(dir, "LV2.tb"), Encoding.ASCII);
    long[] mirror = SaveRepository.ParseNumbers(mirrorText);
    bool mirrorOk = true;
    for (int i = 0; i < 66; i++)
        if ((mirror[i] ^ 77232826L) != numbers[i]) mirrorOk = false;
    Check(mirrorOk, "LV2 xor mirror");
    Eq(0L, mirror[39], "LV2 unlock key position is 0");

    // 読み戻し
    var evaluation2 = new Evaluation();
    var ai2 = new EnemyAi(random, io) { Evaluation = evaluation2 };
    SaveState loaded = saves.Load(ai2, evaluation2);
    Eq(15, loaded.Level, "load level");
    Eq(79452, loaded.Xp, "load xp");
    Eq(2, loaded.Skill, "load skill");
    Eq(2, loaded.ItemCounts[1], "load item count");
    Eq("tama", loaded.Name, "load name");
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
