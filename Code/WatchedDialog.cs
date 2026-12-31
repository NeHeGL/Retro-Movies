// Shown when a movie is marked as watched: a rating and an optional note.
using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Layout;
using Avalonia.Media;

namespace RetroMovies;

internal sealed class WatchedDialog : Window
{
    private static readonly (UserRating Rating, string Emoji, string Name)[] Choices =
    {
        (UserRating.Love, "\u2764\uFE0F", "Loved it"), (UserRating.Like, "\U0001F44D", "Liked it"),
        (UserRating.Meh, "\U0001F937", "Undecided"), (UserRating.Dislike, "\U0001F44E", "Disliked it"),
        (UserRating.Barf, "\U0001F922", "Awful"),
    };

    public UserRating Rating { get; private set; }
    public string Note => note.Text ?? "";
    public bool Cancelled { get; private set; }     // closing the window any other way keeps the movie watched

    private readonly TextBox note;

    public WatchedDialog(string title, UserRating rating, string text)
    {
        Rating = rating;
        Title = $"{title} \u2014 Watched!";
        Width = 420;
        SizeToContent = SizeToContent.Height;
        CanResize = false;
        WindowStartupLocation = WindowStartupLocation.CenterOwner;
        Background = new SolidColorBrush(Color.FromRgb(22, 22, 40));

        var buttons = new List<(UserRating, Button)>();
        var row = new StackPanel { Orientation = Orientation.Horizontal, Spacing = 8 };
        void Highlight()
        {
            foreach (var (value, button) in buttons)
            {
                button.Background = new SolidColorBrush(value == Rating ? Color.FromRgb(255, 107, 53) : Color.FromRgb(30, 30, 52));
                // the heart is a plain symbol on some systems, so it is coloured here
                if (value == UserRating.Love)
                    button.Foreground = value == Rating ? Brushes.White : new SolidColorBrush(Color.FromRgb(230, 60, 70));
            }
        }
        foreach (var choice in Choices)
        {
            var button = new Button
            {
                Content = choice.Emoji, FontSize = 20, Width = 68, Height = 44,
                HorizontalContentAlignment = HorizontalAlignment.Center, VerticalContentAlignment = VerticalAlignment.Center,
            };
            ToolTip.SetTip(button, choice.Name);
            button.Click += (_, _) => { Rating = Rating == choice.Rating ? UserRating.None : choice.Rating; Highlight(); };
            buttons.Add((choice.Rating, button));
            row.Children.Add(button);
        }
        Highlight();

        note = new TextBox { Text = text, AcceptsReturn = true, TextWrapping = TextWrapping.Wrap, Height = 100 };
        var save = new Button { Content = "Save", Width = 90, HorizontalContentAlignment = HorizontalAlignment.Center };
        var cancel = new Button { Content = "Cancel", Width = 90, HorizontalContentAlignment = HorizontalAlignment.Center };
        save.Click += (_, _) => Close();
        cancel.Click += (_, _) => { Cancelled = true; Close(); };

        Content = new StackPanel
        {
            Margin = new Thickness(14), Spacing = 8,
            Children =
            {
                new TextBlock { Text = "Rate this movie:" }, row,
                new TextBlock { Text = "Notes (optional):", Margin = new Thickness(0, 6, 0, 0) }, note,
                new StackPanel
                {
                    Orientation = Orientation.Horizontal, Spacing = 10, HorizontalAlignment = HorizontalAlignment.Center,
                    Margin = new Thickness(0, 6, 0, 0), Children = { save, cancel },
                },
            },
        };
        Opened += (_, _) => { note.Focus(); note.CaretIndex = note.Text?.Length ?? 0; };
        KeyDown += (_, e) => { if (e.Key == Key.Escape) Close(); };
    }
}
