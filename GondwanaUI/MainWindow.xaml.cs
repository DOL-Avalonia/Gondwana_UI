using GondwanaUI.ViewModels;
using Microsoft.Win32;
using System.IO;
using System.Windows;
using System.Windows.Controls;

namespace GondwanaUI;

public partial class MainWindow : Window
{
    private readonly MainViewModel _vm;

    public MainWindow()
    {
        InitializeComponent();
        _vm = new MainViewModel();
        DataContext = _vm;

        if (!string.IsNullOrEmpty(_vm.Password))
            AccountPasswordBox.Password = _vm.Password;

        // Auto-fetch characters on startup if credentials were saved
        if (!string.IsNullOrWhiteSpace(_vm.Login) && !string.IsNullOrEmpty(_vm.Password))
        {
            _ = _vm.SignInAsync();
        }
    }

    private void AccountPasswordBox_PasswordChanged(object sender, RoutedEventArgs e)
    {
        _vm.Password = AccountPasswordBox.Password;
    }

    private void BrowseFolder_Click(object sender, RoutedEventArgs e)
    {
        var dialog = new OpenFolderDialog
        {
            Title = "Select your Dark Age of Camelot (1.127) Client Folder"
        };

        if (Directory.Exists(_vm.DaocPath))
            dialog.InitialDirectory = _vm.DaocPath;

        if (dialog.ShowDialog(this) == true)
        {
            _vm.DaocPath = dialog.FolderName;
            _vm.SaveSettings();
        }
    }

    private void SaveSettings_Click(object sender, RoutedEventArgs e)
    {
        _vm.SaveSettings();
        _vm.IsSettingsOpen = false;
        _ = _vm.RefreshServerStatusAsync();
    }

    private void ConsoleBox_TextChanged(object sender, TextChangedEventArgs e)
    {
        ConsoleBox.ScrollToEnd();
    }

    protected override void OnClosed(EventArgs e)
    {
        _vm.SaveSettings();
        _vm.Dispose();
        base.OnClosed(e);
    }
}