using GondwanaUI.Models;
using System.Net.Http;
using System.Text;
using System.Text.Json;

namespace GondwanaUI.Services;

public sealed class DolApiService
{
    private static readonly HttpClient s_http = new()
    {
        Timeout = TimeSpan.FromSeconds(5)
    };

    private static readonly JsonSerializerOptions s_jsonOptions = new()
    {
        PropertyNameCaseInsensitive = true
    };

    public async Task<ServerStatusDto?> GetServerStatusAsync(string host, string apiPort)
    {
        try
        {
            string url = $"http://{host.Trim()}:{apiPort.Trim()}/api/status";
            using var resp = await s_http.GetAsync(url);
            if (!resp.IsSuccessStatusCode)
                return null;

            string json = await resp.Content.ReadAsStringAsync();
            return JsonSerializer.Deserialize<ServerStatusDto>(json, s_jsonOptions);
        }
        catch
        {
            return null;
        }
    }

    public async Task<LoginResponseDto> LoginAsync(string host, string apiPort, string username, string password)
    {
        try
        {
            string url = $"http://{host.Trim()}:{apiPort.Trim()}/api/auth/login";
            var payload = JsonSerializer.Serialize(new { username, password });
            using var content = new StringContent(payload, Encoding.UTF8, "application/json");

            using var resp = await s_http.PostAsync(url, content);
            string json = await resp.Content.ReadAsStringAsync();

            var dto = JsonSerializer.Deserialize<LoginResponseDto>(json, s_jsonOptions);
            return dto ?? new LoginResponseDto { Success = false, Message = "Malformed response from server." };
        }
        catch (Exception ex)
        {
            return new LoginResponseDto
            {
                Success = false,
                Message = $"Could not reach Gondwana API on {host}:{apiPort} ({ex.Message})."
            };
        }
    }

    public async Task<BasicApiResponseDto> RegisterAsync(string host, string apiPort, string username, string password)
    {
        try
        {
            string url = $"http://{host.Trim()}:{apiPort.Trim()}/api/auth/register";
            var payload = JsonSerializer.Serialize(new { username, password });
            using var content = new StringContent(payload, Encoding.UTF8, "application/json");

            using var resp = await s_http.PostAsync(url, content);
            string json = await resp.Content.ReadAsStringAsync();

            var dto = JsonSerializer.Deserialize<BasicApiResponseDto>(json, s_jsonOptions);
            return dto ?? new BasicApiResponseDto { Success = false, Message = "Malformed response from server." };
        }
        catch (Exception ex)
        {
            return new BasicApiResponseDto
            {
                Success = false,
                Message = $"Could not reach Gondwana API on {host}:{apiPort} ({ex.Message})."
            };
        }
    }
}