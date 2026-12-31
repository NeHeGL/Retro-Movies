// The wall of movie cards. Only the cards on screen are drawn, so thousands stay quick.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Media;
using System.Globalization;

namespace RetroMovies;

internal sealed class Section
{
    public string Name = "";
    public List<Movie> Movies = new();
    public double Top;
}

internal sealed class MovieGrid : Control
{
    private const double CardWidth = 220, PosterHeight = 260, CardHeight = 454, Gap = 14, Margin_ = 16, HeadingHeight = 40;

    private readonly UserData data;
    private readonly Posters posters;
    private List<Section> sections = new();
    private Movie? hover, selected;
    private double viewTop, viewHeight = 900;

    public event Action<Movie>? Clicked;

    public MovieGrid(UserData data, Posters posters)
    {
        this.data = data;
        this.posters = posters;
        Focusable = true;
        ClipToBounds = true;
        posters.Arrived += InvalidateVisual;
    }

    public void Show(List<Section> list)
    {
        sections = list;
        hover = selected = null;
        InvalidateMeasure();
        InvalidateVisual();
    }

    /// The part of the grid now visible, told by the scroll viewer.
    public void SetViewport(double top, double height)
    {
        viewTop = top;
        viewHeight = height;
        InvalidateVisual();
    }

    private int Columns(double width) => Math.Max(1, (int)((width - 2 * Margin_ + Gap) / (CardWidth + Gap)));

    private double Layout(double width)
    {
        int columns = Columns(width);
        double y = Margin_;
        foreach (var s in sections)
        {
            s.Top = y;
            y += HeadingHeight + (s.Movies.Count + columns - 1) / columns * (CardHeight + Gap) + Gap;
        }
        return y;
    }

    protected override Size MeasureOverride(Size available)
    {
        double width = double.IsInfinity(available.Width) ? 1200 : available.Width;
        return new Size(width, Layout(width));
    }

    private Rect CardAt(Section section, int index)
    {
        int columns = Columns(Bounds.Width);
        double gap = columns > 1 ? Math.Max(Gap, (Bounds.Width - 2 * Margin_ - columns * CardWidth) / (columns - 1)) : Gap;
        return new Rect(Margin_ + index % columns * (CardWidth + gap),
                        section.Top + HeadingHeight + index / columns * (CardHeight + Gap), CardWidth, CardHeight);
    }

    private Movie? MovieUnder(Point p)
    {
        foreach (var s in sections)
            for (int i = 0; i < s.Movies.Count; i++)
                if (CardAt(s, i).Contains(p))
                    return s.Movies[i];
        return null;
    }

    // ── Drawing ─────────────────────────────────────────────────────────────
    private static SolidColorBrush Rgb(byte r, byte g, byte b) => new(Color.FromRgb(r, g, b));

    private static FormattedText Words(string text, double size, IBrush brush, double width, int lines,
                                       FontWeight weight = FontWeight.Normal)
    {
        var words = new FormattedText(text, CultureInfo.CurrentCulture, FlowDirection.LeftToRight,
            new Typeface(FontFamily.Default, FontStyle.Normal, weight), size, brush)
        {
            MaxTextWidth = Math.Max(1, width),
            Trimming = TextTrimming.WordEllipsis,
        };
        words.MaxLineCount = lines;
        return words;
    }

    private static void Centred(DrawingContext g, FormattedText words, Rect box) =>
        g.DrawText(words, new Point(box.X + (box.Width - words.Width) / 2, box.Y + (box.Height - words.Height) / 2));

    public override void Render(DrawingContext g)
    {
        double bottom = viewTop + viewHeight;
        g.FillRectangle(Rgb(13, 13, 26), new Rect(Bounds.Size));
        if (sections.Count == 0)
        {
            Centred(g, Words("No movies match your filters", 15, Rgb(110, 110, 140), Bounds.Width, 1),
                    new Rect(0, viewTop, Bounds.Width, viewHeight));
            return;
        }
        Layout(Bounds.Width);
        foreach (var s in sections)
        {
            if (s.Top + HeadingHeight >= viewTop && s.Top < bottom)
            {
                g.DrawText(Words(s.Name, 21, Rgb(255, 220, 0), Bounds.Width - 2 * Margin_, 1, FontWeight.Bold),
                           new Point(Margin_ + 4, s.Top + 6));
                g.FillRectangle(Rgb(80, 70, 20), new Rect(Margin_, s.Top + HeadingHeight - 3, Bounds.Width - 2 * Margin_, 2));
            }
            for (int i = 0; i < s.Movies.Count; i++)
            {
                var card = CardAt(s, i);
                if (card.Bottom < viewTop) continue;
                if (card.Y > bottom) break;
                DrawCard(g, s.Movies[i], card);
            }
        }
    }

