namespace TBR;

public enum GameColor { Black, Red, Green, Yellow, Blue, Magenta, Cyan, White, Clear }

/// <summary>コンソール入出力の抽象化。テストでは文字列入出力に差し替える。</summary>
public sealed class ConsoleIo
{
    private readonly TextReader _input;
    private readonly TextWriter _output;
    private readonly bool _useColor;
    private readonly bool _useDelay;

    public ConsoleIo(TextReader? input = null, TextWriter? output = null, bool useColor = true, bool useDelay = true)
    {
        _input = input ?? Console.In;
        _output = output ?? Console.Out;
        _useColor = useColor && output is null && !Console.IsOutputRedirected;
        _useDelay = useDelay;
    }

    public void Write(string text) => _output.Write(text);
    public void WriteLine(string text = "") => _output.WriteLine(text);

    public string? ReadLine() => _input.ReadLine();

    /// <summary>旧 connum(): 行を読み atoi 相当。EOF・非数値は0。</summary>
    public int ReadNumber()
    {
        string? line = ReadLine();
        if (line is null) return 0;
        return ParseAtoi(line);
    }

    /// <summary>旧 connum_int16(): 先頭が数字の行が来るまで読み、その1桁を返す。EOFは0。</summary>
    public int ReadDigit()
    {
        while (true)
        {
            string? line = ReadLine();
            if (line is null) return 0;
            if (line.Length > 0 && line[0] >= '0' && line[0] <= '9') return line[0] - '0';
        }
    }

    public static int ParseAtoi(string text)
    {
        int i = 0;
        while (i < text.Length && char.IsWhiteSpace(text[i])) i++;
        int sign = 1;
        if (i < text.Length && (text[i] == '+' || text[i] == '-'))
        {
            if (text[i] == '-') sign = -1;
            i++;
        }
        long value = 0;
        bool any = false;
        while (i < text.Length && text[i] >= '0' && text[i] <= '9')
        {
            value = value * 10 + (text[i] - '0');
            any = true;
            i++;
        }
        if (!any) return 0;
        return (int)(sign * value);
    }

    public void StartWait()
    {
        while (true)
        {
            Write("1を入力してください:");
            string? line = ReadLine();
            if (line is null) throw new GameExitException(1); // 旧版はEOFで無限ループ。終了に変更
            if (ParseAtoi(line) == 1) return;
        }
    }

    public void Delay(int milliseconds)
    {
        if (_useDelay && milliseconds > 0) Thread.Sleep(milliseconds);
    }

    public void SetColor(GameColor color)
    {
        if (!_useColor) return;
        try
        {
            Console.ForegroundColor = color switch
            {
                GameColor.Black => ConsoleColor.DarkGray,
                GameColor.Red => ConsoleColor.Red,
                GameColor.Green => ConsoleColor.Green,
                GameColor.Yellow => ConsoleColor.Yellow,
                GameColor.Blue => ConsoleColor.Blue,
                GameColor.Magenta => ConsoleColor.Magenta,
                GameColor.Cyan => ConsoleColor.Cyan,
                GameColor.White => ConsoleColor.White,
                _ => ConsoleColor.Gray,
            };
        }
        catch (IOException) { /* 色が使えない環境では無視 */ }
    }
}

public sealed class GameExitException : Exception
{
    public int ExitCode { get; }
    public GameExitException(int exitCode) => ExitCode = exitCode;
}
