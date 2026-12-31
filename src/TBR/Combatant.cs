namespace TBR;

/// <summary>旧 Data 構造体。プレイヤーと敵で共通の戦闘ステータス。</summary>
public sealed class Combatant
{
    public const int PlusNum = 5;
    public const int BoostNum = 2;
    public const int MaxBoost = 10;
    public const int MaxDamageCap = 200;
    public const double NormalMagn = 1.0;
    public const double SpecialMagn = 1.25;

    private static readonly float[,] SkillStrength =
    {
        { 0, 4, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 5, 4, 4, 5, 5, 7, 3, 7, 5, 7, 7 },
    };

    private readonly GameRandom _random;
    private readonly Func<int> _skillLevel; // 旧グローバル ac

    public Combatant(int identify, GameRandom random, Func<int> skillLevel)
    {
        Identify = identify;
        _random = random;
        _skillLevel = skillLevel;
    }

    public int Identify { get; }
    public Combatant Companion { get; set; } = null!;

    public int Hp { get; set; } = 1000;
    public int MaxHp { get; private set; } = 10000;
    private int _at = 50;
    public int At
    {
        get => _at;
        set => _at = value <= 0 ? 1 : value;
    }
    public int PlusAt { get; private set; }
    public int BoostAt { get; private set; }
    public int Avoid { get; set; } = 1;
    public int AvoidCnt { get; private set; } = 1;
    public bool DmgBoost { get; set; }
    public bool Shield { get; set; }
    public bool Revenge { get; set; }
    private int _shieldNum;
    public int ShieldNum
    {
        get => _shieldNum;
        set => _shieldNum = Math.Clamp(value, 0, 10000);
    }
    public int Skill { get; set; }
    public bool SkillEnabled { get; set; } = true;
    public double DmgPer { get; private set; } = 100;
    public double DmgPerBef { get; private set; }
    public short SpDmgPer { get; set; }
    private short _critPer = 100;
    public short CritPer
    {
        get => _critPer;
        set => _critPer = value < 100 ? (short)100 : value;
    }
    public float Senses { get; private set; } = 2.0f;
    public float Strength { get; private set; }
    public double DmgResistance { get; private set; } = 50.0;
    public int Dmg { get; set; }
    public int CalcDmg { get; private set; }
    public bool CritFlag { get; private set; }
    public int NowPattern { get; private set; }
    public int[] PatternCount { get; } = new int[4];
    public int[] PatternDamage { get; } = new int[4];

    public int EffectiveSkill => SkillEnabled ? Skill : 0;
    public int CalcAt => At + PlusNum * (PlusAt + BoostAt);
    public int PlusAtTotal => PlusAt + BoostAt;
    public float HpPer => Hp / (float)MaxHp;

    public void SetMaxHp(int value) => MaxHp = Math.Max(1, value);
    public void ApplyHpLimit() { if (Hp > MaxHp) Hp = MaxHp; }
    public void AddPlusAt(int value) => PlusAt = Math.Max(0, PlusAt + value);
    public void SetPlusAt(int value) => PlusAt = Math.Max(0, value);
    public void AddDmgPer(double value) { DmgPerBef += value; DmgPer += value; }
    public void SetDmgPer(double value) => DmgPer = value;
    public void ResetDmgPerBef() => DmgPerBef = 0;
    public void AddCritPer(int value) => CritPer = (short)(CritPer + value);
    public void SetCritPer(int value) => CritPer = (short)value;
    public void AddDmgResistance(double value) => DmgResistance += value;
    public void SubtractDmgResistance(double value) => DmgResistance = Math.Max(1.0, DmgResistance - value);
    public void AddAvoidTurn(int value) => Avoid = Math.Max(1, Avoid + value);
    public void ResetAvoidCnt() => AvoidCnt = 0;
    public void PlusAvoidCnt() { if (++AvoidCnt > Avoid) AvoidCnt = Avoid; }

    public double AvoidPer
    {
        get
        {
            double per = 100.0;
            for (int i = 0; i < Avoid; i++) per /= 2.0;
            for (int i = 0; i < AvoidCnt; i++) per *= 2.0;
            return per;
        }
    }
    public double HealPer => AvoidPer;

    public int DamageRoll(int at)
    {
        float per = at - Hp / (float)MaxHp * at;
        return at - _random.Next((int)per);
    }

    public void Attack() => Companion.Dmg += DamageRoll((int)(CalcAt * NormalMagn));
    public void SpecialAttack() => Companion.Dmg += DamageRoll((int)(CalcAt * SpecialMagn));
    public void Reflect() => Companion.Dmg += Companion.DamageRoll((int)(Companion.At * SpecialMagn));

    public void Heal()
    {
        Dmg += -(int)(At * HealPer / 100);
        AddAvoidTurn(1);
        ResetAvoidCnt();
    }

