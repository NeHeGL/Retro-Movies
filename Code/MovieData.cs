// The movie list, with weighted ratings and box office figures merged in.
using System.Reflection;
using System.Text;
using System.Text.Json;

namespace RetroMovies;

internal sealed class Movie
{
    public int Id;
    public string Title = "", Description = "", Poster = "", Director = "", Cast = "", Keywords = "", Series = "";
    public int Year, VoteCount;
    public double Rating;
    public List<string> Genres = new();
    public long Revenue, AdjustedRevenue;   // adjusted to 2024 dollars
    public string PrimaryGenre => Genres.Count == 0 ? "Other" : Genres[0];

    public bool Matches(string search)
    {
        bool Has(string text) => text.Contains(search, StringComparison.OrdinalIgnoreCase);
        return Has(Title) || Has(Director) || Has(Cast) || Has(Keywords) || Has(Series) || Genres.Any(Has);
    }
}

internal static class MovieData
{
    public static Stream Resource(string name) =>
        Assembly.GetExecutingAssembly().GetManifestResourceStream(name)
        ?? throw new InvalidOperationException($"Missing built-in file {name}");

    private static string Text(JsonElement e, string key)
    {
        if (!e.TryGetProperty(key, out var v)) return "";
        if (v.ValueKind == JsonValueKind.Array) return string.Join(", ", v.EnumerateArray().Select(x => x.GetString()));
        return v.ValueKind == JsonValueKind.String ? v.GetString() ?? "" : "";
    }

    private static double Number(JsonElement e, string key) =>
        e.TryGetProperty(key, out var v) && v.ValueKind == JsonValueKind.Number ? v.GetDouble() : 0;

    public static List<Movie> Load()
    {
        var movies = new List<Movie>();
        using (var json = JsonDocument.Parse(Resource("tmdb_movies.json")))
            foreach (var e in json.RootElement.EnumerateArray())
            {
                var m = new Movie
                {
                    Id = (int)Number(e, "tmdb_id"), Title = Text(e, "title"), Year = (int)Number(e, "year"),
                    Description = Text(e, "desc"), Poster = Text(e, "poster"), Rating = Number(e, "rating"),
                    VoteCount = (int)Number(e, "vote_count"), Director = Text(e, "director"), Cast = Text(e, "cast"),
                    Keywords = Text(e, "keywords"), Series = Text(e, "series"),
                };
                if (e.TryGetProperty("genres", out var genres) && genres.ValueKind == JsonValueKind.Array)
                    m.Genres = genres.EnumerateArray().Select(x => x.GetString() ?? "").ToList();
                movies.Add(m);
            }

        // Weighted rating: films with few votes are pulled toward the average.
        const int minVotes = 500;
        var rated = movies.Where(m => m.VoteCount > 0).ToList();
        double mean = rated.Count > 0 ? rated.Average(m => m.Rating) : 7.0;
        foreach (var m in movies)
            m.Rating = m.VoteCount / (double)(m.VoteCount + minVotes) * m.Rating
                     + minVotes / (double)(m.VoteCount + minVotes) * mean;

        var revenue = new Dictionary<string, long>();
        using (var json = JsonDocument.Parse(Resource("boxoffice.json")))
            foreach (var p in json.RootElement.EnumerateObject())
            {
                long worldwide = (long)Number(p.Value, "worldwide");
                revenue[p.Name] = worldwide > 3_000_000_000 ? 0 : worldwide;
            }
        foreach (var m in movies)
        {
            if (revenue.TryGetValue(Normalize(m.Title), out long r)) m.Revenue = r;
            if (m.Revenue > 0) m.AdjustedRevenue = (long)(m.Revenue * Inflation(m.Year));
        }
        return movies;
    }

    // Lower case, punctuation removed, single spaces: the form of the keys in boxoffice.json.
    private static string Normalize(string title)
    {
        var text = new StringBuilder();
        foreach (char raw in title)
        {
            char c = raw <= 127 ? char.ToLowerInvariant(raw) : raw;
            text.Append(":-',.!?&()\u2013\u2014".Contains(c) ? ' ' : c);
        }
        return string.Join(' ', text.ToString().Split(' ', StringSplitOptions.RemoveEmptyEntries));
    }

    // Consumer price index multipliers to 2024, from 1970.
    private static readonly double[] Cpi =
    {
        7.90, 7.57, 7.34, 6.91, 6.20, 5.68, 5.47, 5.21, 4.84, 4.38, 3.83, 3.50, 3.33, 3.23, 3.10, 2.99, 2.94, 2.83,
        2.72, 2.59, 2.45, 2.35, 2.28, 2.22, 2.17, 2.11, 2.05, 2.01, 1.98, 1.94, 1.88, 1.83, 1.80, 1.76, 1.71, 1.66,
        1.60, 1.56, 1.50, 1.51, 1.48, 1.43, 1.40, 1.38, 1.36, 1.36, 1.34, 1.30, 1.27, 1.24, 1.24, 1.18, 1.08, 1.03,
        1.00,
    };

    private static double Inflation(int year) =>
        year < 1970 ? Cpi[0] : year - 1970 < Cpi.Length ? Cpi[year - 1970] : 1.0;
}
