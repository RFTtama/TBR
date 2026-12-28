using System.Globalization;
using System.Text;

namespace TBR;

/// <summary>
/// 旧セーブ形式 LV.tb / LV2.tb と互換の読み書き。
/// LV.tb: "TheBattle  " + 名前6バイト + " " + 数値66個（空白区切り、改行なし）
/// LV2.tb: 数値66個を unlock_key で XOR したもの（各値の後に空白）
/// </summary>
public sealed class SaveState
{
    public const int Version = 130;
    public const int NumberCount = 66;

    public string NamePadded { get; set; } = "      ";
    public string Name => NamePadded.TrimEnd(' ');
    public int Level { get; set; }
    public int Xp { get; set; }
    public int StageProgress { get; set; }
    public int Points { get; set; }
    public long ItemPacked { get; set; }
    public int Stage { get; set; }
    public int Skill { get; set; }
    public int SkillLevel { get; set; } // 旧 ac
    public int SkillPoints { get; set; } // 旧 skpt
    public ulong[,] LogAi { get; } = new ulong[4, 4];
    public int Rate { get; set; } = 1000;
    public int Dislike { get; set; }
    public int TotalBattles { get; set; }
    public int[] WinLose { get; } = new int[2];
    public int SRate { get; set; }
    public int Dominated { get; set; }
    public int[] SkillXp { get; } = new int[3];
    public int[] SkillLv { get; } = new int[3];
    public int OldVersion { get; set; } = Version;
    public uint UnlockKey { get; set; }
    public ulong FirstCont { get; set; } = 0x0001000100010001UL;
    public ulong TotalDamageDealt { get; set; }
    public int Streak { get; set; }
    public int MaxRate { get; set; }
    public bool Unlocked { get; set; }
    public int[] AiDecide { get; } = new int[21];
    public bool IsNew { get; set; }

    public int[] ItemCounts { get; } = new int[18];

    public void UnpackItems()
    {
        long value = ItemPacked;
        for (int i = 0; i < 18; i++)
        {
            ItemCounts[i] = (int)(value & 0x7);
            value >>= 3;
        }
    }

    public void PackItems()
    {
        long item = 0;
        for (int i = 17; i >= 0; i--)
        {
            item += ItemCounts[i];
            if (i != 0) item <<= 3;
        }
        ItemPacked = item;
    }

    public long[] ToNumbers(EnemyAi ai, Evaluation evaluation)
    {
        var n = new long[NumberCount];
        n[0] = Level; n[1] = Xp; n[2] = StageProgress; n[3] = Points;
        n[4] = ItemPacked; n[5] = Stage; n[6] = Skill; n[7] = SkillLevel; n[8] = SkillPoints;
        int index = 9;
        for (int a = 0; a < 4; a++)
            for (int b = 0; b < 4; b++)
                n[index++] = unchecked((long)ai.LogAi[a, b]);
        n[25] = ai.Rate;
        n[26] = Dislike;
        n[27] = evaluation.TotalBattles;
        n[28] = WinLose[0]; n[29] = WinLose[1];
        n[30] = SRate; n[31] = Dominated;
        for (int i = 0; i < 3; i++)
        {
            n[32 + i * 2] = SkillXp[i];
            n[33 + i * 2] = SkillLv[i];
        }
        n[38] = Version;
        n[39] = UnlockKey;
        n[40] = unchecked((long)ai.FirstCont);
        n[41] = unchecked((long)TotalDamageDealt);
        n[42] = ai.Streak;
        n[43] = ai.MaxRate;
        n[44] = Unlocked ? 1 : 0;
        for (int i = 0; i < 21; i++) n[45 + i] = AiDecide[i];
        return n;
    }

