using GondwanaUI.Models;
using GondwanaUI.Services;
using System.Collections.ObjectModel;
using System.ComponentModel;
using System.IO;
using System.Runtime.CompilerServices;
using System.Text.Json;
using System.Windows;
using System.Windows.Input;
using System.Windows.Media;

namespace GondwanaUI.ViewModels;

public abstract class ObservableObject : INotifyPropertyChanged
{
    public event PropertyChangedEventHandler? PropertyChanged;

    protected void OnPropertyChanged([CallerMemberName] string? name = null)
        => PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));

    protected bool SetProperty<T>(ref T field, T value, [CallerMemberName] string? name = null)
    {
        if (EqualityComparer<T>.Default.Equals(field, value))
            return false;
        field = value;
        OnPropertyChanged(name);
        return true;
    }
}

public sealed class RelayCommand : ICommand
{
    private readonly Action<object?> _execute;
    private readonly Predicate<object?>? _canExecute;

    public RelayCommand(Action<object?> execute, Predicate<object?>? canExecute = null)
    {
        _execute = execute;
        _canExecute = canExecute;
    }

    public bool CanExecute(object? parameter) => _canExecute?.Invoke(parameter) ?? true;
    public void Execute(object? parameter) => _execute(parameter);
    public event EventHandler? CanExecuteChanged
    {
        add => CommandManager.RequerySuggested += value;
        remove => CommandManager.RequerySuggested -= value;
    }
}

public sealed class MainViewModel : ObservableObject, IDisposable
{
    private readonly DolApiService _api = new();
    private readonly GameLaunchService _launcher = new();
    private readonly string _settingsFilePath;
    private readonly List<CharacterCardItem> _allCharacters = new();

    private string _daocPath = "";
    private string _serverIp = "127.0.0.1";
    private string _serverPort = "10300";
    private string _apiPort = "10301";
    private string _worldId = "1";
    private string _login = "";
    private string _password = "";
    private bool _remember = true;
    private bool _useLocalhost = true;
    private bool _allowMultiClient = true;
    private bool _disableFog = false;
    private bool _enableFct = true;
    private bool _enableTooltips = true;
    private double _uiScalePercent = 100.0;

    private bool _isLoggedIn;
    private bool _isBusy;
    private bool _isSettingsOpen;
    private bool _isLaunching;
    private int _selectedRealmFilter; // 0=All, 1=Alb, 2=Mid, 3=Hib

    private string _accountBannerText = "";
    private string _authStatusMessage = "Sign in to view your Albion, Midgard & Hibernia characters.";
    private string _serverStatusText = "● Checking server...";
    private Brush _serverStatusBrush = Brushes.Goldenrod;
    private string _logText = "";

    public ObservableCollection<CharacterCardItem> FilteredCharacters { get; } = new();

    public string DaocPath
    {
        get => _daocPath;
        set
        {
            if (SetProperty(ref _daocPath, value))
            {
                OnPropertyChanged(nameof(IsClientValid));
                OnPropertyChanged(nameof(ClientBadgeText));
                OnPropertyChanged(nameof(ClientBadgeBrush));
            }
        }
    }

    public string ServerIp
    {
        get => _serverIp;
        set
        {
            if (SetProperty(ref _serverIp, value))
                OnPropertyChanged(nameof(EffectiveServerHost));
        }
    }

    public string ServerPort { get => _serverPort; set => SetProperty(ref _serverPort, value); }
    public string ApiPort { get => _apiPort; set => SetProperty(ref _apiPort, value); }
    public string WorldId { get => _worldId; set => SetProperty(ref _worldId, value); }
    public string Login { get => _login; set => SetProperty(ref _login, value); }
    public string Password { get => _password; set => SetProperty(ref _password, value); }
    public bool Remember { get => _remember; set => SetProperty(ref _remember, value); }

    public bool UseLocalhost
    {
        get => _useLocalhost;
        set
        {
            if (SetProperty(ref _useLocalhost, value))
            {
                OnPropertyChanged(nameof(EffectiveServerHost));
                _ = RefreshServerStatusAsync();
            }
        }
    }

    public bool AllowMultiClient { get => _allowMultiClient; set => SetProperty(ref _allowMultiClient, value); }
    public bool DisableFog { get => _disableFog; set => SetProperty(ref _disableFog, value); }
    public bool EnableFct { get => _enableFct; set => SetProperty(ref _enableFct, value); }
    public bool EnableTooltips { get => _enableTooltips; set => SetProperty(ref _enableTooltips, value); }

    public string EffectiveServerHost => UseLocalhost ? "127.0.0.1" : ServerIp.Trim();

