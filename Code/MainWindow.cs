// The main window: title banner, view buttons, search box and the movie grid.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Layout;
using Avalonia.Media;

namespace RetroMovies;

internal sealed class MainWindow : Window
{
    private readonly UserData data = UserData.Load();
    private readonly List<Movie> movies = MovieData.Load();
    private readonly MovieGrid grid;
    private readonly ScrollViewer scroll;
    private readonly TextBox search;
    private readonly List<(ViewMode, Button)> viewButtons = new();

    private static SolidColorBrush Rgb(byte r, byte g, byte b) => new(Color.FromRgb(r, g, b));

    public MainWindow()
    {
        Title = "RetroMovies";
        Width = 1440;
        Height = 900;
        MinWidth = 640;
        MinHeight = 400;
        WindowStartupLocation = WindowStartupLocation.CenterScreen;
        Background = Rgb(13, 13, 26);
        using (var icon = MovieData.Resource("icon.png")) Icon = new WindowIcon(icon);

        var heading = new StackPanel
        {
            Margin = new Thickness(16, 6, 16, 4),
            Children =
            {
                new TextBlock
                {
                    Text = "\U0001F3AC  Retro Movie Night Advisor", FontSize = 30, FontWeight = FontWeight.Bold,
                    Foreground = Rgb(255, 200, 80), HorizontalAlignment = HorizontalAlignment.Center,
                },
                new Grid
                {
                    Children =
                    {
                        new TextBlock
                        {
                            Text = "Find the perfect retro film for family movie night \u2014 70s through 2010s",
                            FontSize = 13, Foreground = Rgb(140, 145, 190), HorizontalAlignment = HorizontalAlignment.Center,
                        },
                        new TextBlock
                        {
                            Text = "Jeff Molofee (NeHe) \u00A9 2026", FontSize = 12, Foreground = Rgb(90, 94, 132),
                            HorizontalAlignment = HorizontalAlignment.Right,
                        },
                    },
                },
            },
        };

        var buttons = new StackPanel
        {
            Orientation = Orientation.Horizontal, Spacing = 8, HorizontalAlignment = HorizontalAlignment.Center,
            Margin = new Thickness(0, 9),
        };
        foreach (var (mode, text) in new[]
                 {
                     (ViewMode.ByGenre, "By Genre"), (ViewMode.ByAZ, "A \u2013 Z"), (ViewMode.ByYearNew, "Newest First"),
                     (ViewMode.ByYearOld, "Oldest First"), (ViewMode.ByRevenue, "Box Office"),
                 })
        {
            var button = new Button
            {
                Content = text, MinWidth = 100, Height = 30, CornerRadius = new CornerRadius(6), FontSize = 13,
                HorizontalContentAlignment = HorizontalAlignment.Center, VerticalContentAlignment = VerticalAlignment.Center,
            };
            button.Click += (_, _) => { data.View = mode; Refresh(); data.Save(); };
            viewButtons.Add((mode, button));
            buttons.Children.Add(button);
        }

        search = new TextBox
        {
            Watermark = "Search movies, actors, directors, genres, series...", MaxWidth = 700, CornerRadius = new CornerRadius(18),
            Padding = new Thickness(16, 7), Margin = new Thickness(40, 0, 40, 10),
        };
        search.TextChanged += (_, _) => Refresh();

        grid = new MovieGrid(data, new Posters());
        grid.Clicked += OnClicked;
        scroll = new ScrollViewer { Content = grid, HorizontalScrollBarVisibility = Avalonia.Controls.Primitives.ScrollBarVisibility.Disabled, AllowAutoHide = false };
        scroll.ScrollChanged += (_, _) => grid.SetViewport(scroll.Offset.Y, scroll.Viewport.Height);

        var layout = new DockPanel();
        foreach (Control part in new Control[]
                 {
                     heading, new Border { Height = 2, Background = Rgb(255, 107, 53) }, buttons, search,
                 })
        {
            DockPanel.SetDock(part, Dock.Top);
            layout.Children.Add(part);
        }
        layout.Children.Add(scroll);
        Content = layout;

        Closing += (_, _) => data.Save();
        Refresh();
    }

    private void Refresh()
    {
        foreach (var (mode, button) in viewButtons)
        {
            button.Background = mode == data.View ? Rgb(255, 107, 53) : Rgb(26, 26, 46);
            button.Foreground = mode == data.View ? Brushes.White : Rgb(160, 165, 210);
        }
        scroll.Offset = default;
        grid.Show(Arrange(data.View, search.Text ?? ""));
    }

    // Filter by the search text, then sort and split into headed sections.
    private List<Section> Arrange(ViewMode view, string text)
    {
        var found = text.Length == 0 ? movies : movies.Where(m => m.Matches(text)).ToList();

        static List<Section> Group(IEnumerable<Movie> sorted, Func<Movie, string> name) =>
            sorted.GroupBy(name).Select(g => new Section { Name = g.Key, Movies = g.ToList() }).ToList();

        var byTitle = StringComparer.Ordinal;
        switch (view)
        {
            case ViewMode.ByAZ:
                return Group(found.OrderBy(m => Letter(m), byTitle).ThenBy(m => m.Title, byTitle), Letter);
            case ViewMode.ByYearNew:
                return Group(found.OrderByDescending(m => m.Year), m => m.Year.ToString());
            case ViewMode.ByYearOld:
                return Group(found.OrderBy(m => m.Year), m => m.Year.ToString());
            case ViewMode.ByRevenue:
                return Group(found.OrderByDescending(m => m.AdjustedRevenue), Bracket);
            default:
                return Group(found.OrderBy(m => m.PrimaryGenre, byTitle).ThenBy(m => m.Year).ThenByDescending(m => m.Rating),
                             m => m.PrimaryGenre);
        }
    }

    private static string Letter(Movie m)
    {
        char c = m.Title.Length > 0 ? char.ToUpperInvariant(m.Title[0]) : '#';
        return c is >= 'A' and <= 'Z' ? c.ToString() : "#";
    }

    private static string Bracket(Movie m) => m.AdjustedRevenue switch
    {
        >= 1_000_000_000 => "$1 Billion+",
        >= 500_000_000 => "$500 Million+",
        >= 200_000_000 => "$200 Million+",
        >= 100_000_000 => "$100 Million+",
        >= 50_000_000 => "$50 Million+",
        > 0 => "Under $50 Million",
        _ => "No Box Office Data",
    };

    // A click marks the movie watched and asks what was thought of it; a second click unmarks it.
    private async void OnClicked(Movie movie)
    {
        if (data.Watched.Remove(movie.Id))
        {
            data.Save();
            grid.InvalidateVisual();
            return;
        }
        bool wasSkipped = data.Skipping.Remove(movie.Id);
        data.Watched.Add(movie.Id);
        var dialog = new WatchedDialog(movie.Title,
            data.Ratings.TryGetValue(movie.Id, out var rating) ? rating : UserRating.Meh,
            data.Comments.GetValueOrDefault(movie.Id, ""));
        await dialog.ShowDialog(this);
        if (dialog.Cancelled)
        {
            data.Watched.Remove(movie.Id);
            if (wasSkipped) data.Skipping.Add(movie.Id);
        }
        else
        {
            if (dialog.Rating == UserRating.None) data.Ratings.Remove(movie.Id);
            else data.Ratings[movie.Id] = dialog.Rating;
            if (dialog.Note.Length == 0) data.Comments.Remove(movie.Id);
            else data.Comments[movie.Id] = dialog.Note;
        }
        data.Save();
        grid.InvalidateVisual();
    }
}