    public void FromNumbers(long[] n)
    {
        Level = (int)n[0]; Xp = (int)n[1]; StageProgress = (int)n[2]; Points = (int)n[3];
        ItemPacked = n[4]; Stage = (int)n[5]; Skill = (int)n[6];
        SkillLevel = (int)n[7]; SkillPoints = (int)n[8];
        int index = 9;
        for (int a = 0; a < 4; a++)
            for (int b = 0; b < 4; b++)
                LogAi[a, b] = unchecked((ulong)n[index++]);
        Rate = (int)n[25]; Dislike = (int)n[26]; TotalBattles = (int)n[27];
        WinLose[0] = (int)n[28]; WinLose[1] = (int)n[29];
        SRate = (int)n[30]; Dominated = (int)n[31];
        for (int i = 0; i < 3; i++)
        {
            SkillXp[i] = (int)n[32 + i * 2];
            SkillLv[i] = (int)n[33 + i * 2];
        }
        OldVersion = (int)n[38];
        UnlockKey = unchecked((uint)n[39]);
        FirstCont = unchecked((ulong)n[40]);
        TotalDamageDealt = unchecked((ulong)n[41]);
        Streak = (int)n[42];
        MaxRate = (int)n[43];
        Unlocked = n[44] == 1;
        // 旧 load.c は20件だけ読むため、21件目は毎回0に戻る仕様を保持する
        for (int i = 0; i < 20; i++) AiDecide[i] = (int)n[45 + i];
        AiDecide[20] = 0;
        UnpackItems();
    }
}

public sealed class SaveRepository
{
    private readonly string _directory;
    private readonly ConsoleIo _io;
    private readonly GameRandom _random;

    public SaveRepository(string directory, ConsoleIo io, GameRandom random)
    {
        _directory = directory;
        _io = io;
        _random = random;
    }

    private string LvPath => Path.Combine(_directory, "LV.tb");
    private string Lv2Path => Path.Combine(_directory, "LV2.tb");
    private string ErrorLogPath => Path.Combine(_directory, "ErrorLog.txt");

    public void ErrorOutput(string message)
    {
        _io.WriteLine($"\aError: {message}\n");
        try { File.AppendAllText(ErrorLogPath, $"Error: {message}\n\n"); }
        catch (IOException) { _io.WriteLine("Error: Log output failed"); }
        _io.StartWait();
    }

    private void FileError(Exception ex)
    {
        _io.WriteLine($"Error Num: {ex.HResult}");
        ErrorOutput(ex.Message);
        _io.StartWait();
        throw new GameExitException(-1);
    }

    /// <summary>旧 data_check() + loadGameData()。初期化が必要なら名前入力から行う。</summary>
    public SaveState Load(EnemyAi ai, Evaluation evaluation)
    {
        var state = new SaveState();
        _io.WriteLine("セーブデータのチェックをします。");
        _io.Delay(300);
        byte[] existing;
        try
        {
            if (!File.Exists(LvPath)) File.WriteAllBytes(LvPath, Array.Empty<byte>());
            existing = File.ReadAllBytes(LvPath);
        }
        catch (IOException ex) { FileError(ex); throw; }

        string header = existing.Length >= 9 ? Encoding.ASCII.GetString(existing, 0, 9) : "";
        if (header == "TheBattle")
        {
            _io.WriteLine("セーブデータが見つかりました。");
        }
        else
        {
            _io.Write("\aセーブデータが無い可能性があります。\nセーブデータを初期化します。");
            state.IsNew = true;
            ai.IsNew = true;
            while (true)
            {
                _io.WriteLine("キャラクターの名前は何ですか？ 6文字以内で入力してください。(全角3文字)");
                string? name = _io.ReadLine() ?? "";
                if (Encoding.UTF8.GetByteCount(name) <= 6)
                {
                    state.NamePadded = PadName(name);
                    break;
                }
            }
            state.UnlockKey = (uint)(_random.Next(0x7ffffffe) + 1);
            state.OldVersion = SaveState.Version;
            _io.StartWait();
            Save(state, ai, evaluation);
        }

        long[] numbers;
        try
        {
            byte[] bytes = File.ReadAllBytes(LvPath);
            state.NamePadded = bytes.Length >= 17
                ? Encoding.UTF8.GetString(bytes, 11, 6)
                : PadName("");
            string text = bytes.Length > 18 ? Encoding.ASCII.GetString(bytes, 18, bytes.Length - 18) : "";
            numbers = ParseNumbers(text);
        }
        catch (IOException ex) { FileError(ex); throw; }

        state.FromNumbers(numbers);
        ai.LoadFrom(state);
        evaluation.TotalBattles = state.TotalBattles;

        if (state.OldVersion < 110)
        {
            _io.WriteLine("\nゲームのバージョンが新しくなりました\n");
            _io.WriteLine("データをリセットします");
            DeleteSaveFiles();
            _io.StartWait();
            throw new GameExitException(1);
        }
        if (state.OldVersion > SaveState.Version)
        {
            _io.SetColor(GameColor.Red);
            _io.WriteLine("\a\nセーブデータとゲームデータのバージョンが違います");
            _io.WriteLine("互換性が確認できないためゲームの起動を中止します");
            ErrorOutput("Unavailable game version");
            _io.StartWait();
            _io.SetColor(GameColor.Clear);
            throw new GameExitException(1);
        }

        int errors = VerifyMirror(numbers, state.UnlockKey);
        if (errors > 0)
        {
            _io.WriteLine($"エラー数:{errors}\n");
            _io.WriteLine("エラーが発生したためデータをリセットします");
            DeleteSaveFiles();
            _io.StartWait();
            throw new GameExitException(1);
        }
        return state;
    }

