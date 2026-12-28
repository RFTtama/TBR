namespace TBR;

/// <summary>
/// ゲーム全体の進行。旧 TB.c main() の移植。
/// 1回の実行で「起動→メニュー→アイテム→1戦闘→報酬→保存→終了」まで進む。
/// </summary>
public sealed class Game
{
    private const int MaxTurn = 80;
    private const int MaxSkillPoints = 8000;

    private static readonly string[] PerformNames =
    {
        "", "命中", "回避", "反射", "急所", "耐久", "耐久", "勝利", "", "逆上", "発動",
        "遮断", "支配", "信頼", "終了", "高速", "軽傷", "重傷", "破壊", "妨害", "捕捉", "無効",
        "追撃", "回復", "不純",
    };
    private static readonly int[] PerformPoints =
        { 0, 4, 3, 5, 6, 2, 2, 20, 0, -30, 5, 5, 2, 2, 5, 0, 4, 7, 2, 1, 3, 3, 0, 1, -10 };
    private static readonly int[] EnemyWeights = { 10, 10, 20, 20, 20, 20, 19, 19 };

    private readonly ConsoleIo _io;
    private readonly GameRandom _random;
    private readonly SaveRepository _saves;
    private readonly Shop _shop;
    private readonly CommandMode _commandMode;
    private readonly Func<int> _hourProvider;

    private SaveState _state = null!;
    private EnemyAi _ai = null!;
    private Evaluation _evaluation = null!;
    private Combatant _player = null!;
    private Combatant _enemy = null!;
    private SgManager _sg = null!;

    private int _turn;
    private int _enemyId;
    private string _enemyName = "";
    private int _skillCounter; // 旧 data1[Mskc]
    private int _illness;      // 旧 data1[Mill]
    private int _illnessCount;
    private int _reborn;
    private int _usedItem;     // 旧 nofi
    private int _fireState;    // 旧 spsk1: 1=使用可, -1=発動中, 0=使用済み
    private int _mazokuChance; // 旧 spsc
    private int _chainPoints = -1;  // 旧 c23pt
    private int _slowPain;
    private int _pain;
    private bool _cruciFlag;
    private bool _rebornFlag;
    private int[] _enemyCounters = new int[3]; // 旧 data2: tier, cnt, cnt2
    private int[,] _rageHp = new int[2, 2];
    private bool[] _rageFlags = new bool[2];
    private int[] _addition = new int[12];

    public Game(ConsoleIo io, GameRandom random, string saveDirectory, Func<int>? hourProvider = null)
    {
        _io = io;
        _random = random;
        _saves = new SaveRepository(saveDirectory, io, random);
        _shop = new Shop(io, random);
        _commandMode = new CommandMode(io);
        _hourProvider = hourProvider ?? (() => DateTime.Now.Hour);
    }

    private void Save() => _saves.Save(_state, _ai, _evaluation);

    public void Run()
    {
        _evaluation = new Evaluation();
        _ai = new EnemyAi(_random, _io) { Evaluation = _evaluation };
        _state = _saves.Load(_ai, _evaluation);
        _player = new Combatant(0, _random, () => _state.SkillLevel) { Skill = _state.Skill };
        _enemy = new Combatant(1, _random, () => _state.SkillLevel);
        _player.Companion = _enemy;
        _enemy.Companion = _player;
        _sg = new SgManager(_player, _enemy);
        _ai.Player = _player;
        _ai.Enemy = _enemy;
        _ai.Sg = _sg;

        if (_evaluation.TotalBattles % 5 == 0 && _evaluation.TotalBattles > 0)
        {
            if (--_state.Dislike < 0) _state.Dislike = 0;
        }
        if (_state.Dislike >= 4)
        {
            _saves.DeleteSaveFiles();
            _io.WriteLine("\a\n複数回に及ぶ不正が確認されたため、ゲームデータをリセットします");
            _io.StartWait();
            throw new GameExitException(1);
        }
        if (_state.Dislike >= 1)
        {
            _io.SetColor(GameColor.Yellow);
            _io.WriteLine("\a\nプレイ中にゲームを閉じるのは不正行為とみなされます");
            _io.SetColor(GameColor.Clear);
        }

        _io.WriteLine(_state.Stage switch { 0 => "浅域", 1 => "中域", 2 => "深域", _ => "" });
        if (_state.Unlocked)
        {
            _io.SetColor(GameColor.Yellow);
            _io.WriteLine("Developer mode");
            _io.SetColor(GameColor.Clear);
        }

        SelectSkill();

        int enemyVariety;
        int bossChance;
        if (_state.Stage == 2)
        {
            RandChar(24);
            _io.Delay(100);
            enemyVariety = 1;
            bossChance = 20;
        }
        else
        {
            (string label, enemyVariety, bossChance) = _state.StageProgress switch
            {
                < 1 => ("*Ⅰ*", 2, 100),
                < 2 => ("*Ⅱ*", 3, 90),
                < 3 => ("*Ⅲ*", 4, 80),
                < 4 => ("*Ⅳ*", 5, 70),
                < 5 => ("*Ⅴ*", 6, 60),
                < 6 => ("**Ⅵ**", 7, 50),
                _ => ("***FINAL***", 8, 40),
            };
            _io.WriteLine(label);
        }

        _state.Level = RankCalculator.LevelFromXp(_state.Xp);
        int oldLevel = _state.Level;
        _io.WriteLine($"\nレベル:{_state.Level}\n");
        _io.Delay(300);

        RunMenu();
        _player.Hp = 1000;
        _player.At = 50 + (_state.Level - 1);
        bool shadowBoss = UseItem(ref bossChance);
        _state.PackItems();
        Save();

        PrintSkillDescription();
        if (_usedItem == 7) _sg.SetMax(0, (short)(_sg.GetMax(0) - 1));
        _io.WriteLine();

        // 旧コードの Mmode==1（プレイヤーシールド10000）は到達不能のため省略
        _state.Level = RankCalculator.LevelFromXp(_state.Xp);
        PrintProfile();

        SetupEnemy(enemyVariety, bossChance, shadowBoss);
        _player.DmgBoost = true;
        _player.Shield = true;
        _enemy.DmgBoost = true;
        _enemy.Shield = true;
        _player.CalculateStrength();
        _enemy.CalculateStrength();
        if (_ai.Rate < 1000)
        {
            _player.Revenge = true;
            _enemy.DmgBoost = false;
            _enemy.Shield = false;
            _io.SetColor(GameColor.Yellow);
            _io.WriteLine("\n難易度調整");
            _io.SetColor(GameColor.White);
            _io.WriteLine("プレイヤー");
            _io.SetColor(GameColor.Yellow);
            _io.WriteLine("圏外ランクのため全ての能力を有効\n");
            _io.SetColor(GameColor.Clear);
        }
        _io.WriteLine("\n_/_/_/_/_/_/_/_/_/_/_/_/_/");
        _io.WriteLine($"敵データ\nName:{_enemyName} HP:{_enemy.Hp}  AT:{_enemy.At}");
        _io.WriteLine($"スキル:{GameText.EnemySkillNames[_enemy.EffectiveSkill]}");
        _io.WriteLine("_/_/_/_/_/_/_/_/_/_/_/_/_/\n");
        _io.SetColor(GameColor.Cyan);
        _io.Write($"\"{GameText.EnemySkillNames[_enemy.EffectiveSkill]}\" ");
        _io.SetColor(GameColor.White);
        _io.WriteLine($"{GameText.EnemySkillDescriptions[_enemy.EffectiveSkill]}\n");
        _io.SetColor(GameColor.Clear);
        _io.WriteLine($"結果予想: {GameText.Expect[_player.ExpectResult()]}\n");
        // 途中セーブ（RELEASE定義時の切断数加算は旧ビルドでも無効）
        Save();
        _io.Delay(400);
        _io.WriteLine("対戦を始めます");
        _io.StartWait();
        _io.WriteLine();

        _addition = new int[12];
        if (_usedItem == 1) _addition[10] -= 10;
        if (_usedItem == 3) _addition[6] += 20; // 旧版でも未適用（回復率に反映されない）
        if (_usedItem == 9) _addition[8] += 10;
        if (_state.Stage == 0 && _enemyId == 7) _addition[7] = -50; // 旧版でも未適用
        if (_enemyId == 9) _addition[7] = -100;                     // 旧版でも未適用
        DataLimitStart();
        _io.Delay(700);

        Battle(oldLevel);
        _io.StartWait();
        throw new GameExitException(1);
    }