    public void ShieldAction() { if (Shield) _shieldNum += 10; } // 旧版同様クランプなし

    public void Boost()
    {
        if (DmgBoost) BoostAt = Math.Min(MaxBoost, BoostAt + BoostNum);
    }

    public void DecrementBoost() { if (BoostAt > 0) BoostAt = 0; }

    public void Weaken()
    {
        At = 1;
        DmgBoost = false;
        Shield = false;
        ShieldNum = 0;
        DecrementBoost();
        PlusAt = 0;
        AddDmgPer(500.0);
        Avoid += 5;
        ResetAvoidCnt();
    }

    public void Crit()
    {
        float fdmg = Dmg;
        if (fdmg > 0)
        {
            fdmg *= CritPer / 100.0f;
            Dmg = (int)fdmg;
            CritFlag = true;
        }
    }

    public void RevengeAction()
    {
        if (Revenge && HpPer < 0.3f)
        {
            DmgBoost = false;
            BoostAt = 0;
            Shield = false;
            Dmg -= 10;
        }
    }

    public void CalculateDamage()
    {
        CalcDmg = Dmg;
        if (CalcDmg > 0)
        {
            CalcDmg = (int)(CalcDmg * (DmgPer + SpDmgPer) / 100);
            if (CalcDmg > MaxDamageCap && Senses > 0.0f)
            {
                CalcDmg = MaxDamageCap;
                Senses -= 1.0f;
            }
            else if (CalcDmg >= 100 && Senses > 0.0f)
            {
                Senses -= 0.2f;
            }
            if (Senses < 0.0f) Senses = 0.0f;
            if (CalcDmg <= 0) CalcDmg = 1;
            AddDmgPer(CalcDmg / DmgResistance);
            if (CritFlag)
            {
                AddDmgPer(CalcDmg / DmgResistance);
                CritFlag = false;
            }
        }
    }

    public void ApplyDamage()
    {
        if (CalcDmg > 0) PatternDamage[Companion.NowPattern] += CalcDmg;
        if (_shieldNum > 0 && CalcDmg - _shieldNum > 0 && CalcDmg > 0)
        {
            CalcDmg -= _shieldNum;
            _shieldNum = 0;
        }
        else if (_shieldNum > 0 && CalcDmg > 0)
        {
            _shieldNum -= CalcDmg;
            CalcDmg = 0;
        }
        Hp -= CalcDmg;
    }

    public void ResetDamage() { Dmg = 0; CalcDmg = 0; }

    public void PatternPlus(int pattern)
    {
        PatternCount[pattern]++;
        NowPattern = pattern;
    }

    public void CalculateStrength()
    {
        Strength = Hp / 100f;
        Strength += ShieldNum / 100;
        Strength += (At + PlusAt) / 7.5f;
        Strength += (DmgBoost ? 2 : 0) + (Shield ? 2 : 0) + (Revenge ? 3 : 0);
        Strength += GetSkillStrength(Identify, EffectiveSkill);
    }

    private float GetSkillStrength(int identify, int skillId)
    {
        float value = SkillStrength[identify, Math.Clamp(skillId, 0, 11)];
        if (identify == 0 && _skillLevel() > 4) value += 2;
        return value;
    }

    public float CompareStrength() => Strength - Companion.Strength;

    public int ExpectResult()
    {
        if (Strength > Companion.Strength + 5) return 2;
        if (Strength > Companion.Strength) return 1;
        if (Strength + 5 < Companion.Strength) return 4;
        if (Strength < Companion.Strength) return 3;
        return 0;
    }
}

/// <summary>旧 SGManage。SetMaxSG が相手側の急所倍率を変える旧仕様を保持する。</summary>
public sealed class SgManager
{
    private readonly Combatant _player;
    private readonly Combatant _enemy;
    private readonly short[] _max = new short[2];
    private readonly short[] _now = new short[2];
    private readonly bool[] _sf = new bool[2];

    public SgManager(Combatant player, Combatant enemy)
    {
        _player = player;
        _enemy = enemy;
    }

    // side: 0=プレイヤー, 1=敵
    public void SetMax(int side, short value)
    {
        _max[side] = value;
        Combatant other = side == 0 ? _enemy : _player;
        other.SetCritPer(100 + value * 5);
    }

    public short GetMax(int side) => _max[side];
    public double GetPer(int side) => _max[side] == 0 ? 0 : (double)_now[side] / _max[side];

    public bool GetSf(int side)
    {
        if (_max[side] == _now[side]) _sf[side] = true;
        return _sf[side];
    }

    public void ClearSf(int side)
    {
        _sf[side] = false;
        _now[side] = -1;
    }

    public void PlusNow(short value)
    {
        for (int i = 0; i < 2; i++)
        {
            _now[i] += value;
            if (_now[i] > _max[i]) _now[i] = _max[i];
            if (_now[i] <= -1) _now[i] = -1;
        }
    }
}