    private int VerifyMirror(long[] numbers, uint unlockKey)
    {
        _io.WriteLine("データの整合性を確認します…");
        int errors = 0;
        if (unlockKey == 0)
        {
            ErrorOutput("Unknown cipher key");
            errors++;
        }
        long[] mirror;
        try
        {
            if (!File.Exists(Lv2Path)) File.WriteAllBytes(Lv2Path, Array.Empty<byte>());
            mirror = ParseNumbers(File.ReadAllText(Lv2Path, Encoding.ASCII));
        }
        catch (IOException ex) { FileError(ex); throw; }
        for (int i = 0; i < numbers.Length; i++)
        {
            long expected = i < mirror.Length ? mirror[i] ^ unlockKey : 0;
            if (numbers[i] != expected)
            {
                ErrorOutput("Mismatch data");
                errors++;
            }
        }
        return errors;
    }

    public void Save(SaveState state, EnemyAi ai, Evaluation evaluation)
    {
        ai.CalculateRate();
        long[] numbers = state.ToNumbers(ai, evaluation);
        int errors = 0;
        try
        {
            using (var stream = new FileStream(LvPath, FileMode.Create, FileAccess.Write))
            {
                byte[] head = Encoding.ASCII.GetBytes("TheBattle  ");
                stream.Write(head, 0, head.Length);
                byte[] nameBytes = NameBytes(state.NamePadded);
                stream.Write(nameBytes, 0, nameBytes.Length);
                byte[] body = Encoding.ASCII.GetBytes(
                    " " + string.Join(" ", numbers.Select(n => n.ToString(CultureInfo.InvariantCulture))));
                stream.Write(body, 0, body.Length);
            }
            _io.SetColor(GameColor.Red);
            if (state.UnlockKey == 0)
            {
                ErrorOutput("Unknown cipher key");
                errors++;
            }
            string mirror = string.Concat(numbers.Select(n =>
                (n ^ state.UnlockKey).ToString(CultureInfo.InvariantCulture) + " "));
            File.WriteAllText(Lv2Path, mirror, Encoding.ASCII);
        }
        catch (IOException ex) { FileError(ex); }
        _io.SetColor(GameColor.Clear);
        if (errors > 0)
        {
            _io.WriteLine("エラーが発生したためデータをリセットします");
            DeleteSaveFiles();
            _io.StartWait();
            throw new GameExitException(1);
        }
    }

    public void DeleteSaveFiles()
    {
        try { File.Delete(LvPath); } catch (IOException) { }
        try { File.Delete(Lv2Path); } catch (IOException) { }
    }

    public static string PadName(string name)
    {
        byte[] bytes = Encoding.UTF8.GetBytes(name);
        if (bytes.Length > 6) bytes = bytes.Take(6).ToArray();
        return Encoding.UTF8.GetString(bytes).PadRight(6 - (bytes.Length - Encoding.UTF8.GetString(bytes).Length), ' ');
    }

    private static byte[] NameBytes(string padded)
    {
        byte[] bytes = Encoding.UTF8.GetBytes(padded);
        var result = new byte[6];
        Array.Fill(result, (byte)' ');
        Array.Copy(bytes, result, Math.Min(6, bytes.Length));
        return result;
    }

    public static long[] ParseNumbers(string text)
    {
        var result = new long[SaveState.NumberCount];
        string[] parts = text.Split(new[] { ' ', '\t', '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries);
        for (int i = 0; i < Math.Min(parts.Length, result.Length); i++)
        {
            long.TryParse(parts[i], NumberStyles.Integer, CultureInfo.InvariantCulture, out result[i]);
        }
        return result;
    }
}