    private void SelectSkill()
    {
        int answer = 0;
        if (_player.Skill != 0)
        {
            _io.WriteLine("別のスキルを選択しますか?");
            _io.WriteLine("Yes:0 No:else");
            answer = _io.ReadNumber();
        }
        if (answer == 0)
        {
            _player.Skill = 0;
            _state.Skill = 0;
            _state.SkillLevel = 0;
            _state.SkillPoints = 0;
            Save();
        }
        if (_player.Skill != 0) return;

        _io.WriteLine("キャラクターの族性スキルを選択してください。\n");
        _io.WriteLine($"1:\"竜族 Lv:{_state.SkillLv[0]}\" 火炎放射を選択した場合効果が発動する。");
        _io.WriteLine("効果: 相手にダメージを与え、自分の能力が弱体化する。\nこの能力は1回の対戦で1回使え、攻撃を命中させる度に威力が上昇する。\n");
        _io.WriteLine($"2:\"魔族 Lv:{_state.SkillLv[1]}\" 特殊攻撃を命中させた際に効果が発動する。");
        _io.WriteLine("効果: 当たった相手にダメージを与え能力を弱体化させるスキルを発動する。命中率はスキル発動に失敗する度に上昇する。\nこの能力発動時に命中率はリセットされる。\n");
        _io.WriteLine($"3:\"機械族 Lv:{_state.SkillLv[2]}\" 連続で攻撃を命中させると効果が発動する。");
        _io.WriteLine("効果: シールドを獲得する。\nこの値は連続で攻撃を命中させる度に増加する。\n");
        while (true)
        {
            int skill = _io.ReadNumber();
            if (skill is < 1 or > 3) continue;
            _player.Skill = skill;
            _state.Skill = skill;
            _io.WriteLine($"\aあなたは\"{new[] { "", "竜族", "魔族", "機械族" }[skill]}\"を選択しました。");
            _state.SkillLevel = _state.SkillLv[skill - 1];
            _state.SkillPoints = _state.SkillXp[skill - 1];
            break;
        }
        Save();
        _state.UnpackItems();
        _io.WriteLine();
    }

    private void RunMenu()
    {
        int choice;
        do
        {
            _io.WriteLine("1:対戦\n2:ショップ\n3:データ\n4:コマンド(上級者向け)");
            choice = _io.ReadNumber();
            switch (choice)
            {
                case 2:
                    _shop.Run(_state, Save);
                    _player.Skill = _state.Skill;
                    break;
                case 3:
                    PrintData();
                    break;
                case 4:
                    _commandMode.Run(_state, _ai, _saves);
                    break;
            }
        } while (choice == 3);
    }

    private void PrintData()
    {
        if (_state.Unlocked)
        {
            _io.SetColor(GameColor.Yellow);
            _io.Write("警告:開発者モードです");
        }
        int total = _evaluation.TotalBattles;
        _io.WriteLine("\n------------------------");
        _io.WriteLine($"バージョン: {SaveState.Version}");
        _io.WriteLine($"キャラネーム: {_state.NamePadded}");
        _io.WriteLine($"レベル: {_state.Level}");
        _io.WriteLine($"ステージ: {_state.Stage + 1}");
        _io.WriteLine($"進行度: {_state.StageProgress}");
        _io.WriteLine($"ポイント: {_state.Points}");
        _io.Write("ランク: ");
        PrintRank();
        if (_state.Unlocked) _io.SetColor(GameColor.Yellow);
        _io.WriteLine($"区分け: {RankCalculator.RankDiv(_ai.Rate)}");
        int decideRank = Math.Clamp(_ai.MaxDecideRank, 0, 7);
        _io.WriteLine($"確定ランク: {GameText.RankNames[decideRank]}");
        _io.WriteLine($"区分け: {_ai.MaxDecideRankDiv}");
        _io.WriteLine($"スキル: {_player.Skill}");
        _io.WriteLine($"スキルレベル: {_state.SkillLevel + 1}");
        _io.WriteLine($"スキルポイント: {_state.SkillPoints / (float)MaxSkillPoints * 100.0:F0}%");
        _io.WriteLine($"アイテムデータ: {_state.ItemPacked:x}");
        _io.WriteLine($"合計プレイ回数: {total}");
        _io.WriteLine($"平均支配率: {(total == 0 ? 0 : (double)_state.Dominated / total / 10.0):F2}%");
        _io.WriteLine($"最高評価取得数: {_state.SRate}");
        _io.WriteLine($"勝利数: {_state.WinLose[0]}");
        _io.WriteLine($"勝率: {(total == 0 ? 0 : (double)_state.WinLose[0] / total * 100.0):F2}%");
        _io.WriteLine($"与えたダメージ: {_state.TotalDamageDealt}");
        _io.WriteLine($"平均ダメージ: {(total == 0 ? 0 : (double)_state.TotalDamageDealt / total):F2}");
        _io.WriteLine($"ストリーク: {_ai.Streak}");
        _io.WriteLine($"切断数: {_state.Dislike}");
        _io.WriteLine("------------------------\n");
        _io.SetColor(GameColor.Clear);
    }

    private int PrintRank()
    {
        int n = RankCalculator.RankIndex(_ai.Rate);
        _io.SetColor(n switch
        {
            1 => GameColor.Green,
            2 => GameColor.White,
            3 => GameColor.Yellow,
            4 => GameColor.White,
            5 => GameColor.Blue,
            6 => GameColor.Cyan,
            7 => GameColor.Green,
            _ => GameColor.Clear,
        });
        _io.WriteLine(GameText.RankNames[n]);
        _io.SetColor(GameColor.Clear);
        return n;
    }

    private bool UseItem(ref int bossChance)
    {
        bool shadowBoss = false;
        if (_state.ItemPacked <= 0) return false;
        _io.WriteLine("アイテムを使用しますか? Yes=0");
        if (_io.ReadNumber() != 0) return false;
        _io.WriteLine("どのアイテムを使用しますか?");
        for (int i = 0; i < 11; i++)
        {
            if (_state.ItemCounts[i] > 0)
                _io.WriteLine($"{i}:{GameText.ItemNames[i]} 個数:{_state.ItemCounts[i]:x}");
        }
        int choice = _io.ReadNumber();
        _io.WriteLine();
        _io.Delay(100);
        switch (choice)
        {
            case 0 when _state.ItemCounts[0] >= 1:
                _reborn = 2; _state.ItemCounts[0]--; _usedItem = 1;
                _io.WriteLine("ダメージ倍率10%減少&2回復活可能!!");
                break;
            case 1 when _state.ItemCounts[1] >= 1:
                _state.ItemCounts[1]--; _usedItem = 2;
                _io.WriteLine("取得経験値及びポイント100%増加!!");
                break;
            case 2 when _state.ItemCounts[2] >= 1:
                _state.ItemCounts[2]--; _usedItem = 3;
                _io.WriteLine("回復率20%増加!!");
                break;
            case 3 when _state.ItemCounts[3] >= 1:
                bossChance = 3; _state.ItemCounts[3]--; _usedItem = 4;
                _io.WriteLine("霞んだ記憶出現確率上昇!!");
                break;
            case 4 when _state.ItemCounts[4] >= 1:
                _reborn = 2; _state.ItemCounts[4]--; _usedItem = 5;
                _io.WriteLine("体力が0以下になったときに2回復活!!");
                break;
            case 5 when _state.ItemCounts[5] >= 1:
                _state.ItemCounts[5]--; _usedItem = 6;
                _io.WriteLine("HPが50%減少した際に10%回復!!");
                break;
            case 6 when _state.ItemCounts[6] >= 1:
                _state.ItemCounts[6]--; _usedItem = 7;
                _io.WriteLine("急所攻撃に必要なSGが1減った!!");
                break;
            case 7 when _state.ItemCounts[7] >= 1:
                _state.ItemCounts[7]--; _usedItem = 8;
                _io.WriteLine("HPが20%以下の時最大HP固定!!");
                break;
            case 8 when _state.ItemCounts[8] >= 1:
                _state.ItemCounts[8]--; _usedItem = 9;
                _io.WriteLine("HPが10%増加!!");
                break;
            case 9:
                if (_state.ItemCounts[9] >= 1)
                {
                    _io.WriteLine("天に向かって祈りを捧げた…");
                    _io.Delay(700);
                    if (_random.Next(2) == 0)
                    {
                        _reborn++;
                        _io.WriteLine("願いがかなったような気がした…");
                    }
                    else
                    {
                        _io.WriteLine("願いは何者かによってかき消された…");
                        shadowBoss = true;
                        _usedItem = 10;
                    }
                    _io.Delay(500);
                }
                _state.ItemCounts[9]--; // 旧版は所持0でも減算する
                break;
            case 10 when _state.ItemCounts[10] >= 1:
                _state.ItemCounts[10]--; _usedItem = 11;
                _ai.OutputFlag = true;
                _io.WriteLine("相手の行動が読めそうだ!!");
                break;
        }
        return shadowBoss;
    }