    public double UiScalePercent
    {
        get => _uiScalePercent;
        set
        {
            if (SetProperty(ref _uiScalePercent, value))
                OnPropertyChanged(nameof(UiScaleLabel));
        }
    }

    public string UiScaleLabel => $"{(int)UiScalePercent}%";

    public bool IsClientValid
    {
        get
        {
            string clean = DaocPath.Trim().TrimEnd('\\', '/');
            return !string.IsNullOrEmpty(clean) && File.Exists(Path.Combine(clean, "game.dll"));
        }
    }

    public string ClientBadgeText => IsClientValid
        ? "✓ Client 1.127 Ready"
        : "⚠ Select DAoC Folder";

    public Brush ClientBadgeBrush => IsClientValid
        ? new SolidColorBrush(Color.FromRgb(92, 184, 92))
        : new SolidColorBrush(Color.FromRgb(217, 83, 79));

    public bool IsLoggedIn
    {
        get => _isLoggedIn;
        set
        {
            if (SetProperty(ref _isLoggedIn, value))
            {
                OnPropertyChanged(nameof(LoggedInVisibility));
                OnPropertyChanged(nameof(LoggedOutVisibility));
            }
        }
    }

    public Visibility LoggedInVisibility => IsLoggedIn ? Visibility.Visible : Visibility.Collapsed;
    public Visibility LoggedOutVisibility => IsLoggedIn ? Visibility.Collapsed : Visibility.Visible;

    public bool IsSettingsOpen
    {
        get => _isSettingsOpen;
        set
        {
            if (SetProperty(ref _isSettingsOpen, value))
            {
                OnPropertyChanged(nameof(SettingsVisibility));
                OnPropertyChanged(nameof(ShowcaseVisibility));
                OnPropertyChanged(nameof(SettingsButtonLabel));
            }
        }
    }

    public Visibility SettingsVisibility => IsSettingsOpen ? Visibility.Visible : Visibility.Collapsed;
    public Visibility ShowcaseVisibility => IsSettingsOpen ? Visibility.Collapsed : Visibility.Visible;
    public string SettingsButtonLabel => IsSettingsOpen ? "← Back to Characters" : "⚙ Client & UI Settings";

    public Visibility EmptyRosterVisibility => FilteredCharacters.Count == 0 ? Visibility.Visible : Visibility.Collapsed;

    public string AccountBannerText { get => _accountBannerText; set => SetProperty(ref _accountBannerText, value); }
    public string AuthStatusMessage { get => _authStatusMessage; set => SetProperty(ref _authStatusMessage, value); }
    public string ServerStatusText { get => _serverStatusText; set => SetProperty(ref _serverStatusText, value); }
    public Brush ServerStatusBrush { get => _serverStatusBrush; set => SetProperty(ref _serverStatusBrush, value); }
    public string LogText { get => _logText; set => SetProperty(ref _logText, value); }

    public bool IsPlayEnabled => !_isLaunching;

    // Realm Tab Labels with live character counts
    public string AllTabText => $"All ({_allCharacters.Count})";
    public string AlbTabText => $"Albion ({_allCharacters.Count(c => c.Realm == 1)})";
    public string MidTabText => $"Midgard ({_allCharacters.Count(c => c.Realm == 2)})";
    public string HibTabText => $"Hibernia ({_allCharacters.Count(c => c.Realm == 3)})";

    public ICommand ToggleSettingsCommand { get; }
    public ICommand RefreshStatusCommand { get; }
    public ICommand LoginApiCommand { get; }
    public ICommand RegisterApiCommand { get; }
    public ICommand LogoutCommand { get; }
    public ICommand FilterRealmCommand { get; }
    public ICommand PlayGameCommand { get; }

    public MainViewModel()
    {
        string appData = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
            "Gondwana");
        Directory.CreateDirectory(appData);
        _settingsFilePath = Path.Combine(appData, "launcher_settings.json");

        ToggleSettingsCommand = new RelayCommand(_ => IsSettingsOpen = !IsSettingsOpen);
        RefreshStatusCommand = new RelayCommand(async _ => await RefreshServerStatusAsync());
        LoginApiCommand = new RelayCommand(async _ => await SignInAsync(), _ => !_isBusy);
        RegisterApiCommand = new RelayCommand(async _ => await RegisterAccountAsync(), _ => !_isBusy);
        LogoutCommand = new RelayCommand(_ => SignOut());
        FilterRealmCommand = new RelayCommand(param =>
        {
            if (int.TryParse(param?.ToString(), out int realm))
            {
                _selectedRealmFilter = realm;
                ApplyRealmFilter();
            }
        });
        PlayGameCommand = new RelayCommand(_ => LaunchGame(), _ => IsPlayEnabled);

