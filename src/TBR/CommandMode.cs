using System.Diagnostics;
using System.Text;

namespace TBR;

/// <summary>旧 tb_config のコマンドモード Ver1.1.0。</summary>
public sealed class CommandMode
{
    private readonly ConsoleIo _io;
    private int _distributionFrequency = -1;

    public CommandMode(ConsoleIo io) => _io = io;

    public void Run(SaveState state, EnemyAi ai, SaveRepository saves)
    {
        DrawLine();
        _io.WriteLine("\nコマンドモード起動. Ver1.1.0");
        _io.WriteLine("\"Help\"コマンドを使用することで、できることが確認できます\n");
        while (true)
        {
            _io.Write("コマンドを入力->");
            string? line = _io.ReadLine();
            if (line is null) break; // 旧版はEOFで無限ループ。終了に変更
            var watch = Stopwatch.StartNew();
            string command = line.ToUpperInvariant();
            bool exit = false;
            switch (command)
            {
                case "HELLO":
                    _io.WriteLine("Hello World!!");
                    break;
                case "EXIT":
                    _io.WriteLine("Bye!!");
                    exit = true;
                    break;
                case "SHOWAIRATE":
                    _io.WriteLine($"あなたのAIrateは {ai.Rate} です");
                    break;
                case "REMOVEDATA":
                    saves.DeleteSaveFiles();
                    throw new GameExitException(1);
                case "CHANGEPLAYERNAME":
                    while (true)
                    {
                        _io.Write("新しい名前を入力->");
                        string name = _io.ReadLine() ?? "";
                        if (Encoding.UTF8.GetByteCount(name) <= 6)
                        {
                            state.NamePadded = SaveRepository.PadName(name);
                            break;
                        }
                    }
                    watch.Restart();
                    _io.WriteLine($"{state.NamePadded} で登録されました");
                    break;
                case "HELP":
                    _io.SetColor(GameColor.Cyan);
                    _io.WriteLine("\nコマンド名\t\t | 詳細");
                    _io.SetColor(GameColor.Clear);
                    _io.WriteLine("Hello\t\t\t | コンピュータに挨拶します");
                    _io.WriteLine("Exit\t\t\t | コマンドモードを終了します");
                    _io.WriteLine("ShowAIrate\t\t | AIrateを表示します");
                    _io.WriteLine("RemoveData\t\t | ゲームデータを削除します");
                    _io.WriteLine("ChangePlayerName\t | プレイヤー名を変更します");
                    _io.WriteLine("ShowInfo\t\t | ゲーム情報を表示します");
                    _io.WriteLine("UnlockDeveloper\t\t | アンロックキーを入力して開発者モードをアクティブにします");
                    _io.WriteLine("ShowRankDistribution\t | あなたのランク分布を表示します");
                    _io.WriteLine("SetDistributionFrequency | ランクの最大頻度表示を変更します  \"ShowRankDistribution\"");
                    _io.WriteLine("ShowMaxRate\t\t | あなたの最大到達AIrateを表示します");
                    _io.WriteLine("Reboot\t\t\t | ゲームを再起動します");
                    _io.WriteLine("ShowCPachN\t\t | コマンドモードの変更パッチノートを表示します");
                    break;
                case "SHOWINFO":
                    _io.WriteLine($"Game Version: {SaveState.Version}");
                    _io.WriteLine("Command mode Version: 1.1.0");
                    break;
                case "UNLOCKDEVELOPER":
                    if (!state.Unlocked)
                    {
                        _io.Write("Enter your unlock key->");
                        string key = _io.ReadLine() ?? "";
                        watch.Restart();
                        if (ConsoleIo.ParseAtoi(key) == unchecked((int)state.UnlockKey))
                        {
                            state.Unlocked = true;
                            _io.WriteLine("Developer mode self->unlocked");
                        }
                        else
                        {
                            _io.WriteLine("Wrong unlock key");
                        }
                    }
                    else
                    {
                        _io.WriteLine("You are already self->unlocked developer mode");
                    }
                    break;
                case "SHOWRANKDISTRIBUTION":
                    if (_distributionFrequency < 0) _distributionFrequency = ai.MaxDecideValue;
                    _io.WriteLine($"最大 {ai.MaxDecideValue} 回");
                    _io.WriteLine($"{_distributionFrequency} 以下の頻度を表示");
                    _io.WriteLine("*それぞれのランクには壁が存在します");
                    for (int i = 0; i < ai.Decide.Length; i++)
                    {
                        for (int j = 1; j <= 10; j++)
                        {
                            double ratio = _distributionFrequency == 0
                                ? 0
                                : ai.Decide[i] / (double)_distributionFrequency * 10.0;
                            _io.SetColor(j <= ratio ? GameColor.Green : GameColor.Clear);
                            _io.Write("━━");
                        }
                        _io.SetColor(GameColor.Clear);
                        string rankName = GameText.RankNames[Math.Min(i / 3 + 1, 7)];
                        if (i >= 20)
                            _io.Write($"\t<-- {1000 + 100 * i}\t{rankName}  div{i % 3 + 1}");
                        else
                            _io.Write($"\t<-- {1000 + 100 * i} - {1000 + 100 * (i + 1) - 1}\t{rankName}  div{i % 3 + 1}");
                        if (ai.MaxDecideId == i)
                        {
                            _io.SetColor(GameColor.Yellow);
                            _io.Write(" <--you");
                            _io.SetColor(GameColor.Clear);
                        }
                        _io.WriteLine();
                    }
                    break;
                case "SETDISTRIBUTIONFREQUENCY":
                    if (_distributionFrequency < 0) _distributionFrequency = ai.MaxDecideValue;
                    _io.WriteLine($"現在の頻度表示は {_distributionFrequency} です");
                    _io.Write("表示したい頻度を入力してください->");
                    _distributionFrequency = _io.ReadNumber();
                    watch.Restart();
                    _io.WriteLine($"{_distributionFrequency} に頻度を設定しました");
                    break;
                case "SHOWMAXRATE":
                    _io.WriteLine($"あなたの最大AIrateは {ai.MaxRate} です");
                    break;
                case "REBOOT":
                    throw new GameExitException(1);
                case "SHOWCPACHN":
                    _io.SetColor(GameColor.Cyan);
                    _io.WriteLine("\nVer 1.1.0");
                    _io.SetColor(GameColor.Clear);
                    _io.WriteLine("・表示言語を日本語に変更");
                    _io.WriteLine("・\"ShowCPachN\"コマンドを追加");
                    _io.WriteLine();
                    break;
                default:
                    _io.WriteLine("不明なコマンド");
                    break;
            }
            _io.WriteLine($"({watch.ElapsedMilliseconds}ms)");
            _io.WriteLine();
            if (exit) break;
        }
        DrawLine();
    }

    private void DrawLine() => _io.WriteLine("--------------------------------------");
}