    private void PrintSkillDescription()
    {
        _io.WriteLine();
        int ac = Math.Clamp(_state.SkillLevel, 0, 9);
        switch (_player.Skill)
        {
            case 1:
                _fireState = 1;
                _io.SetColor(GameColor.Cyan); _io.Write("\"竜族\"");
                _io.SetColor(GameColor.White);
                _io.WriteLine(" 火炎放射を選択した場合効果が発動する。");
                _io.Write("相手に");
                _io.SetColor(GameColor.Green); _io.Write($"\"{GameText.FlameStrength[ac]}\"");
                _io.SetColor(GameColor.White);
                _io.WriteLine("ダメージを与え、自分の能力が弱体化する。\nこの能力は1回の対戦で1回使え、攻撃を命中させる度に威力が上昇する。");
                _sg.SetMax(0, 10);
                break;
            case 2:
                _io.SetColor(GameColor.Cyan); _io.Write("\"魔族\"");
                _io.SetColor(GameColor.White);
                _io.WriteLine(" 特殊攻撃を命中させた際に効果が発動する。");
                _io.Write("当たった相手に");
                _io.SetColor(GameColor.Green); _io.Write($"\"{GameText.FlameStrength[ac]}\"");
                _io.SetColor(GameColor.White);
                _io.WriteLine($"ダメージを与え能力を弱体化するスキルを発動する。命中率はスキル発動に失敗する度に20%上昇する。\nこの能力発動時に命中率はリセットされる。");
                _sg.SetMax(0, 10);
                break;
            case 3:
                _io.SetColor(GameColor.Cyan); _io.Write("\"機械族\"");
                _io.SetColor(GameColor.White);
                _io.WriteLine(" 連続で攻撃を命中させると効果が発動する。");
                _io.Write("1ポイントのシールドを獲得する。\nこの値は連続で攻撃を命中させると1ポイントずつ増加し、最大");
                _io.SetColor(GameColor.Green); _io.Write($"\"{_state.SkillLevel + 1}\"");
                _io.SetColor(GameColor.White);
                _io.WriteLine("増加する。");
                _sg.SetMax(0, 10);
                break;
        }
        _io.SetColor(GameColor.Clear);
    }

    private void PrintProfile()
    {
        _io.WriteLine("_/_/_/_/_/_/_/_/_/_/_/_/_/");
        _io.SetColor(_state.SRate switch
        {
            < 1 => GameColor.Clear,
            < 2 => GameColor.Cyan,
            < 6 => GameColor.Blue,
            < 21 => GameColor.Green,
            < 51 => GameColor.Yellow,
            _ => GameColor.Red,
        });
        _io.Write(_state.NamePadded);
        _io.SetColor(GameColor.Clear);
        _io.WriteLine("のプロフィール");
        _io.WriteLine($"HP:{_player.Hp}  AT:{_player.At}  LV:{_state.Level}");
        _io.WriteLine("_/_/_/_/_/_/_/_/_/_/_/_/_/");
        _io.StartWait();
        _io.Write("\r");
    }

    private void RandChar(int count)
    {
        const string chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        for (int i = 0; i < count; i++)
        {
            _io.SetColor((GameColor)_random.Next(8));
            _io.Write(chars[_random.Next(chars.Length)].ToString());
        }
        _io.SetColor(GameColor.Clear);
    }

    private void SetupEnemy(int enemyVariety, int bossChance, bool shadowBoss)
    {
        int hour = _hourProvider();
        if (shadowBoss && _random.Next(10) == 0)
        {
            _io.Write("\a");
            RandChar(24);
            _io.WriteLine();
            _enemy.Hp = 1000;
            _enemy.At = 1;
            _enemy.SetPlusAt(20);
            _rageHp[1, 0] = 1000;
            _enemy.Skill = 6;
            _enemy.SetDmgPer(0);
            _enemy.SetCritPer(0); // 旧版も100未満は100に丸められる
            _enemyId = 9;
            _player.AddCritPer(850);
            _sg.SetMax(1, 5);
        }
        else if (_random.Next(200) == 0 && hour >= 21 && hour <= 4) // 旧版の到達不能条件を保持
        {
            RandChar(24);
            _io.WriteLine("\a");
            _enemy.Hp = 2000;
            _enemy.At = 60;
            _enemy.Shield = true;
            _rageHp[1, 0] = 2000;
            _enemy.Skill = 10;
            _enemyId = 10;
            _sg.SetMax(1, 4);
        }
        else if (_random.Next(bossChance) == 0)
        {
            _io.WriteLine("\a_/_/BOSS_/_/");
            _enemy.Hp = 1;
            _enemy.At = 1;
            _enemy.ShieldNum = 10000;
            _rageHp[1, 0] = 2000;
            _enemyId = 8;
            _enemy.AddCritPer(150);
            _sg.SetMax(1, 16);
        }
        else
        {
            int totalWeight = EnemyWeights.Take(Math.Min(enemyVariety, 8)).Sum();
            int roll = _random.Next(totalWeight);
            int cumulative = 0;
            int id = 0;
            for (int i = 0; i < enemyVariety && i < 8; i++)
            {
                cumulative += EnemyWeights[i];
                if (roll < cumulative) { id = i; break; }
            }
            _enemyId = id;
            SetupNormalEnemy(id);
        }
        _enemyName = GameText.EnemyName(_state.Stage, _enemyId);
        _io.Delay(100);
    }

