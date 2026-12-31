using System.Text;
using System.Text.Encodings.Web;
using System.Text.Json;

namespace TBR;

/// <summary>
/// Version 200 のセーブデータ。旧形式（LV.tb / LV2.tb）とは互換性を持たず、
/// カレントディレクトリの save.json に JSON で保存する。
/// </summary>
public sealed class SaveState
{
    public const int Version = 200;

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
}

public sealed class SaveRepository
{
    public const string FileName = "save.json";

    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        PropertyNamingPolicy = JsonNamingPolicy.CamelCase,
        PropertyNameCaseInsensitive = true,
        WriteIndented = true,
        Encoder = JavaScriptEncoder.UnsafeRelaxedJsonEscaping,
        AllowTrailingCommas = true,
        ReadCommentHandling = JsonCommentHandling.Skip,
    };

    private readonly string _directory;
    private readonly ConsoleIo _io;
    private readonly GameRandom _random;

    public SaveRepository(string directory, ConsoleIo io, GameRandom random)
    {
        _directory = directory;
        _io = io;
        _random = random;
    }

    private string SavePath => Path.Combine(_directory, FileName);
    private string TempPath => SavePath + ".tmp";
    private string ErrorLogPath => Path.Combine(_directory, "ErrorLog.txt");

    public void ErrorOutput(string message)
    {
        _io.WriteLine($"\aError: {message}\n");
        try { File.AppendAllText(ErrorLogPath, $"Error: {message}\n\n"); }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            _io.WriteLine("Error: Log output failed");
        }
        _io.StartWait();
    }

    private void FileError(Exception ex)
    {
        _io.WriteLine($"Error Num: {ex.HResult}");
        ErrorOutput(ex.Message);
        throw new GameExitException(-1);
    }

    /// <summary>
    /// save.json を読み込む。無ければ名前入力から初期化する。
    /// 旧形式の LV.tb / LV2.tb は読まない。
    /// </summary>
    public SaveState Load(EnemyAi ai, Evaluation evaluation)
    {
        var state = new SaveState();
        _io.WriteLine("セーブデータのチェックをします。");
        _io.Delay(300);

        if (!File.Exists(SavePath))
        {
            InitializeNewSave(state, ai, evaluation);
        }
        else
        {
            _io.WriteLine("セーブデータが見つかりました。");
        }

        SaveFile data = ReadSaveFile();
        if (data.Version < SaveState.Version)
        {
            _io.WriteLine("\nゲームのバージョンが新しくなりました\n");
            _io.WriteLine("データをリセットします");
            DeleteSaveFile();
            _io.StartWait();
            throw new GameExitException(1);
        }
        if (data.Version > SaveState.Version)
        {
            _io.SetColor(GameColor.Red);
            _io.WriteLine("\a\nセーブデータとゲームデータのバージョンが違います");
            _io.WriteLine("互換性が確認できないためゲームの起動を中止します");
            _io.SetColor(GameColor.Clear);
            ErrorOutput("Unavailable game version");
            throw new GameExitException(1);
        }
        if (!IsValid(data))
        {
            ResetCorruptSave();
        }

        Apply(data, state);
        ai.LoadFrom(state);
        evaluation.TotalBattles = state.TotalBattles;
        return state;
    }

    private void InitializeNewSave(SaveState state, EnemyAi ai, Evaluation evaluation)
    {
        _io.Write("\aセーブデータが無い可能性があります。\nセーブデータを初期化します。");
        state.IsNew = true;
        ai.IsNew = true;
        while (true)
        {
            _io.WriteLine("キャラクターの名前は何ですか？ 6文字以内で入力してください。(全角3文字)");
            string name = _io.ReadLine() ?? "";
            if (Encoding.UTF8.GetByteCount(name) <= 6)
            {
                state.NamePadded = PadName(name);
                break;
            }
        }
        state.UnlockKey = (uint)(_random.Next(0x7ffffffe) + 1);
        _io.StartWait();
        Save(state, ai, evaluation);
    }

    private SaveFile ReadSaveFile()
    {
        try
        {
            string json = File.ReadAllText(SavePath, Encoding.UTF8);
            SaveFile? data = JsonSerializer.Deserialize<SaveFile>(json, JsonOptions);
            if (data is null) ResetCorruptSave();
            return data!;
        }
        catch (JsonException)
        {
            ResetCorruptSave();
            throw; // ResetCorruptSave は必ず例外を投げる
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            FileError(ex);
            throw; // FileError は必ず例外を投げる
        }
    }

    private void ResetCorruptSave()
    {
        _io.WriteLine("セーブデータが壊れているためデータをリセットします");
        DeleteSaveFile();
        _io.StartWait();
        throw new GameExitException(1);
    }

    public void Save(SaveState state, EnemyAi ai, Evaluation evaluation)
    {
        ai.CalculateRate();
        state.PackItems();

        // アイテム数は旧形式と同じく3bit詰め込み後の値に正規化して保存する
        var normalizedItems = new SaveState { ItemPacked = state.ItemPacked };
        normalizedItems.UnpackItems();

        var data = new SaveFile
        {
            Version = SaveState.Version,
            Name = state.Name,
            Level = state.Level,
            Xp = state.Xp,
            StageProgress = state.StageProgress,
            Points = state.Points,
            ItemCounts = normalizedItems.ItemCounts,
            Stage = state.Stage,
            Skill = state.Skill,
            SkillLevel = state.SkillLevel,
            SkillPoints = state.SkillPoints,
            AiLog = ToJaggedArray(ai.LogAi),
            AiRate = ai.Rate,
            Dislike = state.Dislike,
            TotalBattles = evaluation.TotalBattles,
            WinLose = (int[])state.WinLose.Clone(),
            SRate = state.SRate,
            Dominated = state.Dominated,
            SkillXp = (int[])state.SkillXp.Clone(),
            SkillLv = (int[])state.SkillLv.Clone(),
            UnlockKey = state.UnlockKey,
            AiFirstCont = ai.FirstCont,
            TotalDamageDealt = state.TotalDamageDealt,
            AiStreak = ai.Streak,
            AiMaxRate = ai.MaxRate,
            Unlocked = state.Unlocked,
            AiDecide = (int[])state.AiDecide.Clone(),
        };

        try
        {
            string json = JsonSerializer.Serialize(data, JsonOptions);
            File.WriteAllText(TempPath, json + "\n", Encoding.UTF8);
            File.Move(TempPath, SavePath, overwrite: true);
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            FileError(ex);
        }
    }

    public void DeleteSaveFile()
    {
        try { File.Delete(SavePath); }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException) { }
        try { File.Delete(TempPath); }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException) { }
    }

    public static string PadName(string name)
    {
        byte[] bytes = Encoding.UTF8.GetBytes(name);
        if (bytes.Length > 6) bytes = bytes.Take(6).ToArray();
        return Encoding.UTF8.GetString(bytes).PadRight(6 - (bytes.Length - Encoding.UTF8.GetString(bytes).Length), ' ');
    }

    private static bool IsValid(SaveFile data)
    {
        return data.Name is not null
            && Encoding.UTF8.GetByteCount(data.Name) <= 6
            && data.UnlockKey != 0
            && data.ItemCounts is { Length: 18 }
            && data.ItemCounts.All(count => count is >= 0 and <= 7)
            && data.AiLog is { Length: 4 }
            && data.AiLog.All(row => row is { Length: 4 })
            && data.WinLose is { Length: 2 }
            && data.SkillXp is { Length: 3 }
            && data.SkillLv is { Length: 3 }
            && data.AiDecide is { Length: 21 };
    }

    private static void Apply(SaveFile data, SaveState state)
    {
        state.NamePadded = PadName(data.Name);
        state.Level = data.Level;
        state.Xp = data.Xp;
        state.StageProgress = data.StageProgress;
        state.Points = data.Points;
        Array.Copy(data.ItemCounts, state.ItemCounts, state.ItemCounts.Length);
        state.PackItems();
        state.Stage = data.Stage;
        state.Skill = data.Skill;
        state.SkillLevel = data.SkillLevel;
        state.SkillPoints = data.SkillPoints;
        for (int a = 0; a < 4; a++)
            for (int b = 0; b < 4; b++)
                state.LogAi[a, b] = data.AiLog[a][b];
        state.Rate = data.AiRate;
        state.Dislike = data.Dislike;
        state.TotalBattles = data.TotalBattles;
        Array.Copy(data.WinLose, state.WinLose, state.WinLose.Length);
        state.SRate = data.SRate;
        state.Dominated = data.Dominated;
        Array.Copy(data.SkillXp, state.SkillXp, state.SkillXp.Length);
        Array.Copy(data.SkillLv, state.SkillLv, state.SkillLv.Length);
        state.UnlockKey = data.UnlockKey;
        state.FirstCont = data.AiFirstCont;
        state.TotalDamageDealt = data.TotalDamageDealt;
        state.Streak = data.AiStreak;
        state.MaxRate = data.AiMaxRate;
        state.Unlocked = data.Unlocked;
        // 旧形式では21件目が毎回0に戻る仕様だったため、その挙動を維持する
        Array.Copy(data.AiDecide, state.AiDecide, 20);
        state.AiDecide[20] = 0;
    }

    private static ulong[][] ToJaggedArray(ulong[,] values)
    {
        var result = new ulong[4][];
        for (int a = 0; a < 4; a++)
        {
            result[a] = new ulong[4];
            for (int b = 0; b < 4; b++)
                result[a][b] = values[a, b];
        }
        return result;
    }

    /// <summary>save.json のスキーマ。プロパティ名は camelCase で出力される。</summary>
    private sealed class SaveFile
    {
        public required int Version { get; set; }
        public required string Name { get; set; }
        public required int Level { get; set; }
        public required int Xp { get; set; }
        public required int StageProgress { get; set; }
        public required int Points { get; set; }
        public required int[] ItemCounts { get; set; }
        public required int Stage { get; set; }
        public required int Skill { get; set; }
        public required int SkillLevel { get; set; }
        public required int SkillPoints { get; set; }
        public required ulong[][] AiLog { get; set; }
        public required int AiRate { get; set; }
        public required int Dislike { get; set; }
        public required int TotalBattles { get; set; }
        public required int[] WinLose { get; set; }
        public required int SRate { get; set; }
        public required int Dominated { get; set; }
        public required int[] SkillXp { get; set; }
        public required int[] SkillLv { get; set; }
        public required uint UnlockKey { get; set; }
        public required ulong AiFirstCont { get; set; }
        public required ulong TotalDamageDealt { get; set; }
        public required int AiStreak { get; set; }
        public required int AiMaxRate { get; set; }
        public required bool Unlocked { get; set; }
        public required int[] AiDecide { get; set; }
    }
}
