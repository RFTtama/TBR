namespace TBR;

public enum BattleResult { Lose = 1, Win = 2, Draw = 3 }

/// <summary>
/// 旧 APSN。プレイヤーの前回行動×敵の前回行動ごとに、
/// プレイヤーの次行動カウント（16bit×4を64bitに詰めた形式）を学習する。
/// </summary>
public sealed class EnemyAi
{
    private const ulong InitialCell = 0x0001000100010001UL;
    private static readonly bool[,] Screw =
    {
        { false, false, false, true },
        { true, false, false, false },
        { false, false, false, false },
        { false, true, false, false },
    };

    private readonly GameRandom _random;
    private readonly ConsoleIo _io;
    private readonly uint[] _kp = new uint[4];
    private int _rateClass;
    private bool _rateCallFlag;
    private int _acc;
    private int _total;
    private bool _maxDecideSearched;
    private int _maxDecideValue = -1;
    private int _maxDecideId = -1;

    public EnemyAi(GameRandom random, ConsoleIo io)
    {
        _random = random;
        _io = io;
        for (int a = 0; a < 4; a++)
            for (int b = 0; b < 4; b++)
                LogAi[a, b] = InitialCell;
    }

    public ulong[,] LogAi { get; } = new ulong[4, 4];
    public ulong FirstCont { get; set; } = InitialCell;
    public int OldRate { get; private set; } = 1000;
    public int NewRate { get; private set; }
    public int Rate => NewRate == 0 ? OldRate : NewRate;
    public int LoadedRate { get; private set; } = 1000; // 旧グローバル rate（平滑化に使う）
    public int Streak { get; set; }
    public int MaxRate { get; set; }
    public bool OutputFlag { get; set; }
    public bool IsNew { get; set; }
    public int[] Decide { get; set; } = new int[21];
    public double Accuracy { get; private set; }

    // 戦闘側から毎ターン設定される
    public int PlayerPrevCommand { get; set; } = 10; // 1..4
    public int EnemyPrevCommand { get; set; } = 10;  // 0..3
    public int PlayerSelectedCommand { get; set; } = 10; // 1..4
    public int Turn { get; set; }
    public Combatant Player { get; set; } = null!;
    public Combatant Enemy { get; set; } = null!;
    public SgManager Sg { get; set; } = null!;
    public Evaluation Evaluation { get; set; } = null!;

    public void LoadFrom(SaveState state)
    {
        for (int a = 0; a < 4; a++)
            for (int b = 0; b < 4; b++)
                LogAi[a, b] = state.LogAi[a, b];
        FirstCont = state.FirstCont;
        Streak = state.Streak;
        MaxRate = state.MaxRate;
        Decide = state.AiDecide;
        LoadedRate = state.Rate;
        OldRate = IsNew ? 1000 : Math.Max(700, state.Rate);
    }

    private void ReadCell()
    {
        if (Turn > 0)
        {
            ulong sample = LogAi[PlayerPrevCommand - 1, EnemyPrevCommand];
            for (int a = 0; a < 4; a++)
            {
                _kp[a] = (uint)(sample & 0xffff);
                sample >>= 16;
            }
        }
    }

    private double CalculateAvoidRatio()
    {
        bool strike = Sg.GetSf(0);
        double ratio = 0.1;
        if (Screw[PlayerPrevCommand - 1, EnemyPrevCommand]) ratio += 1.0;
        int maxId = 999;
        uint maxValue = 0;
        for (int i = 0; i < 4; i++)
        {
            if (maxValue < _kp[i]) { maxId = i; maxValue = _kp[i]; }
        }
        if (maxId <= 1 && strike) ratio += 4.0;
        if (Enemy.AvoidPer < 100) ratio -= 1.0;
        return Math.Max(0.0, ratio);
    }

    /// <summary>敵の次行動 0..3 を決める（旧 APSN_AIpat）。</summary>
    public int DecideAction()
    {
        int ak2 = EnemyPrevCommand;
        ReadCell();
        var kpi = new uint[4];
        kpi[0] = _kp[3];
        if (ak2 != 1) kpi[1] = _kp[0]; else kpi[0] = _kp[0];
        if (ak2 != 3) kpi[3] = _kp[1]; else kpi[1] = _kp[1];
        kpi[ak2] = 0;
        int max = 0;
        for (int i = 1; i < 4; i++) if (kpi[i] > kpi[max]) max = i;
        kpi[2] = (uint)(kpi[max] * CalculateAvoidRatio());
        kpi[ak2] = 0;

        uint total = kpi.Aggregate(0u, (sum, v) => sum + v);
        int rate2 = (int)((LoadedRate - 1000) * 0.015);
        uint add = rate2 > -1
            ? total * (uint)(31 / (1 + rate2) - 1)
            : total * 30u;
        for (int a = 0; a < 4; a++) kpi[a] += add;
        kpi[ak2] = 0;
        total = kpi.Aggregate(0u, (sum, v) => sum + v);

        var pat = new double[4];
        for (int a = 0; a < 4; a++) pat[a] = total == 0 ? 0 : (double)kpi[a] / total * 1000;
        if (OutputFlag)
        {
            for (int a = 0; a < 4; a++) _io.Write($"{a + 1} :{pat[a] / 10.0:F0}%, ");
            _io.WriteLine();
        }
        int t = _random.Next(1000) + 1;
        if (pat[0] > t && ak2 != 0) return 0;
        if (pat[0] + pat[1] >= t && ak2 != 1) return 1;
        if (pat[0] + pat[1] + pat[2] >= t && ak2 != 2) return 2;
        if (pat[0] + pat[1] + pat[2] + pat[3] >= t && ak2 != 3) return 3;
        throw new InvalidOperationException("AI process failed");
    }