    private void SetupNormalEnemy(int id)
    {
        int progress = _state.StageProgress;
        void Boss() => _io.Write("\a_/_/Boss_/_/");
        switch (_state.Stage)
        {
            case 0:
                switch (id)
                {
                    case 0: _enemy.Hp = 900; _enemy.At = 50; if (progress >= 1) _enemy.Skill = 3; _sg.SetMax(1, 11); break;
                    case 1: _enemy.Hp = 800; _enemy.At = 60; if (progress >= 1) _enemy.Skill = 3; _sg.SetMax(1, 13); break;
                    case 2:
                        _enemy.Hp = _player.Hp; _enemy.At = 50; _enemy.ShieldNum = 250;
                        _rageHp[1, 0] = _enemy.Hp + _enemy.ShieldNum;
                        if (progress >= 2) _enemy.Skill = 7;
                        _sg.SetMax(1, 12); break;
                    case 3: _enemy.Hp = 1300; _enemy.At = 50; if (progress >= 3) _enemy.Skill = 1; _sg.SetMax(1, 11); break;
                    case 4:
                        _enemy.Hp = _player.Hp; _enemy.At = _player.At;
                        _enemy.Skill = _random.Next(2) + 1; _sg.SetMax(1, 10); break;
                    case 5:
                        _enemy.Hp = 1000; _enemy.At = 80; _enemy.SetPlusAt(2);
                        if (progress >= 5) _enemy.Skill = 3;
                        _sg.SetMax(1, 12); break;
                    case 6: Boss(); _enemy.Hp = 1400; _enemy.At = 90; _sg.SetMax(1, 13); break;
                    case 7: Boss(); _enemy.Hp = 1600; _enemy.At = 90; _enemy.Skill = 1; _sg.SetMax(1, 15); break;
                }
                break;
            case 1:
                switch (id)
                {
                    case 0:
                        _enemy.Hp = _player.Hp / 2; _enemy.At = _player.At; _enemy.Skill = 5;
                        _enemy.ShieldNum = _player.Hp / 2 + _player.Hp % 2;
                        _rageHp[1, 0] = _enemy.Hp * 2; _sg.SetMax(1, 12); break;
                    case 1: _enemy.Hp = 1200; _enemy.At = 70; _enemy.Skill = 2; _sg.SetMax(1, 9); break;
                    case 2: _enemy.Hp = 1000; _enemy.At = 90; _enemy.Skill = 1; _sg.SetMax(1, 20); break;
                    case 3: _enemy.Hp = 1300; _enemy.At = 80; _enemy.Skill = 3; _sg.SetMax(1, 13); break;
                    case 4: _enemy.Hp = 1600; _enemy.At = 60; _enemy.Skill = 8; _sg.SetMax(1, 16); break;
                    case 5:
                        _enemy.Hp = 1000; _enemy.At = 20; _enemy.ShieldNum = 1200;
                        _enemy.Skill = 4; _sg.SetMax(1, 20); break;
                    case 6: Boss(); _enemy.Hp = 2000; _enemy.At = 100; _enemy.Skill = 2; _sg.SetMax(1, 17); break;
                    case 7: Boss(); _enemy.Hp = 2000; _enemy.At = 10; _enemy.Skill = 7; _sg.SetMax(1, 20); break;
                }
                break;
            case 3:
                if (id == 0)
                {
                    Boss();
                    _enemy.Hp = 2000; _enemy.At = 80; _enemy.Skill = 9;
                    _enemyCounters[1] = 1; _enemyCounters[2] = 1;
                    _sg.SetMax(1, 15);
                }
                break;
            // stage 2 は旧版に定義がなく、初期値（HP1000/AT50/スキルなし/SG最大0）のまま
        }
    }

    private void DataLimitStart()
    {
        _player.SetMaxHp(_player.Hp + _player.Hp * _addition[8] / 100);
        _enemy.SetMaxHp(_enemy.Hp + _enemy.Hp * _addition[9] / 100);
        _player.Hp = _player.MaxHp;
        _enemy.Hp = _enemy.MaxHp;
        _enemy.At += _addition[1];
        _player.AddAvoidTurn(_addition[2]);
        _enemy.AddAvoidTurn(_addition[3]);
        _player.AddCritPer(_addition[4]);
        _enemy.AddCritPer(_addition[5]);
        _player.AddDmgPer(_addition[10]);
        _enemy.AddDmgPer(_addition[11]);
        if (_rageHp[0, 0] <= 0) _rageHp[0, 0] = _player.MaxHp;
        if (_rageHp[1, 0] <= 0) _rageHp[1, 0] = _enemy.MaxHp;
    }

    private void Perform(int tag)
    {
        if (tag == 16)
        {
            if (40 - _turn >= 0)
            {
                int points = 40 - _turn >= 10 ? 100 - _turn : 100 - _turn * 2;
                _io.WriteLine($"<{PerformNames[tag - 1]}> {points}pts");
                _evaluation.AddPerform(points);
            }
        }
        else if (tag == 23)
        {
            if (_chainPoints > 0)
            {
                _io.WriteLine($"<{PerformNames[tag - 1]}> {_chainPoints}pts");
                _evaluation.AddPerform(_chainPoints);
            }
        }
        else
        {
            _io.WriteLine($"<{PerformNames[tag - 1]}> {PerformPoints[tag - 1]}pts");
            _evaluation.AddPerform(PerformPoints[tag - 1]);
        }
    }

    private void ChainHit()
    {
        _chainPoints = Math.Min(_chainPoints + 1, 5);
        if (_player.EffectiveSkill == 3 && _chainPoints > 0)
        {
            _io.Write("スキルによりシールドが");
            _io.SetColor(GameColor.Cyan);
            _io.Write($"{1 + _skillCounter}");
            SetBattleColor();
            _io.WriteLine("増加した!!");
            _player.ShieldNum += 1 + _skillCounter;
            if (++_skillCounter > _state.SkillLevel + 1) _skillCounter = _state.SkillLevel + 1;
        }
        Perform(23);
    }

    private void ChainBreak()
    {
        _chainPoints = -1;
        if (_player.EffectiveSkill == 3) _skillCounter = 0;
    }

    private void PainIn()
    {
        if (_enemy.EffectiveSkill == 10)
        {
            _slowPain = 2;
            _io.WriteLine("苦しみの呪いをかけられた!!回避行動で解除しよう!!");
        }
    }

    private void EscapePain()
    {
        if (_slowPain > 0)
        {
            _slowPain = 0;
            _io.WriteLine("苦しみの呪いを解除した!!");
        }
    }

    private void MazokuSkill()
    {
        if (_random.Next(100) < _mazokuChance)
        {
            _io.WriteLine("\a大地の叫びが敵を切り裂く。");
            _enemy.Dmg += (_player.At + _enemy.At) * (int)((_state.SkillLevel + 1) * 0.05);
            _enemy.AddAvoidTurn(1);
            _enemy.SubtractDmgResistance(5);
            Perform(19);
            _mazokuChance = _random.Next(51);
        }
        else
        {
            _mazokuChance += 20;
            _io.WriteLine($"スキル命中の確率:{_mazokuChance - 20}%");
        }
    }

    private void SetBattleColor()
    {
        if (_rebornFlag) _io.SetColor(GameColor.Cyan);
        else if (_player.HpPer < 0.1f) _io.SetColor(GameColor.Red);
        else if (_player.HpPer < 0.25f) _io.SetColor(GameColor.Yellow);
        else _io.SetColor(GameColor.Clear);
    }

