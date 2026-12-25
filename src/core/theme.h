#pragma once

// Themes of Configurações > Tema (Rust theme.rs): the same 7 themes, names, role names and colors. The theme on
// screen is global, as the Rust palette(): the whole app takes the style sheet filled from it, and what Qt does not
// style reads palette() when it paints. The choice is kept in %APPDATA%\NMR5\nmr5-rtu-bitbyte-cpp.ini (QSettings ini).

#include <QString>

#include <array>
#include <optional>
#include <utility>

namespace theme {

/// Colors of one theme (0xRRGGBB).
struct Palette {
    /// Window background and text.
    quint32 bg;
    quint32 text;
    /// Secondary text (field labels, notes, shortcuts in the menus).
    quint32 muted;
    /// Table borders, row lines and section lines.
    quint32 line;
    /// Text fields: background, read-only background, border, border with the focus.
    quint32 field;
    quint32 fieldRo;
    quint32 fieldBorder;
    quint32 focus;
    /// Buttons that are not chosen, and the hover of buttons and menu entries.
    quint32 button;
    quint32 buttonBorder;
    quint32 hover;
    /// Tables: rows, every other row, header, selected cell.
    quint32 table;
    quint32 tableAlt;
    quint32 header;
    quint32 headerText;
    quint32 selected;
    quint32 selectedText;
    /// Text of the cells "Ir" found, with no background.
    quint32 found;
    /// Menu bar, open menus and hover texts; the Sobre and Gráfico windows.
    quint32 menu;
    quint32 dialog;
    /// Chosen option, Converter, chosen tab, scale line of the charts.
    quint32 primary;
    quint32 onPrimary;
    /// Inside / outside the scale, error messages, the 5 points of the charts.
    quint32 ok;
    quint32 bad;
    quint32 error;
    quint32 point;
    /// Grid lines of the charts.
    quint32 grid;
    /// Theme square and links, and the square under the mouse.
    quint32 accent;
    quint32 accentHover;
};

/// `fg` over `bg` with `alpha` of 255.
[[nodiscard]] constexpr quint32 mix(quint32 fg, quint32 bg, quint32 alpha)
{
    const auto channel = [&](int shift) { return (((fg >> shift) & 0xff) * alpha + ((bg >> shift) & 0xff) * (255 - alpha)) / 255; };
    return (channel(16) << 16) | (channel(8) << 8) | channel(0);
}

/// The dark base of the Python app with a theme's own colors on top: the roles it derives are filled here.
[[nodiscard]] constexpr Palette darkFamily(Palette p)
{
    p.fieldRo = p.field;
    p.focus = 0x6a737b;
    p.menu = p.bg;
    p.dialog = p.bg;
    p.grid = mix(p.text, p.bg, 40);
    return p;
}

struct Theme {
    /// Key kept in the settings file.
    const char* key;
    /// Name in the menu.
    const char* name;
    Palette palette;
};

/// The themes in the order of the menu.
inline constexpr std::array<Theme, 7> themes{{
    {"gruvbox", "Gruvbox",
     darkFamily({.bg = 0x282828, .text = 0xfbf1c7, .muted = 0xbdae93, .line = 0x665c54, .field = 0x1d2021,
                 .fieldBorder = 0x928374, .button = 0x3c3836, .buttonBorder = 0x665c54, .hover = 0x504945,
                 .table = 0x1d2021, .tableAlt = 0x282828, .header = 0x3c3836, .headerText = 0xfbf1c7,
                 .selected = 0x504945, .selectedText = 0xfabd2f, .found = 0xfabd2f, .primary = 0x458588,
                 .onPrimary = 0xfbf1c7, .ok = 0xb8bb26, .bad = 0xfb5a45, .error = 0xfb5a45, .point = 0x83a598,
                 .accent = 0xfe8019, .accentHover = 0xfabd2f})},
    {"dark", "Escuro",
     darkFamily({.bg = 0x202224, .text = 0xf1f3f5, .muted = 0xb8c0c7, .line = 0x4c535a, .field = 0x16181a,
                 .fieldBorder = 0x4b5158, .button = 0x4d5358, .buttonBorder = 0x626970, .hover = 0x5c646b,
                 .table = 0x151719, .tableAlt = 0x1b1e20, .header = 0x2f3438, .headerText = 0xf1f3f5,
                 .selected = 0x005f88, .selectedText = 0xffffff, .found = 0x9cc1ff, .primary = 0x3d6fd1,
                 .onPrimary = 0xffffff, .ok = 0x8fcf9f, .bad = 0xf08a8a, .error = 0xf08a8a, .point = 0x9cc1ff,
                 .accent = 0x7aa2f7, .accentHover = 0x9cc1ff})},
    {"light", "Claro",
     darkFamily({.bg = 0xf2f3f7, .text = 0x1f2a32, .muted = 0x5b6773, .line = 0xa9b2bd, .field = 0xffffff,
                 .fieldBorder = 0x9ca6b2, .button = 0xedf2f7, .buttonBorder = 0x9ca6b2, .hover = 0xe3e9f0,
                 .table = 0xf7f8fa, .tableAlt = 0xeceff4, .header = 0xe5eaf2, .headerText = 0x1f2a32,
                 .selected = 0xa0b7d6, .selectedText = 0x1f2a32, .found = 0x2563eb, .primary = 0x2563eb,
                 .onPrimary = 0xffffff, .ok = 0x2e6b3f, .bad = 0x8f2d2d, .error = 0xb91c1c, .point = 0x1e3a8a,
                 .accent = 0x2563eb, .accentHover = 0x3b82f6})},
    {"gray", "Cinza",
     darkFamily({.bg = 0xd8dce0, .text = 0x242c33, .muted = 0x4a535c, .line = 0x8f969f, .field = 0xffffff,
                 .fieldBorder = 0x8f969f, .button = 0xf0f2f5, .buttonBorder = 0x8f969f, .hover = 0xdfe3e8,
                 .table = 0xf5f6f8, .tableAlt = 0xedf0f3, .header = 0xd2d8de, .headerText = 0x20252b,
                 .selected = 0x8d99aa, .selectedText = 0x20252b, .found = 0x2563eb, .primary = 0x4b6f8f,
                 .onPrimary = 0xffffff, .ok = 0x2e6b3f, .bad = 0x8f2d2d, .error = 0xb91c1c, .point = 0x2d4a63,
                 .accent = 0x2d4a63, .accentHover = 0x4b6f8f})},
    {"blue", "Azul",
     darkFamily({.bg = 0x12324f, .text = 0xecf4ff, .muted = 0xc3d7ea, .line = 0x4d7190, .field = 0x163f5f,
                 .fieldBorder = 0x86aeca, .button = 0x2f6891, .buttonBorder = 0x4e7ca4, .hover = 0x3e84ad,
                 .table = 0x163f5f, .tableAlt = 0x194b75, .header = 0x275f87, .headerText = 0xecf4ff,
                 .selected = 0x2f6891, .selectedText = 0xecf4ff, .found = 0xfabd2f, .primary = 0x3e84ad,
                 .onPrimary = 0xffffff, .ok = 0x9fdcae, .bad = 0xffb0a8, .error = 0xffb0a8, .point = 0xcfe6ff,
                 .accent = 0x5fa8ff, .accentHover = 0x8fc2ff})},
    {"dracula", "Dracula",
     darkFamily({.bg = 0x282a36, .text = 0xf8f8f2, .muted = 0xc0c4d6, .line = 0x6272a4, .field = 0x191a21,
                 .fieldBorder = 0x6272a4, .button = 0x44475a, .buttonBorder = 0x6272a4, .hover = 0x6272a4,
                 .table = 0x191a21, .tableAlt = 0x21222c, .header = 0x343746, .headerText = 0xf8f8f2,
                 .selected = 0x44475a, .selectedText = 0xf1fa8c, .found = 0xf1fa8c, .primary = 0x6272a4,
                 .onPrimary = 0xf8f8f2, .ok = 0x50fa7b, .bad = 0xff5555, .error = 0xff5555, .point = 0x8be9fd,
                 .accent = 0xbd93f9, .accentHover = 0xff79c6})},
    // The look of the Rust app 1.0.0: white menu bar, fields, buttons, tables and windows on a light gray window.
    {"rust", "Rust",
     {.bg = 0xf2f3f7, .text = 0x1f2a32, .muted = 0x5b6773, .line = 0xa9b2bd, .field = 0xffffff,
      .fieldRo = 0xf6f7f9, .fieldBorder = 0xb8c0cc, .focus = 0x2563eb, .button = 0xffffff, .buttonBorder = 0xa9b2bd,
      .hover = 0xe8edf3, .table = 0xffffff, .tableAlt = 0xffffff, .header = 0xe8edf3, .headerText = 0x1f2a32,
      .selected = 0xdbe4f0, .selectedText = 0x1f2a32, .found = 0x2563eb, .menu = 0xffffff, .dialog = 0xffffff,
      .primary = 0x2563eb, .onPrimary = 0xffffff, .ok = 0x2e6b3f, .bad = 0x8f2d2d, .error = 0xb91c1c,
      .point = 0x1e3a8a, .grid = 0xe3e8ef, .accent = 0x2563eb, .accentHover = 0x3b82f6}},
}};

/// Theme of a first run (or of an unknown saved value): the app's own look.
inline constexpr std::size_t defaultTheme = 6;

/// Index in themes of the theme on screen.
[[nodiscard]] std::size_t current();
[[nodiscard]] const Palette& palette();
/// Show theme `index` (out of range: the default one).
void set(std::size_t index);
[[nodiscard]] std::optional<std::size_t> indexOf(const QString& key);

/// The roles of a palette by their style sheet name ("field_ro"), in the order of Palette.
[[nodiscard]] std::array<std::pair<QString, quint32>, 29> roles(const Palette& p);
/// "#rrggbb" of a color.
[[nodiscard]] QString hex(quint32 color);

/// Saved theme (QSettings ini of organization NMR5), or the default one (no file, unknown value).
[[nodiscard]] std::size_t load();
/// Keep theme `index` for the next run; false when the file could not be written (only the choice is lost).
bool save(std::size_t index);

/// The app's style sheet (":/style.qss") with every "$role" filled from the palette on screen.
[[nodiscard]] QString styleSheet();

} // namespace theme
