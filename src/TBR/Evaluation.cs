namespace TBR;

/// <summary>旧 DifferentManager。支配・執念・演出の評価。</summary>
public sealed class Evaluation
{
    public int TotalBattles { get; set; }
    public int E1 { get; } = 700;
    public int E2 { get; } = 90;
    public int E3 { get; } = 250;
    public float Dominate { get; private set; }
    public float Tenacity { get; set; }
    public int PerformPoints { get; private set; }
    public float Data0 { get; set; }
    private readonly int[] _data1To3 = { 1, 1, 1000 };

    public void AddPerform(int value)
    {
        PerformPoints += value;
        if (PerformPoints < 0) PerformPoints = 0;
    }

    public void SetData(int tag) => _data1To3[tag - 1]++;

    public void Calculate()
    {
        Data0 = (float)_data1To3[0] / _data1To3[1];
        Data0 *= _data1To3[2];
        Dominate = Data0;
    }

    public float TrueDominate => Dominate > 1000 ? Dominate - 1000 : 0;

    public float Percent(int tag) => tag switch
    {
        0 => TrueDominate / E1,
        1 => Tenacity / E2,
        2 => (float)PerformPoints / E3,
        _ => 0,
    };
}

public static class RankCalculator
{
    public const int XpPerLevelUnit = 700;
    private static readonly double[] Bonus = { 0.6, 1.0, 1.4, 1.8, 2.2, 2.6, 3.0, 3.4 };

    public static int LevelFromXp(int xp)
    {
        int level = 1;
        while (xp >= level * XpPerLevelUnit)
        {
            xp -= level * XpPerLevelUnit;
            level++;
        }
        return level;
    }

    /// <summary>旧 rank() のランク番号。3100以上で配列外になる旧不具合は7に丸める。</summary>
    public static int RankIndex(int rate)
    {
        int n = 0;
        for (int i = 1000; i <= 3100; i += 300, n++)
        {
            if (rate < i) break;
        }
        return Math.Min(n, 7);
    }

    public static int RankDiv(int rate)
    {
        int div = 0, n = 0;
        for (int i = 1000; i <= 2800; i += 300, n++)
        {
            if (rate < i) break;
        }
        for (int sample = 999 + (n - 1) * 300; sample < rate; sample += 100) div++;
        return div;
    }

    public static double BonusRate(int rate) => Bonus[RankIndex(rate)];
}