    private void Battle(int oldLevel)
    {
        int playerCommand = 10, enemyCommand = 10;
        int playerPrev = 10, enemyPrev = 10;
        int strongBossTier = 0;
        int attackStreak = 0;
        int argePer = 40;
        bool setFlag = false;
        string name = _state.NamePadded;

        while (true)
        {
            SetBattleColor();
            if (_enemyId == 8 && _enemyCounters[0] != strongBossTier)
            {
                _io.SetColor(GameColor.Yellow);
                switch (_enemyCounters[0])
                {
                    case 1:
                        _enemy.Hp = 1000;
                        _enemy.SetMaxHp(1000);
                        _enemy.At = 60;
                        _enemy.ShieldNum = 1000;
                        _io.WriteLine("\a霞んだ記憶は徐々に力を付けている…");
                        break;
                    case 2:
                        _enemy.Shield = true;
                        _io.WriteLine("\a霞んだ記憶にシールド再生能力が付与された");
                        break;
                    case 3:
                        _enemy.DmgBoost = true;
                        _io.WriteLine("\a霞んだ記憶にダメージブーストが付与された");
                        break;
                    case 4:
                        _player.SkillEnabled = false;
                        _io.WriteLine("\aスキルが無効化された。");
                        break;
                }
                strongBossTier = _enemyCounters[0];
                SetBattleColor();
            }
            if (_enemyCounters[0] >= 5 && _enemyId == 8)
            {
                _enemyCounters[0] = 5;
                _enemy.Hp += 10;
                _enemy.ApplyHpLimit();
                if (_enemy.HpPer == 1.0f)
                {
                    _enemy.SetPlusAt(5);
                    _io.SetColor(GameColor.Red);
                    _io.WriteLine("霞んだ記憶はその身に絶大なパワーを宿している…");
                    SetBattleColor();
                }
                else
                {
                    _enemy.SetPlusAt(0);
                }
            }

            PrintStatus(name);
            _player.ResetDmgPerBef();
            _enemy.ResetDmgPerBef();
            PrintBars(name);

            _ai.PlayerPrevCommand = playerPrev;
            _ai.EnemyPrevCommand = enemyPrev;
            _ai.Turn = _turn;
            if (_turn > 0 && _state.StageProgress > 0)
            {
                enemyCommand = _ai.DecideAction();
            }
            else
            {
                while (enemyPrev == enemyCommand) enemyCommand = _random.Next(4);
            }

            playerCommand = ReadPlayerCommand(playerPrev);
            if (playerCommand == 5)
            {
                _io.WriteLine($"{name}は火炎放射を使った!!");
                float dmg = 0;
                for (int i = 1; i <= _skillCounter; i++)
                    dmg += (float)((( _state.SkillLevel * 0.1) + 0.20) / i * _player.At);
                _enemy.Dmg = (int)dmg;
                _fireState = -1;
                _skillCounter = -1;
                playerCommand = 2;
            }
            _player.PatternPlus(playerCommand - 1);
            _enemy.PatternPlus(enemyCommand);
            _ai.PlayerSelectedCommand = playerCommand;
            if (_turn > 0) _ai.SaveLearning();
            playerPrev = playerCommand;
            enemyPrev = enemyCommand;

            ResolveCommands(playerCommand, enemyCommand, name);

            int remains = MaxTurn - _turn;
            if (remains is <= 5 and >= 0) _io.WriteLine($"\n\aセットまであと{remains}ターン\n");
            if (remains == 0)
            {
                _io.WriteLine("\nセット!!");
                setFlag = true;
            }
            if (playerPrev is 1 or 2) attackStreak++; else attackStreak = 0;
            if (attackStreak > 4) Perform(25);

            EnemySkillPhase(enemyPrev, name, ref argePer);
            _player.RevengeAction();
            _enemy.RevengeAction();
            _turn++;

            if (_player.Dmg > 0) _evaluation.SetData(2);
            if (_enemy.Dmg > 0) _evaluation.SetData(1);
            _evaluation.Calculate();
            if (_player.Dmg > 0) _rageHp[0, 1] += _player.Dmg;
            if (_enemy.Dmg > 0) _rageHp[1, 1] += _enemy.Dmg;

            if (_sg.GetSf(1) && enemyPrev is 0 or 1)
            {
                if (_player.Dmg > 0)
                {
                    _io.SetColor(GameColor.Red);
                    _io.WriteLine($"\a{name}は怯んだ!!");
                    SetBattleColor();
                    _player.Crit();
                }
                _sg.ClearSf(1);
            }
            if (_sg.GetSf(0) && playerPrev is 1 or 2)
            {
                if (_enemy.Dmg > 0)
                {
                    _io.SetColor(GameColor.Red);
                    _io.WriteLine($"\a{_enemyName}は怯んだ!!");
                    SetBattleColor();
                    _enemy.Crit();
                    Perform(5);
                    _pain = 0;
                }
                _sg.ClearSf(0);
            }
            if (_enemy.EffectiveSkill == 10 && _enemy.Dmg > 0)
                _pain += (int)(_enemy.Dmg * 0.1);
            if (_slowPain == 1)
            {
                _player.Dmg += _pain;
                _io.WriteLine($"苦しみが{name}を襲う!!");
            }
            if (_slowPain == 2) _slowPain = 1;
            if (_enemy.EffectiveSkill == 5 && _enemy.Dmg > 50 && _enemy.ShieldNum > 0)
            {
                _io.WriteLine("敵のスキルによりダメージが吸収された!!");
                _enemy.Dmg = 50;
                _enemyCounters[1]++;
            }

            _player.CalculateDamage();
            _enemy.CalculateDamage();
            if (_enemy.CalcDmg >= 200) Perform(18);
            else if (_enemy.CalcDmg >= 100) Perform(17);
            PrintDamage(name, _player);
            PrintDamage(_enemyName, _enemy);

            _player.ApplyDamage();
            _enemy.ApplyDamage();
            if (_enemy.Dmg > 0 && _enemy.CalcDmg > 0)
                _state.TotalDamageDealt += (ulong)_enemy.CalcDmg;
            _player.ResetDamage();
            _enemy.ResetDamage();
            if (_player.HpPer == 1.0f) Perform(6);

            if (_usedItem == 6 && _player.HpPer <= 0.5f)
            {
                _player.Hp += (int)(_player.MaxHp * 0.1);
                _usedItem = 0;
                _io.WriteLine("アイテムの能力でHPを回復!!");
            }
            if (_usedItem == 8 && _player.HpPer <= 0.2f)
            {
                _player.SetMaxHp(_player.Hp);
                _usedItem = 0;
                _io.WriteLine("アイテムの能力で最大HPを固定!!");
            }
            if (_player.Hp + _player.ShieldNum < _enemy.At * _player.DmgPer / 100) Perform(7);
            if (_rageHp[0, 0] <= _rageHp[0, 1] && !_rageFlags[0] && _player.Hp > 0)
            {
                _enemy.AddDmgPer(50);
                _enemy.AddCritPer(25);
                _rageFlags[0] = _rageFlags[1] = true;
                _io.WriteLine($"\a{name}は激怒した!!");
                Perform(10);
            }
            if (_rageHp[1, 0] <= _rageHp[1, 1] && !_rageFlags[1] && _enemy.Hp > 0)
            {
                _player.AddDmgPer(50);
                _player.AddCritPer(25);
                _rageFlags[0] = _rageFlags[1] = true;
                _io.WriteLine($"\a{_enemyName}は激怒した!!");
            }
            if (_enemy.EffectiveSkill == 3 && _enemy.Hp <= _enemy.MaxHp / 2)
            {
                _enemy.At += _enemy.At / 2;
                _enemy.SetMaxHp(_enemy.Hp);
                _io.WriteLine($"{_enemyName}は分裂した!!");
            }
            _player.ApplyHpLimit();
            _enemy.ApplyHpLimit();
            if (_evaluation.Dominate >= 1500 && _turn >= MaxTurn / 4) Perform(13);
            _rebornFlag = false;
            if (_player.Hp <= 0 && _reborn > 0)
            {
                _io.WriteLine($"\a{name}は復活した!!");
                _player.Hp = 1;
                _reborn--;
                _rebornFlag = true;
            }
            _player.PlusAvoidCnt();
            _enemy.PlusAvoidCnt();
            _sg.PlusNow(1);
            _io.Delay(450);

            if (_player.Hp <= 0 || _enemy.Hp <= 0 || setFlag)
            {
                FinishBattle(oldLevel, setFlag, name);
                return;
            }
        }
    }

    private void PrintStatus(string name)
    {
        _io.WriteLine();
        _io.WriteLine($"ターン:{_turn}");
        PrintCombatantLine(name, _player);
        PrintCombatantLine(_enemyName, _enemy, isEnemy: true);
        _io.WriteLine($"\t{name}ダメージ倍率:\t{Math.Floor(_player.DmgPer):F0}%(+{Math.Floor(_player.DmgPerBef):F0}%)\t敵ダメージ倍率:\t{Math.Floor(_enemy.DmgPer):F0}%(+{Math.Floor(_enemy.DmgPerBef):F0}%)");
        _io.WriteLine($"\t      急所倍率:\t\t{_player.CritPer}%\t\t敵急所倍率:\t{_enemy.CritPer}%");
        _io.WriteLine($"\t      回復率:\t\t{Math.Floor(_player.HealPer):F0}%\t\t回復率:\t\t{Math.Floor(_enemy.HealPer):F0}%");
        string Senses(Combatant c) => GameText.Senses[Math.Clamp((int)(c.Senses + 0.99999999), 0, 2)];
        _io.WriteLine($"\t      正気度:\t\t{Senses(_player)}\t\t正気度:\t\t{Senses(_enemy)}\n");
    }

    private void PrintCombatantLine(string label, Combatant c, bool isEnemy = false)
    {
        _io.Write($"_/_/_/_/_/{label}のステータス HP:{c.Hp}[{c.ShieldNum}]({c.HpPer * 100.0:F1}%) AT:{c.At}");
        if (c.PlusAtTotal > 0)
        {
            _io.SetColor(GameColor.Red);
            _io.Write($"+{c.PlusAtTotal * Combatant.PlusNum}");
            SetBattleColor();
        }
        if (c.DmgBoost) _io.Write(" [△]");
        if (c.Shield) _io.Write(" [□]");
        if (c.Revenge) _io.Write(" [▽]");
        if (isEnemy && _enemyId == 8)
            _io.Write($" Tier:{Math.Min(_enemyCounters[0] + 1, 5)}");
        _io.WriteLine(" _/_/_/_/_/");
    }

