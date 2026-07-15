using System;
using Avalonia;

namespace SongStarter
{
  internal class Program
  {
    // No arguments: launch the UI.
    // With arguments: headless CLI mode — SongStarter <outputDir> [seed]
    [STAThread]
    public static void Main(string[] args)
    {
      if (args.Length > 0)
      {
        RunCli(args);
        return;
      }
      BuildAvaloniaApp().StartWithClassicDesktopLifetime(args);
    }

    static void RunCli(string[] args)
    {
      var options = new SongOptions();
      if (args.Length > 1) options.Seed = int.Parse(args[1]);

      var files = SongBuilder.Build(options, args[0], true, true);
      foreach (string f in files)
        Console.WriteLine("Wrote " + f);

      Console.WriteLine();
      Console.WriteLine("Disco Night — " + options.Bpm + " BPM, A minor, 65 bars (~2:12). Seed " + options.Seed + ".");
      Console.WriteLine("Drag the stems onto separate channels in FL Studio, or import DiscoNight_Full.mid.");
    }

    // Avalonia configuration, don't remove; also used by the visual designer.
    public static AppBuilder BuildAvaloniaApp()
      => AppBuilder.Configure<App>()
        .UsePlatformDetect()
        .WithInterFont()
        .LogToTrace();
  }
}
