using GondwanaUI.Models;
using System.Diagnostics;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Runtime.InteropServices;

namespace GondwanaUI.Services;

public sealed class GameLaunchService : IDisposable
{
    private const string SharedMemName = "Local\\GondwanaSharedMemory";
    private MemoryMappedFile? _sharedMemory;

    [StructLayout(LayoutKind.Sequential, Pack = 4)]
    private struct NativeSharedMemoryMap
    {
        public uint InitialEncryptionLevel;
        public uint GameEncryptionLevel;
        public float UiScale;
        [MarshalAs(UnmanagedType.I1)] public bool EnableFloatingCombatText;
        [MarshalAs(UnmanagedType.I1)] public bool EnableCustomTooltips;
        [MarshalAs(UnmanagedType.I1)] public bool AllowMultiClient;
        [MarshalAs(UnmanagedType.I1)] public bool DisableFog;
        [MarshalAs(UnmanagedType.I1)] public bool CustomAmbientLight;
        public byte Reserved0;
        public ushort ServerApiPort;
        public float AmbientBrightness;
    }

    public void WriteSharedMemory(LauncherSettings settings)
    {
        ushort.TryParse(settings.ApiPort, out ushort apiPort);
        if (apiPort == 0) apiPort = 10301;

        var mapData = new NativeSharedMemoryMap
        {
            InitialEncryptionLevel = 1,
            GameEncryptionLevel = 1,
            UiScale = (float)(settings.UiScalePercent / 100.0),
            EnableFloatingCombatText = settings.EnableFct,
            EnableCustomTooltips = settings.EnableTooltips,
            AllowMultiClient = settings.AllowMultiClient,
            DisableFog = settings.DisableFog,
            CustomAmbientLight = false,
            ServerApiPort = apiPort,
            AmbientBrightness = 0.65f
        };

        int size = Marshal.SizeOf<NativeSharedMemoryMap>();
        _sharedMemory ??= MemoryMappedFile.CreateOrOpen(SharedMemName, size, MemoryMappedFileAccess.ReadWrite);

        using var accessor = _sharedMemory.CreateViewAccessor(0, size, MemoryMappedFileAccess.Write);
        accessor.Write(0, ref mapData);
    }

    public Process StartGameViaLoader(
        LauncherSettings settings,
        string login,
        string password,
        Action<string> onLogLine,
        Action<int> onExited)
    {
        string loaderExe = Path.Combine(AppContext.BaseDirectory, "Loader.exe");
        string cleanDaocPath = settings.DaocPath.Trim().TrimEnd('\\', '/');
        string targetHost = settings.UseLocalhost ? "127.0.0.1" : settings.ServerIp.Trim();

        WriteSharedMemory(settings);

        var psi = new ProcessStartInfo
        {
            FileName = loaderExe,
            WorkingDirectory = AppContext.BaseDirectory,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true
        };

        psi.ArgumentList.Add(cleanDaocPath);
        psi.ArgumentList.Add("game.dll");
        psi.ArgumentList.Add(targetHost);
        psi.ArgumentList.Add(settings.ServerPort.Trim());
        psi.ArgumentList.Add(settings.WorldId.Trim());
        psi.ArgumentList.Add(login.Trim());
        psi.ArgumentList.Add(password);

        var proc = new Process { StartInfo = psi, EnableRaisingEvents = true };
        proc.OutputDataReceived += (_, e) => { if (!string.IsNullOrEmpty(e.Data)) onLogLine(e.Data); };
        proc.ErrorDataReceived += (_, e) => { if (!string.IsNullOrEmpty(e.Data)) onLogLine("[ERR] " + e.Data); };
        proc.Exited += (_, _) => onExited(proc.ExitCode);

        proc.Start();
        proc.BeginOutputReadLine();
        proc.BeginErrorReadLine();
        return proc;
    }

    public void Dispose() => _sharedMemory?.Dispose();
}