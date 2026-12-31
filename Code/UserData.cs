// What the user has marked: kept in RetroMovies/userdata.json, the same file and layout as version 1.
using System.Text.Encodings.Web;
using System.Text.Json;

namespace RetroMovies;

internal enum UserRating { None = 0, Love, Like, Dislike, Barf, Meh }

internal enum ViewMode { ByGenre, ByAZ, ByYearNew, ByYearOld, ByRevenue }

internal sealed class UserData
{
    public ViewMode View = ViewMode.ByGenre;
    public readonly SortedSet<int> Watched = new(), Skipping = new();
    public readonly SortedDictionary<int, UserRating> Ratings = new();
    public readonly SortedDictionary<int, string> Comments = new();

    // %APPDATA% on Windows, ~/.config on Linux. RETROMOVIES_DATA points elsewhere for testing.
    public static string Folder { get; } =
        Environment.GetEnvironmentVariable("RETROMOVIES_DATA") is { Length: > 0 } other
            ? other
            : Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData,
                                                     Environment.SpecialFolderOption.Create), "RetroMovies");

    private static string FilePath => Path.Combine(Folder, "userdata.json");

    private sealed record Saved(int viewMode, int[] watched, int[] skipping,
                                Dictionary<string, int> ratings, Dictionary<string, string> comments);

    public static UserData Load()
    {
        var data = new UserData();
        if (!File.Exists(FilePath)) return data;
        try
        {
            var saved = JsonSerializer.Deserialize<Saved>(File.ReadAllText(FilePath))!;
            data.View = Enum.IsDefined((ViewMode)saved.viewMode) ? (ViewMode)saved.viewMode : ViewMode.ByGenre;
            data.Watched.UnionWith(saved.watched ?? []);
            data.Skipping.UnionWith(saved.skipping ?? []);
            foreach (var (id, rating) in saved.ratings ?? new()) data.Ratings[int.Parse(id)] = (UserRating)rating;
            foreach (var (id, note) in saved.comments ?? new()) data.Comments[int.Parse(id)] = note;
        }
        catch (Exception e) when (e is JsonException or FormatException or IOException)
        {
            // Unreadable: keep a copy rather than overwrite what may be years of notes.
            File.Copy(FilePath, FilePath + ".unreadable", overwrite: true);
        }
        return data;
    }

    public void Save()
    {
        var saved = new Saved((int)View, Watched.ToArray(), Skipping.ToArray(),
            Ratings.ToDictionary(p => p.Key.ToString(), p => (int)p.Value),
            Comments.Where(p => p.Value.Length > 0).ToDictionary(p => p.Key.ToString(), p => p.Value));
        try
        {
            Directory.CreateDirectory(Folder);
            // Written beside the file first, so a crash cannot leave half a file.
            File.WriteAllText(FilePath + ".new", JsonSerializer.Serialize(saved,
                new JsonSerializerOptions { Encoder = JavaScriptEncoder.UnsafeRelaxedJsonEscaping }));
            File.Move(FilePath + ".new", FilePath, overwrite: true);
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException)
        {
            Console.Error.WriteLine($"Could not save {FilePath}: {e.Message}");
        }
    }
}