    private void DrawCard(DrawingContext g, Movie m, Rect r)
    {
        bool watched = data.Watched.Contains(m.Id), over = ReferenceEquals(m, hover);
        var edge = watched ? Color.FromRgb(39, 210, 100) : over ? Color.FromRgb(90, 110, 200) : Color.FromRgb(42, 42, 64);
        if (watched || over)
            for (int i = watched ? 4 : 2; i >= 1; i--)
                g.DrawRectangle(new Pen(new SolidColorBrush(edge, 0.45 / i)), r.Inflate(i));
        g.DrawRectangle(watched ? Rgb(22, 30, 22) : over ? Rgb(24, 24, 40) : Rgb(22, 22, 37), new Pen(new SolidColorBrush(edge)), r);

        var poster = new Rect(r.X + 1, r.Y + 1, r.Width - 2, PosterHeight - 1);
        if (posters.Get(m) is { } picture)
            g.DrawImage(picture, new Rect(picture.Size), poster);
        else
        {
            g.FillRectangle(Rgb(20, 20, 46), poster);
            Centred(g, Words(m.Title.Length > 0 ? m.Title[..1] : "?", 56, Rgb(52, 52, 90), 100, 1, FontWeight.Bold), poster);
        }

        double inner = r.Width - 12, y = r.Y + PosterHeight + 6;
        var title = Words(m.Title, 13, Rgb(255, 245, 180), inner, 2, FontWeight.SemiBold);
        g.DrawText(title, new Point(r.X + 6, y));
        y += title.Height + 2;

        g.DrawText(Words(m.Year.ToString(), 12, Rgb(80, 220, 120), inner, 1), new Point(r.X + 6, y));
        if (m.Revenue > 0)
        {
            var money = Words(Money(m.AdjustedRevenue > 0 ? m.AdjustedRevenue : m.Revenue), 12, Rgb(255, 185, 0), inner, 1);
            g.DrawText(money, new Point(r.Right - 6 - money.Width, y));
        }
        y += 20;

        int lines = Math.Max(1, (int)((r.Bottom - 6 - y) / 16));
        data.Comments.TryGetValue(m.Id, out string? note);
        if (over && !string.IsNullOrEmpty(note))    // the user's note takes the description's place
        {
            g.FillRectangle(Rgb(14, 14, 34), new Rect(r.X + 1, y - 3, r.Width - 2, r.Bottom - y + 2));
            g.FillRectangle(Rgb(80, 100, 200), new Rect(r.X + 1, y - 3, r.Width - 2, 1));
            g.DrawText(Words(note, 12, Rgb(200, 210, 255), inner, lines), new Point(r.X + 6, y));
        }
        else if (m.Description.Length > 0)
            g.DrawText(Words(m.Description, 12, Rgb(160, 160, 185), inner, lines), new Point(r.X + 6, y));

        if (watched && data.Ratings.TryGetValue(m.Id, out var rating) && rating != UserRating.None)
        {
            var (emoji, colour) = Badge(rating);
            var badge = new Rect(r.Right - 42, r.Y + 6, 36, 36);
            g.DrawRectangle(colour, new Pen(Brushes.Black), badge);
            Centred(g, Words(emoji, 20, Brushes.White, 36, 1), badge);
        }
        if (data.Skipping.Contains(m.Id))
        {
            var bar = new Rect(r.X, r.Y, r.Width, 18);
            g.FillRectangle(Rgb(192, 57, 43), bar);
            Centred(g, Words("NOT INTERESTED", 12, Brushes.White, r.Width, 1), bar);
        }
    }

    private static (string, IBrush) Badge(UserRating rating) => rating switch
    {
        UserRating.Love => ("\u2764\uFE0F", Rgb(180, 30, 30)),
        UserRating.Like => ("\U0001F44D", Rgb(160, 130, 0)),
        UserRating.Meh => ("\U0001F937", Rgb(60, 60, 140)),
        UserRating.Dislike => ("\U0001F44E", Rgb(80, 80, 80)),
        _ => ("\U0001F922", Rgb(30, 120, 30)),
    };

    private static string Money(long r) => r >= 1_000_000_000 ? FormattableString.Invariant($"${r / 1e9:0.00}B")
        : r >= 1_000_000 ? FormattableString.Invariant($"${r / 1e6:0}M") : $"${r}";

    // ── Mouse and keyboard ──────────────────────────────────────────────────
    protected override void OnPointerMoved(PointerEventArgs e)
    {
        var movie = MovieUnder(e.GetPosition(this));
        if (ReferenceEquals(movie, hover)) return;
        hover = movie;
        InvalidateVisual();
    }

    protected override void OnPointerExited(PointerEventArgs e)
    {
        hover = null;
        InvalidateVisual();
    }

    protected override void OnPointerPressed(PointerPressedEventArgs e)
    {
        Focus();
        var movie = MovieUnder(e.GetPosition(this));
        var buttons = e.GetCurrentPoint(this).Properties;
        if (movie != null && buttons.IsLeftButtonPressed)
            Clicked?.Invoke(movie);
        else if (movie != null && buttons.IsRightButtonPressed)
            ShowMenu(movie);
        else
            selected = null;
        e.Handled = true;
    }

    private void ShowMenu(Movie movie)
    {
        selected = movie;
        MenuItem Item(string text, Action act)
        {
            var item = new MenuItem { Header = text };
            item.Click += (_, _) => { act(); Changed(); };
            return item;
        }
        var menu = new ContextMenu
        {
            ItemsSource = new Control[]
            {
                Item((data.Watched.Contains(movie.Id) ? "\u2714 " : "    ") + "Watched", () => ToggleWatched(movie)),
                Item((data.Skipping.Contains(movie.Id) ? "\u2714 " : "    ") + "Not Interested", () => ToggleSkipping(movie)),
                new Separator(),
                Item("    Clear", () => { data.Watched.Remove(movie.Id); data.Skipping.Remove(movie.Id); }),
            },
        };
        menu.Open(this);
    }

    private void ToggleWatched(Movie m)
    {
        if (!data.Watched.Remove(m.Id)) { data.Watched.Add(m.Id); data.Skipping.Remove(m.Id); }
    }

    private void ToggleSkipping(Movie m)
    {
        if (!data.Skipping.Remove(m.Id)) { data.Skipping.Add(m.Id); data.Watched.Remove(m.Id); }
    }

    private void Changed()
    {
        data.Save();
        InvalidateVisual();
    }

    protected override void OnKeyDown(KeyEventArgs e)
    {
        if (selected == null) return;
        if (e.Key is Key.W or Key.Enter) ToggleWatched(selected);
        else if (e.Key is Key.Delete or Key.X) ToggleSkipping(selected);
        else return;
        Changed();
        e.Handled = true;
    }
}