        LoadSettings();
        if (!IsClientValid)
            IsSettingsOpen = true;

        AppendLog("Gondwana Launcher initialized.");
        _ = RefreshServerStatusAsync();
    }

    public async Task RefreshServerStatusAsync()
    {
        string host = EffectiveServerHost;
        var status = await _api.GetServerStatusAsync(host, ApiPort);
        if (status is { Online: true })
        {
            ServerStatusText =
                $"● {status.ServerShortName} ONLINE ({status.TotalPlayers})  |  Alb: {status.AlbPlayers}   Mid: {status.MidPlayers}   Hib: {status.HibPlayers}";
            ServerStatusBrush = new SolidColorBrush(Color.FromRgb(92, 184, 92));
        }
        else
        {
            ServerStatusText = $"● API Offline ({host}:{ApiPort}) — Direct Launch Still Available";
            ServerStatusBrush = new SolidColorBrush(Color.FromRgb(217, 150, 79));
        }
    }

    public async Task SignInAsync()
    {
        if (string.IsNullOrWhiteSpace(Login) || string.IsNullOrEmpty(Password))
        {
            AuthStatusMessage = "Please enter your account name and password.";
            return;
        }

        _isBusy = true;
        AuthStatusMessage = "Authenticating with Gondwana server...";
        SaveSettings();

        var resp = await _api.LoginAsync(EffectiveServerHost, ApiPort, Login, Password);
        _isBusy = false;

        if (!resp.Success)
        {
            AuthStatusMessage = resp.Message;
            AppendLog($"[Auth] {resp.Message}");
            return;
        }

        string role = resp.PrivLevel switch
        {
            >= 3 => "Admin",
            2 => "GM",
            _ => "Player"
        };

        IsLoggedIn = true;
        IsSettingsOpen = false;
        AccountBannerText = $"{resp.AccountName}  [{role}]";
        AuthStatusMessage = $"Loaded {resp.Characters.Count} character(s) on your account.";
        AppendLog($"[Auth] Signed in as '{resp.AccountName}' ({role}) — {resp.Characters.Count} character(s) found.");

        _allCharacters.Clear();
        foreach (var ch in resp.Characters)
            _allCharacters.Add(new CharacterCardItem(ch));

        OnPropertyChanged(nameof(AllTabText));
        OnPropertyChanged(nameof(AlbTabText));
        OnPropertyChanged(nameof(MidTabText));
        OnPropertyChanged(nameof(HibTabText));

        _selectedRealmFilter = 0;
        ApplyRealmFilter();
        await RefreshServerStatusAsync();
    }

    public async Task RegisterAccountAsync()
    {
        if (string.IsNullOrWhiteSpace(Login) || string.IsNullOrEmpty(Password))
        {
            AuthStatusMessage = "Enter desired Account Name & Password first, then click Create Account.";
            return;
        }

        _isBusy = true;
        AuthStatusMessage = "Creating account...";
        var resp = await _api.RegisterAsync(EffectiveServerHost, ApiPort, Login, Password);
        _isBusy = false;

        AuthStatusMessage = resp.Message;
        AppendLog($"[Register] {resp.Message}");

        if (resp.Success)
            await SignInAsync();
    }

    private void SignOut()
    {
        IsLoggedIn = false;
        _allCharacters.Clear();
        FilteredCharacters.Clear();
        OnPropertyChanged(nameof(AllTabText));
        OnPropertyChanged(nameof(AlbTabText));
        OnPropertyChanged(nameof(MidTabText));
        OnPropertyChanged(nameof(HibTabText));
        OnPropertyChanged(nameof(EmptyRosterVisibility));
        AuthStatusMessage = "Signed out.";
    }

    private void ApplyRealmFilter()
    {
        FilteredCharacters.Clear();
        var query = _selectedRealmFilter == 0
            ? _allCharacters
            : _allCharacters.Where(c => c.Realm == _selectedRealmFilter);

        foreach (var item in query)
            FilteredCharacters.Add(item);

        OnPropertyChanged(nameof(EmptyRosterVisibility));
    }

    public void LaunchGame()
    {
        if (!IsClientValid)
        {
            IsSettingsOpen = true;
            MessageBox.Show(
                "Please select your Dark Age of Camelot 1.127 directory containing 'game.dll'.",
                "DAoC Folder Required",
                MessageBoxButton.OK,
                MessageBoxImage.Warning);
            return;
        }

        if (string.IsNullOrWhiteSpace(Login) || string.IsNullOrEmpty(Password))
        {
            MessageBox.Show(
                "Please enter your Account Name and Password on the left panel.",
                "Credentials Required",
                MessageBoxButton.OK,
                MessageBoxImage.Warning);
            return;
        }

        string loaderExe = Path.Combine(AppContext.BaseDirectory, "Loader.exe");
        string coreDll = Path.Combine(AppContext.BaseDirectory, "Core.dll");
        if (!File.Exists(loaderExe) || !File.Exists(coreDll))
        {
            MessageBox.Show(
                $"Loader.exe or Core.dll missing in:\n{AppContext.BaseDirectory}\n\nRebuild the full Visual Studio solution.",
                "Missing Native Files",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
            return;
        }

        var cfg = BuildSettingsObject();
        SaveSettings();

        try
        {
            _isLaunching = true;
            OnPropertyChanged(nameof(IsPlayEnabled));
            CommandManager.InvalidateRequerySuggested();
            AppendLog($"Launching game.dll -> {EffectiveServerHost}:{ServerPort} (Account: {Login.Trim()})...");

            _launcher.StartGameViaLoader(
                cfg,
                Login,
                Password,
                line => Application.Current?.Dispatcher.Invoke(() => AppendLog(line)),
                exitCode => Application.Current?.Dispatcher.Invoke(() =>
                {
                    _isLaunching = false;
                    OnPropertyChanged(nameof(IsPlayEnabled));
                    CommandManager.InvalidateRequerySuggested();
                    AppendLog($"Game session ended (code {exitCode}).");
                }));

            if (AllowMultiClient)
            {
                _ = Task.Delay(2500).ContinueWith(_ => Application.Current?.Dispatcher.Invoke(() =>
                {
                    _isLaunching = false;
                    OnPropertyChanged(nameof(IsPlayEnabled));
                    CommandManager.InvalidateRequerySuggested();
                }));
            }
        }
        catch (Exception ex)
        {
            _isLaunching = false;
            OnPropertyChanged(nameof(IsPlayEnabled));
            CommandManager.InvalidateRequerySuggested();
            AppendLog($"[ERROR] {ex.Message}");
        }
    }

    public void AppendLog(string message)
    {
        LogText += message + Environment.NewLine;
    }

    private LauncherSettings BuildSettingsObject() => new()
    {
        DaocPath = DaocPath.Trim(),
        ServerIp = ServerIp.Trim(),
        ServerPort = ServerPort.Trim(),
        ApiPort = ApiPort.Trim(),
        WorldId = WorldId.Trim(),
        Remember = Remember,
        Login = Remember ? Login.Trim() : "",
        Password = Remember ? Password : "",
        UseLocalhost = UseLocalhost,
        AllowMultiClient = AllowMultiClient,
        DisableFog = DisableFog,
        EnableFct = EnableFct,
        EnableTooltips = EnableTooltips,
        UiScalePercent = UiScalePercent
    };

    public void SaveSettings()
    {
        try
        {
            string json = JsonSerializer.Serialize(BuildSettingsObject(), new JsonSerializerOptions { WriteIndented = true });
            File.WriteAllText(_settingsFilePath, json);
        }
        catch
        {
            // Ignore IO errors
        }
    }

    private void LoadSettings()
    {
        try
        {
            if (!File.Exists(_settingsFilePath))
                return;

            var cfg = JsonSerializer.Deserialize<LauncherSettings>(File.ReadAllText(_settingsFilePath));
            if (cfg == null)
                return;

            DaocPath = cfg.DaocPath;
            ServerIp = cfg.ServerIp;
            ServerPort = cfg.ServerPort;
            ApiPort = string.IsNullOrWhiteSpace(cfg.ApiPort) ? "10301" : cfg.ApiPort;
            WorldId = cfg.WorldId;
            Remember = cfg.Remember;
            _useLocalhost = cfg.UseLocalhost;
            OnPropertyChanged(nameof(UseLocalhost));
            OnPropertyChanged(nameof(EffectiveServerHost));
            AllowMultiClient = cfg.AllowMultiClient;
            DisableFog = cfg.DisableFog;
            EnableFct = cfg.EnableFct;
            EnableTooltips = cfg.EnableTooltips;
            UiScalePercent = cfg.UiScalePercent;

            if (cfg.Remember)
            {
                Login = cfg.Login;
                Password = cfg.Password;
            }
        }
        catch
        {
            // Ignore corrupted config
        }
    }

    public void Dispose()
    {
        _launcher.Dispose();
    }
}