    private void PrintBars(string name)
    {
        _io.Write($"{name}:");
        PrintHpBar(_player);
        SetBattleColor();
        _io.Write($"  {_enemyName}:");
        PrintHpBar(_enemy);
        SetBattleColor();
        _io.WriteLine();
        _io.Write("    SG:");
        PrintSgBar(0);
        SetBattleColor();
        _io.Write(new string(' ', _enemyName.Length));
        _io.Write("SG:");
        PrintSgBar(1);
        SetBattleColor();
        _io.WriteLine();
    }

    private void PrintHpBar(Combatant c)
    {
        for (int i = 1; i <= 10; i++)
        {
            if (c.ShieldNum / (float)c.MaxHp * 10.0 >= 11 - i && c.ShieldNum > 0)
            {
                _io.SetColor(GameColor.Cyan);
                _io.Write("━━");
                SetBattleColor();
            }
            else if (c.HpPer * 10.0 >= i)
            {
                _io.SetColor(GameColor.Green);
                _io.Write("━━");
            }
            else
            {
                _io.SetColor(GameColor.Clear);
                _io.Write("━━");
            }
        }
    }

    private void PrintSgBar(int side)
    {
        double per = _sg.GetPer(side);
        for (int i = 1; i <= 10; i++)
        {
            if (per * 100 >= i * 10)
            {
                _io.SetColor(per >= 1.0 ? GameColor.Red : GameColor.Cyan);
                _io.Write("━━");
            }
            else
            {
                _io.SetColor(GameColor.Clear);
                _io.Write("━━");
            }
        }
    }

    private int ReadPlayerCommand(int playerPrev)
    {
        while (true)
        {
            _io.Write("行動選択\n通常攻撃");
            bool strike = _sg.GetSf(0);
            double crit = strike ? _enemy.CritPer / 100.0 : 1.0;
            if (strike) _io.SetColor(GameColor.Yellow);
            _io.Write($"({_player.CalcAt * Combatant.NormalMagn * (_enemy.DmgPer / 100.0) * crit:F0})");
            if (strike) SetBattleColor();
            _io.Write(" :1 特殊攻撃");
            if (strike) _io.SetColor(GameColor.Yellow);
            _io.Write($"({_player.CalcAt * Combatant.SpecialMagn * (_enemy.DmgPer / 100.0) * crit:F0})");
            if (strike) SetBattleColor();
            _io.Write($" : 2 回避行動({(_cruciFlag ? 0 : _player.AvoidPer):F0}%) : 3 特殊攻撃壁");
            _io.Write($"({_enemy.At * Combatant.SpecialMagn * (_enemy.DmgPer / 100.0):F0}) : 4");
            if (_player.EffectiveSkill == 1 && _fireState > 0)
                _io.Write($" 火炎放射:5(+{_skillCounter})");
            _io.WriteLine();
            int command = _io.ReadDigit();
            if (command == 5 && _player.EffectiveSkill == 1 && _fireState > 0) return 5;
            if (command != playerPrev && command is >= 1 and <= 4) return command;
        }
    }

    private void ResolveCommands(int pla, int ene, string name)
    {
        void FireCount()
        {
            if (_player.EffectiveSkill == 1 && _fireState > 0) _skillCounter++;
        }
        void TierUp()
        {
            if (_enemyId == 8) _enemyCounters[0] = Math.Min(_enemyCounters[0] + 1, 5);
        }
        bool FireTurn()
        {
            if (_fireState >= 0) return false;
            _io.WriteLine($"{_enemyName}は{name}の灼熱の炎で燃やされている!!");
            _player.Weaken();
            _player.DecrementBoost();
            _fireState = 0;
            return true;
        }

        switch ((pla, ene))
        {
            case (1, 0):
                _enemy.Attack(); _player.Attack(); FireCount();
                _io.WriteLine($"{name}の通常攻撃!! {_enemyName}の通常攻撃!!");
                _player.DecrementBoost(); _enemy.DecrementBoost();
                Perform(2); ChainHit();
                break;
            case (1, 1):
                _enemy.SpecialAttack(); _player.Boost(); TierUp();
                _io.WriteLine($"{name}の通常攻撃!! しかし{_enemyName}は距離を取っている…\n{_enemyName}の特殊攻撃!!");
                _enemy.DecrementBoost(); ChainBreak();
                break;
            case (1, 2):
                if (_random.Next(100) < _enemy.AvoidPer)
                {
                    _enemy.Heal();
                    if (_enemy.Dmg < 0) _enemy.Dmg /= 2;
                    _enemy.ShieldAction(); _player.Boost();
                    _io.WriteLine($"{name}の通常攻撃!! しかし{_enemyName}の回避行動によって回避された。");
                    ChainBreak(); Perform(20);
                }
                else
                {
                    _player.Attack(); FireCount();
                    _io.WriteLine($"{name}の通常攻撃!! {_enemyName}は回避に失敗した!!");
                    _player.DecrementBoost(); Perform(2); Perform(21); ChainHit();
                }
                break;
            case (1, 3):
                _player.Attack(); FireCount();
                _io.WriteLine($"{name}の通常攻撃!! {_enemyName}は攻撃反射に失敗した!!");
                _player.DecrementBoost(); Perform(2); ChainHit();
                break;
            case (2, 0):
                if (FireTurn()) break;
                _player.SpecialAttack();
                if (_player.EffectiveSkill == 2) MazokuSkill();
                _enemy.Boost(); FireCount();
                _io.WriteLine($"{name}の特殊攻撃!! {_enemyName}の攻撃は距離があって届かない!!");
                _player.DecrementBoost(); Perform(2); ChainHit();
                break;
            case (2, 1):
                if (FireTurn()) break;
                _enemy.SpecialAttack(); _player.SpecialAttack();
                if (_player.EffectiveSkill == 2) MazokuSkill();
                TierUp(); FireCount();
                _io.WriteLine($"{name}の特殊攻撃!! {_enemyName}の特殊攻撃!!");
                _player.DecrementBoost(); _enemy.DecrementBoost();
                Perform(2); ChainHit();
                break;
            case (2, 2):
                if (FireTurn()) break;
                if (_random.Next(100) < _enemy.AvoidPer / 2)
                {
                    _enemy.Heal(); _enemy.ShieldAction();
                    if (_enemy.Dmg < 0) _enemy.Dmg /= 3;
                    _player.Boost();
                    _io.WriteLine($"{name}の特殊攻撃!! しかし{_enemyName}の回避行動によって回避された。");
                    ChainBreak(); Perform(20);
                }
                else
                {
                    _player.SpecialAttack();
                    if (_player.EffectiveSkill == 2) MazokuSkill();
                    FireCount();
                    _io.WriteLine($"{name}の特殊攻撃!! {_enemyName}は回避に失敗した!!");
                    _player.DecrementBoost(); Perform(2); Perform(21); ChainHit();
                }
                break;
            case (2, 3):
                if (FireTurn()) break;
                _enemy.Reflect();
                if (_illness != 1) _player.Boost();
                PainIn();
                _io.WriteLine($"{name}の特殊攻撃!! しかし{_enemyName}の特殊攻撃壁によって反射された。");
                ChainBreak();
                break;
            case (3, 0):
                if (_random.Next(100) < _player.AvoidPer && !_cruciFlag)
                {
                    _player.ShieldAction(); _player.Heal();
                    if (_player.Dmg < 0) _player.Dmg /= 2;
                    _enemy.Boost(); EscapePain();
                    _io.WriteLine($"{_enemyName}の通常攻撃!! しかし{name}は攻撃を回避した!!");
                    Perform(3); Perform(24);
                }
                else
                {
                    _enemy.Attack();
                    _io.WriteLine($"{_enemyName}の通常攻撃!! {name}は回避に失敗した。");
                    _enemy.DecrementBoost();
                }
                break;
            case (3, 1):
                TierUp();
                if (_random.Next(100) < _player.AvoidPer / 2 && !_cruciFlag)
                {
                    _player.ShieldAction(); _player.Heal();
                    if (_player.Dmg < 0) _player.Dmg /= 3;
                    _enemy.Boost(); EscapePain();
                    _io.WriteLine($"{_enemyName}の特殊攻撃!! {name}は回避した!!");
                    Perform(3); Perform(24);
                }
                else
                {
                    _enemy.SpecialAttack();
                    _io.WriteLine($"{_enemyName}の特殊攻撃!! {name}は回避に失敗してしまった。");
                    _enemy.DecrementBoost();
                }
                break;
            case (3, 2):
                _player.Heal(); _enemy.Heal();
                _player.ShieldAction(); _enemy.ShieldAction();
                EscapePain();
                _io.WriteLine($"{name}と{_enemyName}の回避行動… お互いに睨みあっている。");
                Perform(24);
                break;
            case (3, 3):
                _player.ShieldAction(); _player.Heal(); PainIn();
                _io.WriteLine($"{name}の回避行動!! {_enemyName}は特殊反射の構えに入っている。");
                Perform(24);
                break;
            case (4, 0):
                _enemy.Attack();
                _io.WriteLine($"{name}は特殊反射の構えに入っている… {_enemyName}の通常攻撃!!");
                _enemy.DecrementBoost();
                break;
            case (4, 1):
                _player.Reflect(); _enemy.Boost();
                _io.WriteLine($"{_enemyName}の特殊攻撃!! しかし{name}の特殊反射壁によって反射した!!");
                Perform(4);
                break;
            case (4, 2):
                _enemy.Heal(); _enemy.ShieldAction();
                _io.WriteLine($"{name}は特殊反射の構えに入っている… {_enemyName}は回避運動をしている…");
                break;
            case (4, 3):
                PainIn();
                _io.WriteLine("お互いに睨みあっている");
                break;
        }
    }

