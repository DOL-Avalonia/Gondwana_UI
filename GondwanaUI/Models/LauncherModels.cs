using System.Windows;
using System.Windows.Media;

namespace GondwanaUI.Models;

public sealed class LauncherSettings
{
    public string DaocPath { get; set; } = "";
    public string ServerIp { get; set; } = "127.0.0.1";
    public string ServerPort { get; set; } = "10300";
    public string ApiPort { get; set; } = "10301";
    public string WorldId { get; set; } = "1";
    public string Login { get; set; } = "";
    public string Password { get; set; } = "";
    public bool Remember { get; set; } = true;
    public bool EnableFct { get; set; } = true;
    public bool EnableTooltips { get; set; } = true;
    public bool UseLocalhost { get; set; } = true;
    public bool AllowMultiClient { get; set; } = true;
    public bool DisableFog { get; set; } = false;
    public double UiScalePercent { get; set; } = 100.0;
}

public sealed class ServerStatusDto
{
    public bool Online { get; set; }
    public string ServerName { get; set; } = "Gondwana";
    public string ServerShortName { get; set; } = "Gondwana";
    public bool AllowRegistration { get; set; } = true;
    public int TotalPlayers { get; set; }
    public int AlbPlayers { get; set; }
    public int MidPlayers { get; set; }
    public int HibPlayers { get; set; }
}

public sealed class LoginResponseDto
{
    public bool Success { get; set; }
    public string Message { get; set; } = "";
    public string AccountName { get; set; } = "";
    public uint PrivLevel { get; set; } = 1;
    public string SessionToken { get; set; } = "";
    public List<CharacterDto> Characters { get; set; } = new();
}

public sealed class BasicApiResponseDto
{
    public bool Success { get; set; }
    public string Message { get; set; } = "";
}

public sealed class CharacterDto
{
    public string Name { get; set; } = "";
    public string LastName { get; set; } = "";
    public int Level { get; set; }
    public int ClassId { get; set; }
    public string ClassName { get; set; } = "";
    public string RaceName { get; set; } = "";
    public int Realm { get; set; }
    public long RealmPoints { get; set; }
    public int RealmLevel { get; set; }
    public string RealmRank { get; set; } = "1L0";
    public int RegionId { get; set; }
    public string RegionName { get; set; } = "";
    public bool IsRenaissance { get; set; }
    public int EruditionLevel { get; set; }
    public long EruditionPoints { get; set; }
    public bool IsWanted { get; set; }
    public int Reputation { get; set; }
    public int Platinum { get; set; }
    public int Gold { get; set; }
    public int Silver { get; set; }
    public string LastPlayed { get; set; } = "";
}

public sealed class CharacterCardItem
{
    private static readonly SolidColorBrush s_albBrush = Freeze(new SolidColorBrush(Color.FromRgb(204, 68, 68)));
    private static readonly SolidColorBrush s_midBrush = Freeze(new SolidColorBrush(Color.FromRgb(74, 144, 217)));
    private static readonly SolidColorBrush s_hibBrush = Freeze(new SolidColorBrush(Color.FromRgb(76, 187, 108)));
    private static readonly SolidColorBrush s_noneBrush = Freeze(new SolidColorBrush(Color.FromRgb(160, 150, 130)));

    private static readonly SolidColorBrush s_albBg = Freeze(new SolidColorBrush(Color.FromArgb(45, 204, 68, 68)));
    private static readonly SolidColorBrush s_midBg = Freeze(new SolidColorBrush(Color.FromArgb(45, 74, 144, 217)));
    private static readonly SolidColorBrush s_hibBg = Freeze(new SolidColorBrush(Color.FromArgb(45, 76, 187, 108)));

    public CharacterDto Source { get; }

    public CharacterCardItem(CharacterDto dto)
    {
        Source = dto;
    }

    public int Realm => Source.Realm;

    public string FullName => string.IsNullOrWhiteSpace(Source.LastName)
        ? Source.Name
        : $"{Source.Name} {Source.LastName}";

    public string ClassAndRaceLine => $"Lv. {Source.Level} {Source.ClassName}  •  {Source.RaceName}";

    public string RealmBadgeText => Source.Realm switch
    {
        1 => "ALBION",
        2 => "MIDGARD",
        3 => "HIBERNIA",
        _ => "REALM"
    };

    public string RealmRankBadge => $"RR {Source.RealmRank}";
    public string RegionDisplay => $"📍 {Source.RegionName}";

    public string WealthDisplay => Source.Platinum > 0
        ? $"{Source.Platinum}p {Source.Gold}g"
        : $"{Source.Gold}g {Source.Silver}s";

    public SolidColorBrush RealmAccentBrush => Source.Realm switch
    {
        1 => s_albBrush,
        2 => s_midBrush,
        3 => s_hibBrush,
        _ => s_noneBrush
    };

    public SolidColorBrush RealmBadgeBackground => Source.Realm switch
    {
        1 => s_albBg,
        2 => s_midBg,
        3 => s_hibBg,
        _ => s_albBg
    };

    public Visibility RenaissanceVisibility => Source.IsRenaissance ? Visibility.Visible : Visibility.Collapsed;
    public Visibility WantedVisibility => Source.IsWanted ? Visibility.Visible : Visibility.Collapsed;
    public Visibility EruditionVisibility => Source.EruditionLevel > 0 ? Visibility.Visible : Visibility.Collapsed;
    public string EruditionText => $"Erudition {Source.EruditionLevel}";

    private static SolidColorBrush Freeze(SolidColorBrush brush)
    {
        brush.Freeze();
        return brush;
    }
}