    /// <summary>プレイヤーの今回行動を学習表へ記録する（旧 APSN_SaveAI）。</summary>
    public void SaveLearning()
    {
        int ak = PlayerSelectedCommand - 1;
        ReadCell();
        var maxIds = new int[4];
        int ind = 0;
        maxIds[0] = 0;
        _total++;
        for (int i = 1; i < 4; i++)
        {
            if (_kp[i] == _kp[maxIds[ind]])
            {
                maxIds[ind + 1] = i;
                ind++;
            }
            if (_kp[i] > _kp[maxIds[0]])
            {
                maxIds[0] = i;
                ind = 0;
            }
        }
        for (int i = 0; i < ind + 1; i++)
        {
            if (maxIds[i] == ak) _acc++;
        }
        _kp[ak]++;
        if (Turn > 0)
        {
            ulong sample = 0;
            for (int a = 0; a < 3; a++)
            {
                sample += _kp[3 - a];
                sample <<= 16;
            }
            sample += _kp[0];
            LogAi[PlayerPrevCommand - 1, EnemyPrevCommand] = sample;
        }
    }

    public void ResetLearning()
    {
        for (int a = 0; a < 4; a++)
            for (int b = 0; b < 4; b++)
                LogAi[a, b] = InitialCell;
    }

    public void CalculateStreak(BattleResult result)
    {
        if (Streak == 0)
        {
            if (result == BattleResult.Win) Streak++;
            else if (result == BattleResult.Lose) Streak--;
        }
        else if (Streak > 0)
        {
            if (result == BattleResult.Win) Streak++;
            else if (result == BattleResult.Lose) Streak = -1;
            else Streak = 0;
        }
        else
        {
            if (result == BattleResult.Win) Streak = 1;
            else if (result == BattleResult.Lose) Streak--;
            else Streak = 0;
        }
    }

    /// <summary>勝敗からレート増減量を計算する（旧 APSN_SetRateClass）。</summary>
    public void SetRateClass(BattleResult result)
    {
        int value = result switch
        {
            BattleResult.Lose => -1,
            BattleResult.Win => 1,
            _ => 0,
        };
        double mem1 = value switch
        {
            1 => 75.0,
            -1 => -60.0,
            _ => 0.0,
        };
        if (Streak > 1) mem1 += Streak * 5;

        double mem3 = 0;
        for (int i = 1; i < 3; i++)
        {
            mem3 += Math.Min(Evaluation.Percent(i), 1.0);
        }
        mem3 /= 2.0;
        if (value != 0) mem3 *= Math.Min(Evaluation.Percent(0), 1.0);
        mem1 *= value == -1 ? 1.0 - mem3 : mem3;

        Accuracy = _total == 0 ? 0 : (double)_acc / _total;
        if (Accuracy <= 0.15) ResetLearning();

        double aiAdj = 1.0;
        if (value == 1) aiAdj -= Player.CompareStrength() * 0.10;
        else if (value == -1) aiAdj += Player.CompareStrength() * 0.10;
        aiAdj = Math.Max(aiAdj, 0.0);
        mem1 *= aiAdj;
        _rateClass = (int)mem1;
        _rateCallFlag = true;
    }

    /// <summary>レートを確定する（旧 APSN_CalAIrate）。保存のたびに呼ばれる。</summary>
    public void CalculateRate()
    {
        if (!_rateCallFlag) return;
        int rateDiv = (OldRate - 1000) / 300;
        int result = OldRate + _rateClass;
        NewRate = Math.Clamp(result, 700, 3000);
        if (NewRate > 1000)
        {
            if ((OldRate - 1000) % 300 != 299 && _rateClass > 0 && (NewRate - 1000) / 300 != rateDiv)
            {
                rateDiv = (NewRate - 1000) / 300;
                NewRate = 1000 + 300 * rateDiv - 1;
            }
            else if ((OldRate - 1000) % 300 != 0 && _rateClass < 0 && (NewRate - 1000) / 300 != rateDiv)
            {
                NewRate = 1000 + 300 * rateDiv;
            }
        }
        if (NewRate > MaxRate) MaxRate = NewRate;
        if (Rate >= 1000)
        {
            int index = (Rate - 1000) / 100;
            if (index < Decide.Length && Decide[index] < 20) Decide[index]++;
        }
    }

    private void SearchMaxDecide()
    {
        if (_maxDecideSearched) return;
        for (int i = Decide.Length - 1; i >= 0; i--)
        {
            if (Decide[i] > _maxDecideValue && Decide[i] > 0)
            {
                _maxDecideId = i;
                _maxDecideValue = Decide[i];
            }
        }
        _maxDecideSearched = true;
    }

    public int MaxDecideId { get { SearchMaxDecide(); return _maxDecideId; } }
    public int MaxDecideValue { get { SearchMaxDecide(); return _maxDecideValue; } }
    public int MaxDecideRate { get { SearchMaxDecide(); return 1000 + _maxDecideId * 100; } }
    public int MaxDecideRank => MaxDecideRate >= 1000 ? (MaxDecideRate - 1000) / 300 + 1 : 0;
    public int MaxDecideRankDiv => MaxDecideRate >= 1000 ? (MaxDecideRate - 1000) % 300 / 100 + 1 : 0;
}