    private void EnemySkillPhase(int enemyPrev, string name, ref int argePer)
    {
        switch (_enemy.EffectiveSkill)
        {
            case 1:
                if (_enemy.Dmg > 0)
                {
                    _enemy.AddPlusAt(1);
                    if (_enemy.PlusAt > 10) _enemy.SetPlusAt(10);
                    _enemy.AddDmgPer(2);
                }
                break;
            case 2:
                _io.Delay(1);
                if (_player.Dmg > 0 && enemyPrev is 0 or 1)
                {
                    if (_random.Next(2) == 0 || _enemyCounters[1] == 0)
                    {
                        _enemyCounters[1]++;
                        _io.WriteLine($"{_enemyName}は力をためている…");
                    }
                    else
                    {
                        int power = _enemy.At;
                        for (int i = 0; i < _enemyCounters[1]; i++) power = (int)(power * 1.5);
                        _enemyCounters[1] = 0;
                        _player.Dmg += _enemy.DamageRoll(power);
                        _io.WriteLine($"{_enemyName}は力を開放した。");
                    }
                }
                break;
            case 4:
                _io.Delay(1);
                if (_player.Dmg > 0)
                {
                    if (_random.Next(100) <= _enemyCounters[1])
                    {
                        _reborn = 0;
                        _player.Dmg = _player.Hp + _player.ShieldNum;
                        _io.WriteLine($"{_enemyName}のスキルにより{name}は即死した。");
                    }
                    else
                    {
                        _enemyCounters[1]++;
                        _io.WriteLine($"闇の霧の濃度:{_enemyCounters[1]}%");
                    }
                }
                break;
            case 6:
                _enemy.AddPlusAt(1);
                _enemy.AddCritPer(2);
                break;
            case 7:
                if (_enemy.Dmg > 0) _enemy.AddDmgPer(-1);
                break;
            case 8:
                DiseasePhase(enemyPrev, ref argePer);
                break;
            case 9:
                _enemy.ShieldNum += 10;
                break;
            case 11:
                if (_random.Next((int)(_player.HpPer * 200.0)) == 0 && _player.Dmg > 0)
                {
                    _io.WriteLine($"凄まじい衝撃波は{name}を吹き飛ばした。");
                    _reborn = 0;
                    _player.Dmg = _player.Hp + _player.ShieldNum;
                }
                break;
        }
    }

    private void DiseasePhase(int enemyPrev, ref int argePer)
    {
        if (enemyPrev is 0 or 1 && _player.Dmg > 0 && _random.Next(100) <= argePer)
        {
            if (_illness != 0 && _illness != 4)
            {
                _illness = 4;
                _cruciFlag = true;
                _illnessCount = 2;
                _io.WriteLine("錯乱症が発症した。");
            }
            else if (_illness != 4)
            {
                _io.Delay(1);
                int roll;
                while ((roll = _random.Next(3)) == _illness - 1) { }
                (_illnessCount, _illness) = roll switch
                {
                    0 => (3, 1),
                    1 => (2, 2),
                    _ => (4, 3),
                };
                _io.WriteLine(new[] { "", "衰弱症が発症した。", "吐血症が発症した。", "壊死症が発症した。" }[_illness]);
            }
            argePer -= 2;
        }
        switch (_illness)
        {
            case 1:
                _io.WriteLine("力が衰えてゆく…");
                _player.At -= 2;
                if (--_illnessCount <= 0)
                {
                    _illness = 0; _illnessCount = 0;
                    _io.WriteLine("衰弱症が完治した!!");
                }
                break;
            case 2:
                _io.WriteLine("体力が衰えてゆく…");
                _player.Dmg += (int)(_player.Hp * 0.1);
                if (--_illnessCount <= 0)
                {
                    _illness = 0; _illnessCount = 0;
                    _io.WriteLine("吐血症が完治した!!");
                }
                break;
            case 3:
                _io.WriteLine("思うように体が動かない…");
                _cruciFlag = true;
                if (--_illnessCount <= 0)
                {
                    _illness = 0; _illnessCount = 0; _cruciFlag = false;
                    _io.WriteLine("壊死症が完治した。");
                }
                break;
            case 4:
                RandChar(36);
                _io.WriteLine();
                _cruciFlag = true;
                if (_player.Dmg >= 0 && _enemy.Dmg >= 0)
                {
                    _player.Dmg += _enemy.Dmg;
                    _enemy.Dmg = 0;
                }
                else if (_player.Dmg < 0 && _enemy.Dmg <= 0)
                {
                    _enemy.Dmg += _player.Dmg;
                    _player.Dmg = 0;
                }
                else if (_player.Dmg <= 0 && _enemy.Dmg >= 0)
                {
                    (_player.Dmg, _enemy.Dmg) = (_enemy.Dmg, _player.Dmg);
                }
                if (--_illnessCount <= 0)
                {
                    _illness = 0; _illnessCount = 0; _cruciFlag = false;
                    _io.WriteLine("錯乱症が完治した。");
                }
                break;
        }
    }

    private void PrintDamage(string label, Combatant c)
    {
        if (c.CalcDmg > 0)
        {
            _io.Write($"{label}に");
            if (c.CalcDmg >= 200) _io.SetColor(GameColor.Red);
            else if (c.CalcDmg >= 100) _io.SetColor(GameColor.Yellow);
            _io.Write($"{c.CalcDmg}");
            SetBattleColor();
            _io.Write("ダメージ!!");
        }
        else if (c.CalcDmg < 0)
        {
            _io.Write($"{label}は");
            _io.SetColor(GameColor.Cyan);
            _io.Write($"{-c.CalcDmg}");
            SetBattleColor();
            _io.Write("回復!!");
        }
        _io.WriteLine();
    }

