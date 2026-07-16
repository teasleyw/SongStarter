using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Platform.Storage;

namespace SongStarter
{
  public partial class MainWindow : Window
  {
    readonly Random _dice = new Random();
    List<string> _lastFiles = new List<string>();
    string _lastOutputDir;

    public MainWindow()
    {
      InitializeComponent();
      KeyBox.ItemsSource = SongBuilder.Keys;
      KeyBox.SelectedIndex = 0;
      OutputBox.Text = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),
        "Music", "SongStarter", "DiscoNight");
      StatusText.Text = "Pick a key and tempo, then hit Generate.";
    }

    void OnRandomSeed(object sender, RoutedEventArgs e)
    {
      SeedBox.Value = _dice.Next(0, 1000000);
    }

    async void OnBrowse(object sender, RoutedEventArgs e)
    {
      var picks = await StorageProvider.OpenFolderPickerAsync(new FolderPickerOpenOptions
      {
        Title = "Choose output folder",
        AllowMultiple = false
      });
      if (picks.Count > 0)
        OutputBox.Text = picks[0].Path.LocalPath;
    }

    void OnGenerate(object sender, RoutedEventArgs e)
    {
      try
      {
        var key = (SongBuilder.KeyChoice)KeyBox.SelectedItem ?? SongBuilder.Keys[0];
        var options = new SongOptions
        {
          Seed = (int)(SeedBox.Value ?? 42),
          Bpm = (double)(BpmBox.Value ?? 118),
          Transpose = key.Transpose,
          LoopMode = LoopRadio.IsChecked == true
        };
        string outDir = string.IsNullOrWhiteSpace(OutputBox.Text)
          ? Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Music", "SongStarter")
          : OutputBox.Text;

        _lastFiles = SongBuilder.Build(options, outDir,
          StemsCheck.IsChecked == true, CombinedCheck.IsChecked == true);
        _lastOutputDir = outDir;

        FileList.ItemsSource = _lastFiles.Select(Path.GetFileName).ToList();
        FinderButton.IsEnabled = _lastFiles.Count > 0;
        StatusText.Text = string.Format(
          "Wrote {0} file(s) — {1} in {2} at {3:0} BPM, seed {4}.",
          _lastFiles.Count,
          options.LoopMode ? "4-bar disco loop" : "Disco Night (full song)",
          key.Name, options.Bpm, options.Seed);
      }
      catch (Exception ex)
      {
        StatusText.Text = "Error: " + ex.Message;
      }
    }

    async void OnFileDrag(object sender, PointerPressedEventArgs e)
    {
      var border = sender as Border;
      if (border == null || _lastFiles.Count == 0) return;
      string name = (border.Child as TextBlock)?.Text;
      string path = _lastFiles.FirstOrDefault(f => Path.GetFileName(f) == name);
      if (path == null) return;

      var file = await StorageProvider.TryGetFileFromPathAsync(path);
      if (file == null) return;

      var transfer = new DataTransfer();
      transfer.Add(DataTransferItem.CreateFile(file));
      await DragDrop.DoDragDropAsync(e, transfer, DragDropEffects.Copy);
    }

    void OnShowInFinder(object sender, RoutedEventArgs e)
    {
      if (_lastOutputDir != null && Directory.Exists(_lastOutputDir))
        Process.Start(new ProcessStartInfo("open", "\"" + _lastOutputDir + "\"") { UseShellExecute = false });
    }
  }
}
