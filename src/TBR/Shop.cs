namespace TBR;

/// <summary>旧 shopManager。購入のたびに保存する旧仕様を保持する。</summary>
public sealed class Shop
{
    private const int MysteryBoxPrice = 10000;
    private const int SkillPowerUpPrice = 100000;
    private const int MaxSkillPoints = 8000;

    private static readonly int[] Weights = { 1, 5, 5, 8, 8, 12, 12, 12, 24, 24 };
    private static readonly int[] Prices = { 40000, 50000, 36000, 40000, 30000, 25000, 32000, 16000, 16000, 14000 };
    private static readonly (string Rarity, string Flavor)[] Descriptions =
    {
        ("** Legendary **\n\a", "奇妙な力を受けて震えている。 水切りをするには手ごろな形。\n*ダメージ倍率が10%減少する。バトル中のHPが0未満になったとき、2度だけ復活できる。*"),
        ("** Epiq **\n\a", "銀色に光る血。 多分おいしくない。\n*力を増強する。取得経験値及び、取得ポイントが100%上昇する。*"),
        ("** Epiq **\n\a", "賞味期限だからまだ大丈夫…\n*回復率が20%上昇する。*"),
        ("** Super Rea **\n\a", "失った幸せの断片。\n*霞んだ記憶の出現確率がとてつもなく上昇する。*"),
        ("** Super Rea **\n\a", "復活するための薬。 ほっぺたが落ちるほどの不味さ。 \n*バトル中のHPが0未満になったとき、2度だけ復活できる。*"),
        ("** Rea **\n", "飲むと回復した気になれる薬(実は青汁)。\n*HPが50%減少した際に10%回復する。*"),
        ("** Rea **\n", "きれいな琥珀のかけら。\n*急所攻撃に必要なSGが1減る。*"),
        ("** Rea **\n", "簡易的な救急キット。\n*HPが20%以下になった時にHPを固定する。*"),
        ("** Un common **\n", "子供のごっこ遊び用キット。 …風邪薬が入ってたりする。\n*HPが10%増加する*"),
        ("** Un common **\n", "懐かしいおまじない…\n*少しの確率で1回だけ復活できるかもしれない。*"),
    };

    private readonly ConsoleIo _io;
    private readonly GameRandom _random;
    private readonly int[] _weights = (int[])Weights.Clone();

    public Shop(ConsoleIo io, GameRandom random)
    {
        _io = io;
        _random = random;
    }

    public void Run(SaveState state, Action save)
    {
        int nowItem = _random.Next(10);
        while (true)
        {
            _io.WriteLine($"point:{state.Points}");
            _io.WriteLine("***商品***");
            _io.WriteLine($"1::不思議な箱:: {MysteryBoxPrice}ポイント");
            _io.WriteLine("2::気まぐれショップ:: ??ポイント");
            bool canPowerUp = state.SkillPoints >= MaxSkillPoints + MaxSkillPoints * state.Stage
                              && state.SkillLevel >= 4;
            if (canPowerUp) _io.WriteLine("3::スキル強化");
            int choice = _io.ReadNumber();

            if (choice == 1 && state.Points >= MysteryBoxPrice)
            {
                state.Points -= MysteryBoxPrice;
                _io.Delay(1000);
                _io.Write("3\a");
                _io.Delay(1000);
                _io.Write("\r2\a");
                _io.Delay(1000);
                _io.Write("\r1\a");
                _io.Delay(1000);
                _io.WriteLine("\ropen!!\n");
                for (int i = 0; i < 10; i++)
                {
                    if (state.ItemCounts[i] >= 7) _weights[i] = 0;
                }
                int total = _weights.Sum();
                int roll = _random.Next(total);
                int cumulative = 0;
                int item = 10;
                for (int i = 0; i < 10; i++)
                {
                    cumulative += _weights[i];
                    if (roll < cumulative) { item = i; break; }
                }
                if (item >= 10)
                {
                    state.Points += 5000;
                    _io.WriteLine("全アイテムを最大個数所持していたため、返金処理を行いました");
                }
                else
                {
                    _io.Write(Descriptions[item].Rarity);
                    string prefix = item <= 4 ? "Item:" : "Text:";
                    _io.WriteLine($"{prefix}{GameText.ItemNames[item]}\n");
                    _io.WriteLine(Descriptions[item].Flavor);
                    state.ItemCounts[item]++;
                    _io.WriteLine($"所持数:{state.ItemCounts[item]:x}");
                    for (int i = 0; i < 18; i++)
                    {
                        if (state.ItemCounts[i] > 7) state.ItemCounts[i] = 7;
                    }
                }
            }
            else if (choice == 2)
            {
                _io.WriteLine($"今回のアイテム: {GameText.ItemNames[nowItem]}");
                _io.WriteLine($"価格: {Prices[nowItem]}");
                _io.WriteLine($"残りのポイント: {state.Points} 購入しますか?");
                _io.WriteLine("はい:1");
                if (_io.ReadNumber() == 1 && state.Points >= Prices[nowItem]
                    && state.ItemCounts[nowItem] < 7)
                {
                    state.Points -= Prices[nowItem];
                    state.ItemCounts[nowItem]++;
                }
            }
            else if (choice == 3 && canPowerUp)
            {
                _io.WriteLine("ポイントを消費してスキルをさらに強化します。");
                _io.Write("現在の強化費用: ");
                _io.SetColor(GameColor.Red);
                _io.WriteLine($"{(state.SkillLevel - 3) * SkillPowerUpPrice}");
                _io.SetColor(GameColor.Clear);
                _io.WriteLine("\n強化しますか?");
                _io.WriteLine("はい:1");
                if (_io.ReadNumber() == 1)
                {
                    if (state.SkillLevel >= 9)
                    {
                        _io.WriteLine("このスキルはこれ以上強化できないようです…");
                    }
                    else if (state.Points >= (state.SkillLevel - 3) * SkillPowerUpPrice)
                    {
                        state.Points -= (state.SkillLevel - 3) * SkillPowerUpPrice;
                        state.SkillLevel++;
                        _io.WriteLine("スキルレベルが1上がった!!");
                    }
                    else
                    {
                        _io.WriteLine("ポイントが足りません!!");
                    }
                }
            }
            else
            {
                return;
            }
            _io.WriteLine("\n");
            state.PackItems();
            save();
            state.UnpackItems();
        }
    }
}