    private void FinishBattle(int oldLevel, bool setFlag, string name)
    {
        _io.SetColor(GameColor.Clear);
        if (_enemyId == 9)
        {
            _state.Dislike--;
            RandChar(1000);
            Save();
            throw new GameExitException(1);
        }
        BattleResult result;
        if (_player.Hp <= 0 && _enemy.Hp > 0) result = BattleResult.Lose;
        else if (_enemy.Hp <= 0 && _player.Hp > 0) result = BattleResult.Win;
        else result = BattleResult.Draw;
        _ai.CalculateStreak(result);
        _evaluation.TotalBattles++;

        switch (result)
        {
            case BattleResult.Lose:
                _io.SetColor(GameColor.Cyan);
                _io.WriteLine("\nlose");
                _io.SetColor(GameColor.Clear);
                float ratio = _rageHp[1, 0] == 0 ? 1f
                    : (float)(_rageHp[1, 0] - (_enemy.Hp + _enemy.ShieldNum)) / _rageHp[1, 0];
                _evaluation.Tenacity = ratio < 1.0f ? ratio * 100 : 100.0f;
                break;
            case BattleResult.Win:
                _io.SetColor(GameColor.Red);
                _io.WriteLine("\nwin");
                _io.SetColor(GameColor.Clear);
                Perform(8);
                Perform(16);
                if (_player.EffectiveSkill == 1 && _fireState == 0) Perform(15);
                _evaluation.Tenacity = (float)(_player.Hp + _player.ShieldNum) / _player.MaxHp * 100;
                break;
            default:
                _io.SetColor(GameColor.White);
                _io.WriteLine("\ndraw");
                _io.SetColor(GameColor.Clear);
                _evaluation.Tenacity = 0;
                break;
        }

        _io.WriteLine("\a評価:");
        PrintEvaluationBar("支配", _evaluation.Percent(0), (int)_evaluation.TrueDominate, _evaluation.E1);
        PrintEvaluationBar("執念", _evaluation.Percent(1), (int)_evaluation.Tenacity, _evaluation.E2);
        PrintEvaluationBar("演出", _evaluation.Percent(2), _evaluation.PerformPoints, _evaluation.E3);
        int achieved = 0;
        if (_evaluation.TrueDominate >= _evaluation.E1) achieved++;
        if (_evaluation.Tenacity >= _evaluation.E2) achieved++;
        if (_evaluation.PerformPoints >= _evaluation.E3) achieved++;
        if (achieved >= 3) _state.SRate++;
        _state.Dominated += (int)_evaluation.Dominate;
        _ai.SetRateClass(result);

        uint totalPoints = (uint)((_evaluation.Dominate + _evaluation.PerformPoints * 10)
                                  * (1.0 + _evaluation.Tenacity / 100));
        if (_usedItem == 2)
        {
            totalPoints *= 2;
            _io.WriteLine("アイテムの効果で取得経験値+100%");
        }
        bool progressCondition = _state.StageProgress <= 6 &&
            ((_state.StageProgress > 0 && _enemyId == _state.StageProgress + 1) ||
             (_state.StageProgress == 0 && _enemyId <= 1));
        if (result != BattleResult.Win && achieved >= 3 && progressCondition)
        {
            _state.StageProgress++;
            _io.WriteLine("奥に進んだ!!");
        }

        _evaluation.Data0 += _state.SkillPoints;
        _state.SkillPoints = (int)_evaluation.Data0;
        if (_state.SkillPoints > MaxSkillPoints && _state.SkillLevel >= 4)
        {
            _state.SkillPoints = MaxSkillPoints;
            _io.SetColor(GameColor.Yellow);
            _io.Write("\n\a＊");
            _io.SetColor(GameColor.Clear);
            _io.WriteLine("経験値によってこれ以上スキルレベルは上がりません。");
            _io.SetColor(GameColor.Cyan); _io.Write("\"ショップ\"");
            _io.SetColor(GameColor.Clear); _io.Write("の");
            _io.SetColor(GameColor.Cyan); _io.Write("\"スキル強化\"");
            _io.SetColor(GameColor.Clear);
            _io.WriteLine("を利用してください。\n");
        }
        else
        {
            while (_state.SkillPoints > MaxSkillPoints)
            {
                if (_state.SkillLevel >= 4)
                {
                    _state.SkillLevel = 4;
                    _state.SkillPoints = MaxSkillPoints;
                    break;
                }
                _io.WriteLine("\aスキルレベルがアップしました。\n");
                _state.SkillPoints -= MaxSkillPoints;
                _state.SkillLevel++;
            }
        }

        switch (result)
        {
            case BattleResult.Lose:
                _io.WriteLine($"\a敵の勝利… 敵HP:{_enemy.Hp}");
                _state.WinLose[1]++;
                break;
            case BattleResult.Win:
                if (progressCondition)
                {
                    _state.StageProgress++;
                    _io.WriteLine("奥に進んだ!!");
                }
                if (_enemyId == 7)
                {
                    _io.WriteLine("記憶の深層に足を進める…");
                    NextStage();
                    _state.Stage++;
                }
                if (_enemyId == 8)
                {
                    if (_state.ItemCounts[10] < 7) _state.ItemCounts[10]++;
                    _io.WriteLine("喜楽の記憶を手に入れた!!");
                }
                _io.WriteLine($"\a{name}の勝利!! 残りHP:{_player.Hp}");
                _state.WinLose[0]++;
                break;
            default:
                _io.WriteLine("\a引き分け");
                break;
        }
        if (_state.StageProgress > 6) _state.StageProgress = 6;

        _io.Write("ランク: ");
        int oldRank = PrintRank();
        _io.Write("区分け: ");
        _io.SetColor(GameColor.Yellow);
        _io.WriteLine($"{RankCalculator.RankDiv(_ai.Rate)}\n");
        _io.SetColor(GameColor.Clear);

        double bonus = RankCalculator.BonusRate(_ai.Rate);
        uint beforeBonus = totalPoints;
        totalPoints = (uint)(totalPoints * bonus);
        _io.SetColor(GameColor.Yellow);
        _io.Write($"ランクボーナス *{bonus:F1}");
        _io.WriteLine(beforeBonus <= totalPoints
            ? $" (+{totalPoints - beforeBonus})"
            : $" ({(long)totalPoints - beforeBonus})");
        _io.SetColor(GameColor.Clear);

        _state.Xp += (int)totalPoints;
        int oldPoints = _state.Points;
        _state.Points += (int)totalPoints;
        _io.WriteLine($"現在のポイント:{_state.Points} +{_state.Points - oldPoints}\n");
        _io.WriteLine($"スキルレベル:{_state.SkillLevel + 1}");
        _io.WriteLine($"スキルポイント:{_state.SkillPoints / (float)MaxSkillPoints * 100.0:F0}%\n");
        if (_player.Skill is >= 1 and <= 3)
        {
            _state.SkillLv[_player.Skill - 1] = _state.SkillLevel;
            _state.SkillXp[_player.Skill - 1] = _state.SkillPoints;
        }
        _state.Level = RankCalculator.LevelFromXp(_state.Xp);
        _io.WriteLine($"現在のLV:{_state.Level} (+{_state.Level - oldLevel})\n");
        if (result == BattleResult.Win && _state.Stage == 3)
        {
            _io.WriteLine("ボスを倒した!!\a");
            _state.StageProgress = 0;
        }
        _io.Delay(1000);
        _io.WriteLine("データの保存中…");
        _state.PackItems();
        Save();
        _io.WriteLine("戦績適用後のランク");
        int newRank = PrintRank();
        if (oldRank != newRank) _io.Write(GameText.RankTexts[newRank]);
        _io.Write("区分け: ");
        _io.SetColor(GameColor.Yellow);
        _io.WriteLine($"{RankCalculator.RankDiv(_ai.Rate)}\n");
        _io.SetColor(GameColor.Clear);
        _io.Delay(2000);
    }

    private void PrintEvaluationBar(string label, float percent, int value, int max)
    {
        _io.Write($"\"{label}\":");
        for (int i = 1; i <= 10; i++)
        {
            _io.Delay(50);
            if (percent * 10 >= i)
            {
                _io.SetColor(GameColor.Green);
                _io.Write("━━");
                _io.SetColor(GameColor.Clear);
            }
            else
            {
                _io.SetColor(GameColor.Clear);
                _io.Write("━━");
            }
        }
        _io.WriteLine($"{value}pts/{max}pts");
    }

    private void NextStage()
    {
        _state.Points = 0;
        _state.ItemPacked = 0;
        Array.Clear(_state.ItemCounts);
        _state.StageProgress = 0;
        Array.Clear(_state.SkillXp);
        Array.Clear(_state.SkillLv);
        _state.SkillLevel = 0;
        _state.SkillPoints = 0;
        _state.Level = 0;
        _state.Xp = 0;
    }
}
