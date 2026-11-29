/*
 * browser_theme.cpp — theme style sheet, following GnuChanSettings system theme.
 */
#include "browser_theme.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTextStream>

static QString read_system_theme_name()
{
    const QString xdg = QString::fromLocal8Bit(qgetenv("XDG_CONFIG_HOME"));
    const QString path = !xdg.isEmpty()
        ? xdg + QStringLiteral("/GnuChanSettings/system.conf")
        : QDir::homePath() + QStringLiteral("/.config/GnuChanSettings/system.conf");
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QStringLiteral("Purple");
    QTextStream in(&file);
    QRegularExpression re(QStringLiteral("^\\s*ThemeColor\\s*=\\s*\"?([^\"\\n]+)\"?"));
    while (!in.atEnd()) {
        const QString line = in.readLine();
        const QRegularExpressionMatch m = re.match(line);
        if (m.hasMatch())
            return m.captured(1).trimmed();
    }
    return QStringLiteral("Purple");
}

static int hexv(QChar c)
{
    if (c >= '0' && c <= '9') return c.unicode() - '0';
    if (c >= 'a' && c <= 'f') return c.unicode() - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c.unicode() - 'A' + 10;
    return -1;
}

static QColor parse_hex(const QString &s)
{
    if (s.size() != 7 || s[0] != '#') return QColor("#c77dff");
    int r = hexv(s[1]) * 16 + hexv(s[2]);
    int g = hexv(s[3]) * 16 + hexv(s[4]);
    int b = hexv(s[5]) * 16 + hexv(s[6]);
    if (r < 0 || g < 0 || b < 0) return QColor("#c77dff");
    return QColor(r, g, b);
}

static QString mix_hex(const QString &base, const QString &neutral, int weight)
{
    QColor b = parse_hex(base), n = parse_hex(neutral);
    auto mixc = [weight](int nv, int bv) {
        return (nv * (100 - weight) + bv * weight + 50) / 100;
    };
    return QStringLiteral("#%1%2%3")
        .arg(mixc(n.red(), b.red()), 2, 16, QLatin1Char('0'))
        .arg(mixc(n.green(), b.green()), 2, 16, QLatin1Char('0'))
        .arg(mixc(n.blue(), b.blue()), 2, 16, QLatin1Char('0'));
}

QString browser_style_sheet()
{
    struct Spec { const char *name; const char *accent; bool light; bool neutral; };
    static const Spec specs[] = {
        {"Purple","#c77dff",false,false}, {"Black","#c4c4c4",false,true},
        {"White","#414141",true,true},    {"Gray","#a0a0a0",false,true},
        {"Blue","#55a5ff",false,false},   {"Green","#5bd27a",false,false},
        {"Orange","#ff9c52",false,false}, {"Yellow","#e7c43c",false,false},
        {"Red","#ff6678",false,false},    {"Pink","#ff78b7",false,false},
    };
    const QString name = read_system_theme_name();
    const Spec *spec = &specs[0];
    for (const auto &s : specs) {
        if (name == QString::fromLatin1(s.name)) { spec = &s; break; }
    }

    QString background, surface, surface2, accent, text, textDim, border;
    if (spec->light) {
        background = mix_hex(spec->accent, "#ffffff", 3);
        surface    = mix_hex(spec->accent, "#f0f0f0", 6);
        surface2   = mix_hex(spec->accent, "#e8e8e8", 10);
        border     = mix_hex(spec->accent, "#666666", 12);
        text       = mix_hex(spec->accent, "#171717", 4);
        textDim    = mix_hex(spec->accent, "#5a5a5a", 8);
        accent     = mix_hex(spec->accent, "#333333", 20);
    } else {
        const char *bg  = "#101010";
        const char *sb  = "#151515";
        const char *pn  = "#202020";
        const char *fd  = "#292929";
        const char *ed  = "#666666";
        const char *tx  = "#f5f5f5";
        const char *mu  = "#b8b8b8";
        const char *sel = "#383838";
        background = mix_hex(spec->accent, bg, 14);
        surface    = mix_hex(spec->accent, pn, 22);
        surface2   = mix_hex(spec->accent, sel, 68);
        border     = mix_hex(spec->accent, ed, 48);
        text       = mix_hex(spec->accent, tx, 10);
        textDim    = mix_hex(spec->accent, mu, 28);
        accent     = QString::fromLatin1(spec->accent);
        (void)sb; (void)fd;
    }
    if (QString::fromLatin1(spec->name) == QStringLiteral("Purple")) {
        background = "#1a0b2e"; surface = "#241033"; surface2 = "#32143f";
        border = "#7b2cbf"; text = "#e0c3fc"; textDim = "#9d7bba"; accent = "#c77dff";
    }

    return QStringLiteral(R"(
QMainWindow, QWidget { background: %1; color: %6; }

QToolBar {
    background: %2;
    border: 0px;
    border-bottom: 1px solid %7;
    spacing: 4px;
    padding: 4px;
}
QToolBar::separator { background: %7; width: 1px; margin: 4px 6px; }

QToolButton {
    background: transparent;
    color: %6;
    border: 1px solid transparent;
    border-radius: 6px;
    padding: 4px 10px;
    font-weight: 600;
}
QToolButton:hover { background: %3; border-color: %4; }
QToolButton:pressed { background: %3; }
QToolButton:disabled { color: %5; }

QLineEdit {
    background: %3;
    color: %6;
    border: 1px solid %7;
    border-radius: 8px;
    padding: 6px 10px;
    selection-background-color: %4;
    selection-color: %1;
}
QLineEdit:focus { border: 1px solid %4; }

QTabWidget::pane { border: 1px solid %7; top: -1px; }
QTabBar { background: %2; qproperty-drawBase: 0; }
QTabBar::tab {
    background: %3;
    color: %5;
    border: 1px solid %7;
    border-bottom: 0px;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
    padding: 6px 12px;
    margin-right: 2px;
    min-width: 90px;
}
QTabBar::tab:hover { background: %3; color: %6; }
QTabBar::tab:selected {
    background: %1;
    color: %6;
    border-color: %4;
    border-bottom: 2px solid %4;
}

QMenuBar { background: %2; color: %6; }
QMenuBar::item:selected { background: %4; color: %1; }
QMenu { background: %2; color: %6; border: 1px solid %7; padding: 4px; }
QMenu::item { padding: 6px 24px; border-radius: 4px; }
QMenu::item:selected { background: %4; color: %1; }

QStatusBar { background: %2; color: %5; border-top: 1px solid %7; }

QScrollBar:vertical { background: %1; width: 12px; margin: 0; }
QScrollBar::handle:vertical { background: %4; border-radius: 6px; min-height: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
QScrollBar:horizontal { background: %1; height: 12px; margin: 0; }
QScrollBar::handle:horizontal { background: %4; border-radius: 6px; min-width: 30px; }
)")
        .arg(background, surface, surface2, accent, textDim, text, border);
}
