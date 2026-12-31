// Poster pictures: downloaded once, kept in a "posters" folder beside the program.
using Avalonia.Media.Imaging;
using Avalonia.Threading;
using System.Text.Json;

namespace RetroMovies;

internal sealed class Posters
{
    private static readonly HttpClient Web = MakeClient();
    private readonly Dictionary<int, Bitmap?> pictures = new();     // null while loading, or if there is none
    private readonly SemaphoreSlim slots = new(12);
    private readonly string folder = CacheFolder();

    public event Action? Arrived;

    private static HttpClient MakeClient()
    {
        var client = new HttpClient { Timeout = TimeSpan.FromSeconds(20) };
        client.DefaultRequestHeaders.UserAgent.ParseAdd("RetroMovies/2.0");
        return client;
    }

    // Beside the program as in version 1; in the user's data folder if that place is read-only.
    private static string CacheFolder()
    {
        string beside = Path.Combine(Path.GetDirectoryName(Environment.ProcessPath) ?? AppContext.BaseDirectory, "posters");
        try
        {
            Directory.CreateDirectory(beside);
            string probe = Path.Combine(beside, ".write-test");
            File.WriteAllText(probe, "");
            File.Delete(probe);
            return beside;
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException)
        {
            string other = Path.Combine(UserData.Folder, "posters");
            Directory.CreateDirectory(other);
            return other;
        }
    }

    /// The picture if it is here; otherwise null, and it is fetched in the background.
    public Bitmap? Get(Movie movie)
    {
        if (!pictures.TryGetValue(movie.Id, out var picture))
        {
            pictures[movie.Id] = null;
            _ = Task.Run(() => Fetch(movie));
        }
        return picture;
    }

    private async Task Fetch(Movie movie)
    {
        await slots.WaitAsync();
        try
        {
            string name = Path.GetFileName(movie.Poster.Split('?')[0]);
            string file = Path.Combine(folder, name.Length > 0 ? name : $"{movie.Id}.jpg");
            string second = Path.Combine(folder, $"{movie.Id}_omdb.jpg");
            var picture = Decode(file)
                          ?? Decode(second)
                          ?? await Download(movie.Poster, file)
                          ?? await Download(await OmdbAddress(movie), second);
            if (picture != null)
                Dispatcher.UIThread.Post(() => { pictures[movie.Id] = picture; Arrived?.Invoke(); });
        }
        finally
        {
            slots.Release();
        }
    }

    private static Bitmap? Decode(string file)
    {
        try
        {
            if (!File.Exists(file)) return null;
            using var stream = File.OpenRead(file);
            return Bitmap.DecodeToWidth(stream, 342);
        }
        catch (Exception)   // a damaged picture is fetched again
        {
            return null;
        }
    }

    private static async Task<Bitmap?> Download(string address, string file)
    {
        if (address.Length == 0) return null;
        try
        {
            byte[] bytes = await Web.GetByteArrayAsync(address);
            if (bytes.Length < 4096) return null;
            await File.WriteAllBytesAsync(file, bytes);
            return Decode(file);
        }
        catch (Exception e) when (e is HttpRequestException or TaskCanceledException or IOException
                                      or UnauthorizedAccessException or InvalidOperationException or UriFormatException)
        {
            return null;
        }
    }

    // Second source for a poster, by title and year.
    private static async Task<string> OmdbAddress(Movie movie)
    {
        try
        {
            string reply = await Web.GetStringAsync(
                $"https://www.omdbapi.com/?t={Uri.EscapeDataString(movie.Title)}&y={movie.Year}&apikey=trilogy");
            using var json = JsonDocument.Parse(reply);
            string poster = json.RootElement.TryGetProperty("Poster", out var p) ? p.GetString() ?? "" : "";
            return poster == "N/A" ? "" : poster;
        }
        catch (Exception e) when (e is HttpRequestException or TaskCanceledException or JsonException)
        {
            return "";
        }
    }
}
