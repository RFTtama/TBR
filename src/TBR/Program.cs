using System.Text;

namespace TBR;

internal static class Program
{
    private static int Main()
    {
        try { Console.OutputEncoding = Encoding.UTF8; } catch (IOException) { }
        try { Console.InputEncoding = Encoding.UTF8; } catch (IOException) { }
        var random = new GameRandom();
        random.Seed((uint)DateTimeOffset.Now.ToUnixTimeSeconds());
        var io = new ConsoleIo();
        var game = new Game(io, random, Directory.GetCurrentDirectory());
        try
        {
            game.Run();
            return 0;
        }
        catch (GameExitException ex)
        {
            return ex.ExitCode;
        }
    }
}
