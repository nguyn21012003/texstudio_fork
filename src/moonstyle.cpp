#include "moonstyle.h"
#include <algorithm>

#include "qformat.h"
#include "qformatscheme.h"
#include "qdocument.h"
#include "qeditor.h"
#include "widgets/qlinenumberpanel.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileSystemModel>
#include <QFontDatabase>
#include <QPainter>
#include <QSvgRenderer>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSignalBlocker>
#include <QSlider>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// ---------------------------------------------------------------------------
// Settings persistence
// ---------------------------------------------------------------------------
void MoonSettings::load(QSettings *settings)
{
    if (!settings) return;
    themeId = settings->value(QStringLiteral("MoonStyle/Theme"), QStringLiteral("tokyonight_moon")).toString();
    uiFontFamily = settings->value(QStringLiteral("MoonStyle/UiFont"), QString()).toString();
    smoothCursor = settings->value(QStringLiteral("MoonStyle/SmoothCursor"), true).toBool();
    lineNumberMode = qBound(0, settings->value(QStringLiteral("MoonStyle/LineNumberMode"), 0).toInt(), 2);
    opacity = qBound(50, settings->value(QStringLiteral("MoonStyle/Opacity"), 100).toInt(), 100);
    blurMode = qBound(0, settings->value(QStringLiteral("MoonStyle/BlurMode"), 0).toInt(), 3);
    glassOpacity = qBound(35, settings->value(QStringLiteral("MoonStyle/GlassOpacity"), 78).toInt(), 100);
    autoCompile = settings->value(QStringLiteral("MoonStyle/AutoCompile"), false).toBool();
    autoCompileDelayMs = qBound(1000, settings->value(QStringLiteral("MoonStyle/AutoCompileDelayMs"), 10000).toInt(), 30000);
    autoOpenLogOnError = settings->value(QStringLiteral("MoonStyle/AutoOpenLogOnError"), false).toBool();
    minimalUI = settings->value(QStringLiteral("MoonStyle/MinimalUI"), true).toBool();
    hideStatusBar = settings->value(QStringLiteral("MoonStyle/HideStatusBar"), true).toBool();
    hideMenuBar = settings->value(QStringLiteral("MoonStyle/HideMenuBar"), true).toBool();
    sidebarVisible = settings->value(QStringLiteral("MoonStyle/SidebarVisible"), true).toBool();
    sidebarWidth = qBound(160, settings->value(QStringLiteral("MoonStyle/SidebarWidth"), 240).toInt(), 520);
    editorZoomOffset = qBound(-10, settings->value(QStringLiteral("MoonStyle/EditorZoomOffset"), 0).toInt(), 30);
    sidebarSplitterState = settings->value(QStringLiteral("MoonStyle/SidebarSplitterState")).toByteArray();
}

void MoonSettings::save(QSettings *settings) const
{
    if (!settings) return;
    settings->setValue(QStringLiteral("MoonStyle/Theme"), themeId);
    settings->setValue(QStringLiteral("MoonStyle/UiFont"), uiFontFamily);
    settings->setValue(QStringLiteral("MoonStyle/SmoothCursor"), smoothCursor);
    settings->setValue(QStringLiteral("MoonStyle/LineNumberMode"), lineNumberMode);
    settings->setValue(QStringLiteral("MoonStyle/Opacity"), opacity);
    settings->setValue(QStringLiteral("MoonStyle/BlurMode"), blurMode);
    settings->setValue(QStringLiteral("MoonStyle/GlassOpacity"), glassOpacity);
    settings->setValue(QStringLiteral("MoonStyle/AutoCompile"), autoCompile);
    settings->setValue(QStringLiteral("MoonStyle/AutoCompileDelayMs"), autoCompileDelayMs);
    settings->setValue(QStringLiteral("MoonStyle/AutoOpenLogOnError"), autoOpenLogOnError);
    settings->setValue(QStringLiteral("MoonStyle/MinimalUI"), minimalUI);
    settings->setValue(QStringLiteral("MoonStyle/HideStatusBar"), hideStatusBar);
    settings->setValue(QStringLiteral("MoonStyle/HideMenuBar"), hideMenuBar);
    settings->setValue(QStringLiteral("MoonStyle/SidebarVisible"), sidebarVisible);
    settings->setValue(QStringLiteral("MoonStyle/SidebarWidth"), sidebarWidth);
    settings->setValue(QStringLiteral("MoonStyle/EditorZoomOffset"), editorZoomOffset);
    settings->setValue(QStringLiteral("MoonStyle/SidebarSplitterState"), sidebarSplitterState);
}

// ---------------------------------------------------------------------------
// Clean File Tree Proxy (hides noisy LaTeX build artifacts like Texifier)
// ---------------------------------------------------------------------------
MoonFilesFilterProxy::MoonFilesFilterProxy(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

bool MoonFilesFilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    auto *fs = qobject_cast<QFileSystemModel *>(sourceModel());
    if (!fs) return true;
    const QModelIndex idx = fs->index(sourceRow, 0, sourceParent);
    if (!idx.isValid()) return true;
    if (fs->isDir(idx)) {
        const QString name = fs->fileName(idx);
        return name != QLatin1String(".git") && name != QLatin1String("__pycache__");
    }
    const QString name = fs->fileName(idx).toLower();
    if (name.endsWith(QLatin1String(".synctex.gz"))
        || name.endsWith(QLatin1String(".synctex(busy)"))
        || name.endsWith(QLatin1String(".run.xml"))
        || name.endsWith(QLatin1String(".fdb_latexmk"))) {
        return false;
    }
    static const QSet<QString> hiddenExts = {
        QStringLiteral("aux"), QStringLiteral("log"), QStringLiteral("fls"),
        QStringLiteral("out"), QStringLiteral("toc"), QStringLiteral("lof"),
        QStringLiteral("lot"), QStringLiteral("bbl"), QStringLiteral("blg"),
        QStringLiteral("bcf"), QStringLiteral("nav"), QStringLiteral("snm"),
        QStringLiteral("vrb"), QStringLiteral("xdv"), QStringLiteral("idx"),
        QStringLiteral("ilg"), QStringLiteral("ind"), QStringLiteral("dvi"),
        QStringLiteral("bak"), QStringLiteral("tmp"), QStringLiteral("thm"),
        QStringLiteral("acn"), QStringLiteral("acr"), QStringLiteral("alg"),
        QStringLiteral("glg"), QStringLiteral("glo"), QStringLiteral("gls"),
        QStringLiteral("ist"), QStringLiteral("lol"), QStringLiteral("brf"),
        QStringLiteral("spl"), QStringLiteral("synctex")
    };
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    if (dot > 0) {
        const QString ext = name.mid(dot + 1);
        if (hiddenExts.contains(ext)) return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// 16 Curated Themes (Official Palettes + Pure Black OLED + VS Code HC)
// ---------------------------------------------------------------------------
const QList<MoonTheme> &MoonStyleManager::themes()
{
    static const QList<MoonTheme> list = {
        {
            "tokyonight_moon", "Tokyo Night — Moon", false, false,
            "#1e2030", "#222436", "#26293e", "#2f334d", "#2d3f76", "#3e68d7", "#3b4261",
            "#c8d3f5", "#828bb8", "#636da6",
            "#82aaff", "#86e1fc", "#4fd6be", "#c3e88d", "#ffc777", "#ff966c", "#c099ff", "#ff757f"
        },
        {
            "pure_black_oled", "Pure Black — OLED", false, false,
            "#000000", "#000000", "#0a0a0e", "#14141b", "#1d2842", "#2563eb", "#1e1e28",
            "#e6e8f0", "#9aa0b4", "#5a6078",
            "#7aa2f7", "#7dcfff", "#5de4c7", "#a6e3a1", "#f9e2af", "#ff9e64", "#c099ff", "#f7768e"
        },
        {
            "tokyonight_night", "Tokyo Night — Night", false, false,
            "#16161e", "#1a1b26", "#1f2335", "#292e42", "#283457", "#3d59a1", "#2f3549",
            "#c0caf5", "#a9b1d6", "#565f89",
            "#7aa2f7", "#7dcfff", "#1abc9c", "#9ece6a", "#e0af68", "#ff9e64", "#bb9af7", "#f7768e"
        },
        {
            "tokyonight_storm", "Tokyo Night — Storm", false, false,
            "#1f2335", "#24283b", "#292e42", "#343b58", "#2e3c64", "#3d59a1", "#3b4261",
            "#c0caf5", "#a9b1d6", "#565f89",
            "#7aa2f7", "#7dcfff", "#1abc9c", "#9ece6a", "#e0af68", "#ff9e64", "#bb9af7", "#f7768e"
        },
        {
            "catppuccin_mocha", "Catppuccin — Mocha", false, false,
            "#181825", "#1e1e2e", "#252538", "#313244", "#45475a", "#585b70", "#313244",
            "#cdd6f4", "#a6adc8", "#6c7086",
            "#89b4fa", "#89dceb", "#94e2d5", "#a6e3a1", "#f9e2af", "#fab387", "#cba6f7", "#f38ba8"
        },
        {
            "catppuccin_macchiato", "Catppuccin — Macchiato", false, false,
            "#1e2030", "#24273a", "#2b2f45", "#363a4f", "#494d64", "#5b6078", "#363a4f",
            "#cad3f5", "#a5adcb", "#6e738d",
            "#8aadf4", "#91d7e3", "#8bd5ca", "#a6da95", "#eed49f", "#f5a97f", "#c6a0f6", "#ed8796"
        },
        {
            "catppuccin_latte", "Catppuccin — Latte (Light)", true, false,
            "#e6e9ef", "#eff1f5", "#e6e9ef", "#dce0e8", "#bcc0cc", "#1e66f5", "#ccd0da",
            "#4c4f69", "#6c6f85", "#8c8fa1",
            "#1e66f5", "#04a5e5", "#179299", "#40a02b", "#df8e1d", "#fe640b", "#8839ef", "#d20f39"
        },
        {
            "vscode_dark_hc", "VS Code Dark High Contrast", false, true,
            "#000000", "#000000", "#0a0a0a", "#141414", "#264f78", "#004b72", "#6fc3df",
            "#ffffff", "#e5e5e5", "#7ca668",
            "#569cd6", "#9cdcfe", "#4ec9b0", "#b5cea8", "#dcdcaa", "#ce9178", "#c586c0", "#f44747"
        },
        {
            "vscode_light_hc", "VS Code Light High Contrast", true, true,
            "#ffffff", "#ffffff", "#f5f5f5", "#e8f2ff", "#b5d5ff", "#0f4a85", "#0f4a85",
            "#000000", "#292929", "#008000",
            "#0000ff", "#0070c1", "#267f99", "#098658", "#795e26", "#a31515", "#af00db", "#cd3131"
        },
        {
            "dracula", "Dracula", false, false,
            "#21222c", "#282a36", "#2e303e", "#383b4d", "#44475a", "#6272a4", "#44475a",
            "#f8f8f2", "#bd93f9", "#6272a4",
            "#8be9fd", "#8be9fd", "#50fa7b", "#50fa7b", "#f1fa8c", "#ffb86c", "#ff79c6", "#ff5555"
        },
        {
            "nord", "Nord", false, false,
            "#272c36", "#2e3440", "#353c4a", "#3b4252", "#434c5e", "#5e81ac", "#434c5e",
            "#eceff4", "#d8dee9", "#616e88",
            "#81a1c1", "#88c0d0", "#8fbcbb", "#a3be8c", "#ebcb8b", "#d08770", "#b48ead", "#bf616a"
        },
        {
            "gruvbox_dark", "Gruvbox — Dark", false, false,
            "#1d2021", "#282828", "#32302f", "#3c3836", "#504945", "#458588", "#504945",
            "#ebdbb2", "#d5c4a1", "#928374",
            "#83a598", "#8ec07c", "#8ec07c", "#b8bb26", "#fabd2f", "#fe8019", "#d3869b", "#fb4934"
        },
        {
            "onedark_pro", "One Dark Pro", false, false,
            "#21252b", "#282c34", "#2c313c", "#323842", "#3e4451", "#3b6ea8", "#3e4451",
            "#abb2bf", "#828997", "#5c6370",
            "#61afef", "#56b6c2", "#56b6c2", "#98c379", "#e5c07b", "#d19a66", "#c678dd", "#e06c75"
        },
        {
            "kanagawa_wave", "Kanagawa — Wave", false, false,
            "#16161d", "#1f1f28", "#262632", "#2a2a37", "#2d4f67", "#2d4f67", "#363646",
            "#dcd7ba", "#c8c093", "#727169",
            "#7e9cd8", "#7fb4ca", "#6a9589", "#98bb6c", "#e6c384", "#ffa066", "#957fb8", "#e82424"
        },
        {
            "rose_pine_moon", "Rosé Pine — Moon", false, false,
            "#1f1d2e", "#232136", "#2a273f", "#393552", "#44415a", "#3e8fb0", "#393552",
            "#e0def4", "#908caa", "#6e6a86",
            "#3e8fb0", "#9ccfd8", "#9ccfd8", "#a3be8c", "#f6c177", "#ea9a97", "#c4a7e7", "#eb6f92"
        },
        {
            "everforest_dark", "Everforest — Dark", false, false,
            "#232a2e", "#2d353b", "#343f44", "#3d484d", "#475258", "#425047", "#475258",
            "#d3c6aa", "#9da9a0", "#7a8478",
            "#7fbbb3", "#83c092", "#83c092", "#a7c080", "#dbbc7f", "#e69875", "#d699b6", "#e67e80"
        },
    };
    return list;
}

MoonTheme MoonStyleManager::themeById(const QString &id)
{
    for (const MoonTheme &t : themes()) {
        if (t.id == id) return t;
    }
    return themes().first();
}

QString MoonStyleManager::resolveMonoFontFamily()
{
    static QString cached;
    if (!cached.isEmpty()) return cached;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QStringList installed = QFontDatabase::families();
#else
    const QStringList installed = QFontDatabase().families();
#endif
    const QStringList candidates = {
        QStringLiteral("VictorMono NF"),
        QStringLiteral("VictorMono Nerd Font"),
        QStringLiteral("VictorMono NFM"),
        QStringLiteral("Cascadia Mono"),
        QStringLiteral("Consolas"),
    };
    for (const QString &cand : candidates) {
        if (installed.contains(cand, Qt::CaseInsensitive)) {
            cached = cand;
            return cached;
        }
    }
    cached = QStringLiteral("Consolas");
    return cached;
}

QString MoonStyleManager::resolveUiFontFamily(const QString &preferred)
{
    static bool localFontsLoaded = false;
    if (!localFontsLoaded) {
        localFontsLoaded = true;
        QDir fontDir(QCoreApplication::applicationDirPath() + QStringLiteral("/fonts"));
        if (fontDir.exists()) {
            const QStringList files = fontDir.entryList(QStringList() << QStringLiteral("*.ttf") << QStringLiteral("*.otf"), QDir::Files);
            for (const QString &f : files) {
                QFontDatabase::addApplicationFont(fontDir.absoluteFilePath(f));
            }
        }
    }
    if (!preferred.isEmpty()) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const QStringList installed = QFontDatabase::families();
#else
        const QStringList installed = QFontDatabase().families();
#endif
        for (const QString &fam : installed) {
            if (fam.compare(preferred, Qt::CaseInsensitive) == 0) {
                return fam;
            }
        }
    }
    if (qApp && !qApp->font().family().isEmpty()) {
        return qApp->font().family();
    }
    return QStringLiteral("Segoe UI");
}

QIcon MoonStyleManager::makeIcon(const QString &name, const QString &colorHex, int sizePx)
{
    QString body;
    if (name == QLatin1String("sidebar")) {
        body = QStringLiteral(
            "<rect x='3' y='3.5' width='18' height='17' rx='2.5'/>"
            "<line x1='9.2' y1='3.5' x2='9.2' y2='20.5'/>");
    } else if (name == QLatin1String("menu")) {
        body = QStringLiteral(
            "<line x1='4' y1='6.5' x2='20' y2='6.5'/>"
            "<line x1='4' y1='12' x2='20' y2='12'/>"
            "<line x1='4' y1='17.5' x2='20' y2='17.5'/>");
    } else if (name == QLatin1String("new")) {
        body = QStringLiteral(
            "<path d='M14 2.5H6.5A2 2 0 0 0 4.5 4.5v15a2 2 0 0 0 2 2h11a2 2 0 0 0 2-2V8Z'/>"
            "<polyline points='14 2.5 14 8 19.5 8'/>"
            "<line x1='12' y1='12' x2='12' y2='17.5'/>"
            "<line x1='9.25' y1='14.75' x2='14.75' y2='14.75'/>");
    } else if (name == QLatin1String("open")) {
        body = QStringLiteral(
            "<path d='M3.5 6.5A2 2 0 0 1 5.5 4.5h4.2l1.8 2.2h7a2 2 0 0 1 2 2v8.8a2 2 0 0 1-2 2h-13a2 2 0 0 1-2-2Z'/>");
    } else if (name == QLatin1String("save")) {
        body = QStringLiteral(
            "<path d='M5 3.5h11.5L20 7v12a1.5 1.5 0 0 1-1.5 1.5h-13A1.5 1.5 0 0 1 4 19V5A1.5 1.5 0 0 1 5 3.5Z'/>"
            "<path d='M8 3.5v4.5h7V3.5'/>"
            "<rect x='7.5' y='13' width='9' height='7.5' rx='1'/>");
    } else if (name == QLatin1String("play")) {
        body = QStringLiteral(
            "<polygon points='7,4.8 19.2,12 7,19.2' fill='%1' stroke='%1' stroke-width='1.5' stroke-linejoin='round'/>").arg(colorHex);
    } else if (name == QLatin1String("stop")) {
        body = QStringLiteral(
            "<rect x='6' y='6' width='12' height='12' rx='2.2' fill='%1' stroke='none'/>").arg(colorHex);
    } else if (name == QLatin1String("auto")) {
        body = QStringLiteral(
            "<polygon points='13 2.8 4.8 13.4 11.6 13.4 10.6 21.2 19.2 10.6 12.4 10.6 13 2.8'/>");
    } else if (name == QLatin1String("pdf")) {
        body = QStringLiteral(
            "<rect x='3.5' y='3.5' width='17' height='17' rx='2.5'/>"
            "<line x1='12' y1='3.5' x2='12' y2='20.5'/>"
            "<line x1='15' y1='8.5' x2='18' y2='8.5'/>"
            "<line x1='15' y1='12' x2='18' y2='12'/>"
            "<line x1='15' y1='15.5' x2='17.2' y2='15.5'/>");
    } else if (name == QLatin1String("themes")) {
        body = QStringLiteral(
            "<circle cx='12' cy='12' r='8.5'/>"
            "<path d='M12 3.5a8.5 8.5 0 0 1 0 17Z' fill='%1' stroke='none' opacity='0.85'/>").arg(colorHex);
    } else if (name == QLatin1String("up")) {
        body = QStringLiteral(
            "<polyline points='7 11 12 6 17 11'/>"
            "<line x1='12' y1='6.5' x2='12' y2='18'/>");
    } else if (name == QLatin1String("dot")) {
        body = QStringLiteral(
            "<circle cx='12' cy='12' r='4.2' fill='%1' stroke='none'/>").arg(colorHex);
    } else if (name == QLatin1String("search")) {
        body = QStringLiteral(
            "<circle cx='11' cy='11' r='6.5'/>"
            "<line x1='16.2' y1='16.2' x2='20.5' y2='20.5'/>");
    } else if (name == QLatin1String("folder-reveal")) {
        body = QStringLiteral(
            "<path d='M3.5 6.5A2 2 0 0 1 5.5 4.5h4.2l1.8 2.2h7a2 2 0 0 1 2 2v8.8a2 2 0 0 1-2 2h-13a2 2 0 0 1-2-2Z'/>"
            "<polyline points='11.5 11.5 15 11.5 15 15'/>"
            "<line x1='9.5' y1='17' x2='15' y2='11.5'/>");
    } else if (name == QLatin1String("share")) {
        body = QStringLiteral(
            "<path d='M8 9.5H6.5a1.5 1.5 0 0 0-1.5 1.5v8a1.5 1.5 0 0 0 1.5 1.5h11a1.5 1.5 0 0 0 1.5-1.5v-8a1.5 1.5 0 0 0-1.5-1.5H16'/>"
            "<polyline points='8.5 6 12 2.5 15.5 6'/>"
            "<line x1='12' y1='3' x2='12' y2='14'/>");
    } else if (name == QLatin1String("sliders")) {
        body = QStringLiteral(
            "<line x1='6' y1='3.5' x2='6' y2='20.5'/><line x1='12' y1='3.5' x2='12' y2='20.5'/><line x1='18' y1='3.5' x2='18' y2='20.5'/>"
            "<line x1='4' y1='15' x2='8' y2='15'/><line x1='10' y1='8' x2='14' y2='8'/><line x1='16' y1='13' x2='20' y2='13'/>");
    } else if (name == QLatin1String("check-circle")) {
        body = QStringLiteral(
            "<circle cx='12' cy='12' r='8.5'/>"
            "<polyline points='8.2 12.3 10.9 15 15.9 9.6'/>");
    } else if (name == QLatin1String("pdf-zoom-in") || name == QLatin1String("pdf-zoom-out") || name == QLatin1String("pdf-magnify")) {
        body = QStringLiteral("<circle cx='10.5' cy='10.5' r='6.5'/><line x1='15.3' y1='15.3' x2='20.5' y2='20.5'/>");
        if (name != QLatin1String("pdf-magnify")) body += QStringLiteral("<line x1='7.8' y1='10.5' x2='13.2' y2='10.5'/>");
        if (name == QLatin1String("pdf-zoom-in")) body += QStringLiteral("<line x1='10.5' y1='7.8' x2='10.5' y2='13.2'/>");
    } else if (name == QLatin1String("pdf-hand")) {
        body = QStringLiteral(
            "<path d='M8 12V5.5a1.5 1.5 0 0 1 3 0V11'/><path d='M11 10.5V4a1.5 1.5 0 0 1 3 0v6.5'/>"
            "<path d='M14 10.5V5.5a1.5 1.5 0 0 1 3 0V14a6.5 6.5 0 0 1-6.5 6.5h-.5a6 6 0 0 1-4.6-2.2L3.6 15a1.6 1.6 0 0 1 2.5-2L8 15'/>");
    } else if (name == QLatin1String("pdf-cursor")) {
        body = QStringLiteral("<polygon points='6 3.5 6 18.5 10 14.5 13 20.5 15.2 19.4 12.3 13.6 18 13.6 6 3.5'/>");
    } else if (name == QLatin1String("pdf-first")) {
        body = QStringLiteral("<polyline points='12.5 6 6.5 12 12.5 18'/><polyline points='18.5 6 12.5 12 18.5 18'/>");
    } else if (name == QLatin1String("pdf-last")) {
        body = QStringLiteral("<polyline points='5.5 6 11.5 12 5.5 18'/><polyline points='11.5 6 17.5 12 11.5 18'/>");
    } else if (name == QLatin1String("pdf-prev")) {
        body = QStringLiteral("<polyline points='15 5.5 8.5 12 15 18.5'/>");
    } else if (name == QLatin1String("pdf-next")) {
        body = QStringLiteral("<polyline points='9 5.5 15.5 12 9 18.5'/>");
    } else if (name == QLatin1String("pdf-back")) {
        body = QStringLiteral("<polyline points='9 14.5 4.5 10 9 5.5'/><path d='M4.5 10h10a5 5 0 0 1 0 10H11'/>");
    } else if (name == QLatin1String("pdf-forward")) {
        body = QStringLiteral("<polyline points='15 14.5 19.5 10 15 5.5'/><path d='M19.5 10h-10a5 5 0 0 0 0 10H13'/>");
    } else if (name == QLatin1String("pdf-actual")) {
        body = QStringLiteral("<rect x='3.5' y='5' width='17' height='14' rx='2'/><line x1='8' y1='9.5' x2='8' y2='14.5'/><line x1='16' y1='9.5' x2='16' y2='14.5'/><line x1='12' y1='10.5' x2='12' y2='10.6'/><line x1='12' y1='13.5' x2='12' y2='13.6'/>");
    } else if (name == QLatin1String("pdf-fit-width")) {
        body = QStringLiteral("<rect x='3.5' y='4.5' width='17' height='15' rx='2'/><polyline points='8 9.5 5.8 12 8 14.5'/><polyline points='16 9.5 18.2 12 16 14.5'/><line x1='6' y1='12' x2='18' y2='12'/>");
    } else if (name == QLatin1String("pdf-fit-text")) {
        body = QStringLiteral("<rect x='5.5' y='3.5' width='13' height='17' rx='2'/><line x1='8.5' y1='8' x2='15.5' y2='8'/><line x1='8.5' y1='11.5' x2='15.5' y2='11.5'/><line x1='8.5' y1='15' x2='13' y2='15'/>");
    } else if (name == QLatin1String("pdf-fit-page")) {
        body = QStringLiteral("<polyline points='4 9 4 4 9 4'/><polyline points='15 4 20 4 20 9'/><polyline points='20 15 20 20 15 20'/><polyline points='9 20 4 20 4 15'/><rect x='8' y='8' width='8' height='8' rx='1'/>");
    } else if (name == QLatin1String("pdf-external")) {
        body = QStringLiteral("<path d='M18 13.5v5a1.5 1.5 0 0 1-1.5 1.5h-11A1.5 1.5 0 0 1 4 18.5v-11A1.5 1.5 0 0 1 5.5 6h5'/><polyline points='14.5 3.5 20.5 3.5 20.5 9.5'/><line x1='10.5' y1='13.5' x2='20.5' y2='3.5'/>");
    } else if (name == QLatin1String("pdf-enlarge")) {
        body = QStringLiteral("<polyline points='14.5 3.5 20.5 3.5 20.5 9.5'/><polyline points='9.5 20.5 3.5 20.5 3.5 14.5'/><line x1='20.5' y1='3.5' x2='14' y2='10'/><line x1='3.5' y1='20.5' x2='10' y2='14'/>");
    } else if (name == QLatin1String("pdf-shrink")) {
        body = QStringLiteral("<polyline points='4 14 10 14 10 20'/><polyline points='20 10 14 10 14 4'/><line x1='14' y1='10' x2='20.5' y2='3.5'/><line x1='3.5' y1='20.5' x2='10' y2='14'/>");
    } else if (name == QLatin1String("pdf-hide-toolbars")) {
        body = QStringLiteral("<rect x='3.5' y='4.5' width='17' height='15' rx='2'/><line x1='3.5' y1='9' x2='20.5' y2='9'/><polyline points='9.5 13 12 15.5 14.5 13'/>");
    } else if (name == QLatin1String("pdf-windowed")) {
        body = QStringLiteral("<rect x='7.5' y='3.5' width='13' height='11' rx='1.8'/><path d='M16.5 17.5v1a1.5 1.5 0 0 1-1.5 1.5H5a1.5 1.5 0 0 1-1.5-1.5V10A1.5 1.5 0 0 1 5 8.5h1'/>");
    } else if (name == QLatin1String("pdf-embedded")) {
        body = QStringLiteral("<rect x='3.5' y='4.5' width='17' height='15' rx='2'/><line x1='12' y1='4.5' x2='12' y2='19.5'/>");
    } else if (name == QLatin1String("pdf-close")) {
        body = QStringLiteral("<line x1='6.5' y1='6.5' x2='17.5' y2='17.5'/><line x1='17.5' y1='6.5' x2='6.5' y2='17.5'/>");
    } else if (name == QLatin1String("pdf-sync-source")) {
        body = QStringLiteral("<polyline points='8.5 7.5 4 12 8.5 16.5'/><polyline points='15.5 7.5 20 12 15.5 16.5'/><line x1='13.2' y1='5' x2='10.8' y2='19'/>");
    } else if (name == QLatin1String("pdf-sync-viewer")) {
        body = QStringLiteral("<path d='M14 3.5H7a1.5 1.5 0 0 0-1.5 1.5v14A1.5 1.5 0 0 0 7 20.5h10a1.5 1.5 0 0 0 1.5-1.5V8Z'/><polyline points='14 3.5 14 8 18.5 8'/><polyline points='9.5 14 12 16.5 14.5 14'/><line x1='12' y1='10.5' x2='12' y2='16.5'/>");
    }

    const QByteArray svg = QStringLiteral(
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' "
        "stroke='%1' stroke-width='1.5' stroke-linecap='round' stroke-linejoin='round'>%2</svg>")
        .arg(colorHex, body)
        .toUtf8();

    const int dpr = 2;
    QPixmap pm(sizePx * dpr, sizePx * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QSvgRenderer renderer(svg);
    QPainter painter(&pm);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    renderer.render(&painter, QRectF(0, 0, sizePx, sizePx));
    painter.end();

    return QIcon(pm);
}

QString MoonStyleManager::buildStyleSheet(const MoonTheme &t, const QString &monoFont,
                                          const QString &uiFont,
                                          int blurMode, int glassOpacity)
{
    auto surfaceColor = [&](const QString &hex, int alphaScalePct = 100) -> QString {
        if (blurMode <= 0) return hex;
        const QColor c(hex);
        const int a = qBound(45, qRound(255.0 * (qBound(35, glassOpacity, 100) / 100.0) * (alphaScalePct / 100.0)), 245);
        return QStringLiteral("rgba(%1, %2, %3, %4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(a);
    };

    const QString bgSurface = surfaceColor(t.bg, 100);
    const QString bgDarkSurface = surfaceColor(t.bgDark, 92);
    const QString gutterBg = (blurMode > 0) ? QStringLiteral("transparent") : t.bg;
    const QString winBg = (blurMode > 0) ? QStringLiteral("transparent") : t.bg;

    auto rgbaHex = [](const QString &hex, int alpha255) -> QString {
        const QColor c(hex);
        return QStringLiteral("rgba(%1, %2, %3, %4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(alpha255);
    };
    const QString scrollThumb = t.highContrast ? rgbaHex(t.border, 150) : rgbaHex(t.fg, 68);
    const QString scrollHover = t.highContrast ? t.border : rgbaHex(t.fg, 128);
    const QString scrollPressed = t.blue;
    const QString scrollTrackHover = t.highContrast ? rgbaHex(t.border, 24) : rgbaHex(t.fg, 14);

    QString qss = QStringLiteral(R"(
QMainWindow {
    background-color: %WIN_BG%;
    color: %FG%;
}
QDialog {
    background-color: %BG%;
    color: %FG%;
}
QMainWindow::separator {
    background-color: %BORDER%;
    width: 1px;
    height: 1px;
}
QWidget {
    color: %FG%;
}
QMenuBar, QMenu, QDialog, QLabel, QPushButton, QToolButton,
QComboBox, QCheckBox, QLineEdit, QSpinBox, QToolTip {
    font-family: "%UI_FONT%", "Segoe UI", sans-serif;
}
QAbstractScrollArea {
    border: none;
}
QFrame#MoonTopBar {
    background-color: %BG_DARK_SURF%;
    border: none;
    border-bottom: 1px solid %BORDER%;
}
QFrame#MoonTopSep {
    background-color: %BORDER%;
    max-width: 1px;
    min-width: 1px;
    margin: 6px 3px;
}
QPushButton#MoonTopBtn, QToolButton#MoonTopBtn {
    background-color: transparent;
    color: %FG_DARK%;
    border: 1px solid transparent;
    border-radius: 6px;
    padding: 3px 9px;
    min-height: 22px;
    max-height: 26px;
    font-family: "%UI_FONT%", "Segoe UI", sans-serif;
    font-size: 12px;
    font-weight: 500;
}
QPushButton#MoonTopIconBtn, QToolButton#MoonTopIconBtn {
    background-color: transparent;
    color: %FG_DARK%;
    border: 1px solid transparent;
    border-radius: 6px;
    padding: 0px;
    min-width: 28px;
    max-width: 28px;
    min-height: 26px;
    max-height: 26px;
}
QToolButton#MoonSidebarBtn {
    background-color: transparent;
    color: %FG_DARK%;
    border: 1px solid transparent;
    border-radius: 5px;
    padding: 0px;
}
QToolButton#MoonSidebarBtn:hover {
    background-color: %BG_HIGHLIGHT%;
    border: 1px solid %HC_BORDER%;
    color: %FG%;
}
QPushButton#MoonTopBtn:hover, QToolButton#MoonTopBtn:hover,
QPushButton#MoonTopIconBtn:hover, QToolButton#MoonTopIconBtn:hover {
    background-color: %BG_HIGHLIGHT%;
    border: 1px solid %HC_BORDER%;
    color: %FG%;
}
QPushButton#MoonTopBtn:checked, QToolButton#MoonTopBtn:checked,
QPushButton#MoonTopIconBtn:checked, QToolButton#MoonTopIconBtn:checked {
    background-color: %BG_VISUAL%;
    border: 1px solid %HC_BORDER%;
    color: %FG%;
}
QPushButton#MoonTopBtn:disabled, QToolButton#MoonTopBtn:disabled,
QPushButton#MoonTopIconBtn:disabled, QToolButton#MoonTopIconBtn:disabled {
    color: %COMMENT%;
    background-color: transparent;
}
QPushButton#MoonTypesetBtn {
    background-color: %BG_SEARCH%;
    color: #ffffff;
    border: 1px solid %BLUE%;
    border-radius: 6px;
    padding: 3px 13px;
    min-height: 22px;
    max-height: 26px;
    font-family: "%UI_FONT%", "Segoe UI", sans-serif;
    font-size: 12px;
    font-weight: 600;
}
QPushButton#MoonTypesetBtn:hover {
    background-color: %BLUE%;
    color: %BG_DARK%;
}
QPushButton#MoonAutoBtn {
    background-color: %BG_CARD%;
    color: %FG_DARK%;
    border: 1px solid %BORDER%;
    border-radius: 6px;
    padding: 3px 10px;
    min-height: 22px;
    max-height: 26px;
    font-family: "%UI_FONT%", "Segoe UI", sans-serif;
    font-size: 11.5px;
    font-weight: 500;
}
QPushButton#MoonAutoBtn:hover {
    background-color: %BG_HIGHLIGHT%;
    color: %FG%;
}
QPushButton#MoonAutoBtn:checked {
    background-color: %BG_VISUAL%;
    border: 1px solid %GREEN%;
    color: %GREEN%;
}
QPushButton#MoonStatusBtn {
    background-color: transparent;
    color: %COMMENT%;
    border: 1px solid transparent;
    border-radius: 6px;
    padding: 3px 8px;
    min-height: 22px;
    max-height: 26px;
    font-family: "%UI_FONT%", "Segoe UI", sans-serif;
    font-size: 11.5px;
    font-weight: 500;
}
QPushButton#MoonStatusBtn:hover {
    background-color: %BG_HIGHLIGHT%;
    color: %FG%;
}
QLabel#MoonTopFileLabel {
    color: %COMMENT%;
    font-family: "%UI_FONT%", "Segoe UI", sans-serif;
    font-size: 11.5px;
    padding: 0 6px;
    background: transparent;
    border: none;
}
QPushButton#MoonPaletteTrigger {
    background-color: %BG_CARD%;
    color: %FG_DARK%;
    border: 1px solid %BORDER%;
    border-radius: 7px;
    padding: 3px 14px;
    min-height: 22px;
    max-height: 26px;
    min-width: 240px;
    max-width: 460px;
    text-align: center;
    font-family: "%UI_FONT%", "%MONO%", sans-serif;
    font-size: 11.5px;
    font-weight: 500;
}
QPushButton#MoonPaletteTrigger:hover {
    background-color: %BG_HIGHLIGHT%;
    border: 1px solid %BLUE%;
    color: %FG%;
}
QDialog#MoonCommandPalette {
    background-color: %BG_DARK%;
    border: 1px solid %BORDER%;
    border-radius: 12px;
}
QLineEdit#MoonPaletteInput {
    background-color: %BG_CARD%;
    color: %FG%;
    border: 1px solid %BLUE%;
    border-radius: 8px;
    padding: 8px 12px;
    font-family: "%UI_FONT%", "%MONO%", sans-serif;
    font-size: 13px;
}
QListWidget#MoonPaletteList {
    background-color: transparent;
    color: %FG%;
    border: none;
    outline: none;
    font-family: "%UI_FONT%", "%MONO%", sans-serif;
    font-size: 12px;
}
QListWidget#MoonPaletteList::item {
    padding: 7px 10px;
    border-radius: 6px;
    margin: 1px 0px;
}
QListWidget#MoonPaletteList::item:hover {
    background-color: %BG_HIGHLIGHT%;
}
QListWidget#MoonPaletteList::item:selected {
    background-color: %BG_VISUAL%;
    color: %FG%;
    border: 1px solid %HC_BORDER%;
}
QMenuBar {
    background-color: %BG_DARK%;
    color: %FG_DARK%;
    border-bottom: 1px solid %BORDER%;
    padding: 2px 6px;
}
QMenuBar::item {
    background: transparent;
    padding: 4px 10px;
    border-radius: 5px;
}
QMenuBar::item:selected {
    background-color: %BG_HIGHLIGHT%;
    color: %FG%;
}
QMenu {
    background-color: %BG_DARK%;
    color: %FG%;
    border: 1px solid %BORDER%;
    border-radius: 8px;
    padding: 4px;
}
QMenu::item {
    padding: 6px 24px 6px 12px;
    border-radius: 5px;
}
QMenu::item:selected {
    background-color: %BG_VISUAL%;
    color: %CYAN%;
}
QMenu::separator {
    height: 1px;
    background: %BORDER%;
    margin: 4px 8px;
}
QToolBar {
    background-color: %BG_DARK%;
    border: none;
    border-bottom: 1px solid %BORDER%;
    spacing: 3px;
    padding: 3px 8px;
}
QToolBar::separator {
    width: 1px;
    background-color: %BORDER%;
    margin: 4px 6px;
}
QToolButton {
    background-color: transparent;
    color: %FG_DARK%;
    border: 1px solid transparent;
    border-radius: 6px;
    padding: 4px 8px;
    font-weight: 600;
}
QToolButton:hover {
    background-color: %BG_HIGHLIGHT%;
    border: 1px solid %HC_BORDER%;
    color: %FG%;
}
QToolButton:checked {
    background-color: %BG_HIGHLIGHT%;
    border: 1px solid %HC_BORDER%;
    color: %FG%;
}
QStatusBar {
    background-color: %BG_DARK%;
    color: %FG_DARK%;
    border-top: 1px solid %BORDER%;
}
QTabWidget::pane {
    border: none;
    background-color: %BG_SURF%;
}
QTabBar {
    background-color: %BG_DARK_SURF%;
    border-bottom: 1px solid %BORDER%;
}
QTabBar::tab {
    background-color: transparent;
    color: %COMMENT%;
    border: none;
    border-bottom: 2px solid transparent;
    padding: 7px 14px;
    font-family: "%UI_FONT%", "Segoe UI", sans-serif;
    font-size: 11.5px;
    margin-right: 2px;
}
QTabBar::tab:hover {
    background-color: %BG_HIGHLIGHT%;
    color: %FG%;
}
QTabBar::tab:selected {
    background-color: %BG_SURF%;
    color: %FG%;
    border-bottom: 2px solid %BLUE%;
    border-left: 1px solid %HC_BORDER%;
    border-right: 1px solid %HC_BORDER%;
    font-weight: 600;
}
QListView#MoonCompleterList {
    background-color: %BG_DARK%;
    color: %FG%;
    border: 1px solid %BORDER%;
    outline: none;
    font-size: 12px;
}
QTabBar#MoonCompleterTabBar {
    background-color: %BG_DARK%;
    border: 1px solid %BORDER%;
    border-top: none;
}
QTabBar#MoonCompleterTabBar::tab {
    background-color: transparent;
    color: %COMMENT%;
    border: none;
    border-bottom: 2px solid transparent;
    padding: 3px 8px;
    font-size: 10.5px;
    margin-right: 1px;
}
QTabBar#MoonCompleterTabBar::tab:hover {
    background-color: %BG_HIGHLIGHT%;
    color: %FG%;
}
QTabBar#MoonCompleterTabBar::tab:selected {
    background-color: %BG_SURF%;
    color: %FG%;
    border-bottom: 2px solid %BLUE%;
    font-weight: 600;
}
QSplitter::handle {
    background-color: %BORDER%;
}
QSplitter::handle:horizontal {
    width: 1px;
}
QSplitter::handle:vertical {
    height: 1px;
}
QSplitter#MoonSidebarSplitter::handle:vertical {
    height: 3px;
    background-color: %BORDER%;
}
QSplitter#MoonSidebarSplitter::handle:vertical:hover {
    background-color: %BLUE%;
}
QWidget#MoonSidebar {
    background-color: %BG_DARK_SURF%;
    border-right: 1px solid %BORDER%;
}
QFrame#MoonSidebarHeader {
    background-color: %BG_DARK_SURF%;
    border-bottom: 1px solid %BORDER%;
}
QLabel#MoonSidebarTitle {
    color: %FG_DARK%;
    font-size: 10px;
    font-weight: 700;
    letter-spacing: 0.8px;
    background: transparent;
    border: none;
}
QLabel#MoonSidebarSubTitle {
    color: %COMMENT%;
    font-size: 10px;
    background: transparent;
    border: none;
}
QTreeView#MoonFilesTree, QTreeWidget#MoonTocTree {
    background-color: %BG_DARK_SURF%;
    color: %FG%;
    border: none;
    outline: none;
    padding: 4px 2px;
    font-family: "%UI_FONT%", "%MONO%", sans-serif;
    font-size: 12px;
}
QTreeView#MoonFilesTree::branch, QTreeWidget#MoonTocTree::branch {
    background: transparent;
    border: none;
}
QTreeView#MoonFilesTree::item, QTreeWidget#MoonTocTree::item {
    padding: 4px 6px;
    border-radius: 5px;
    margin: 1px 4px;
}
QTreeView#MoonFilesTree::item:hover, QTreeWidget#MoonTocTree::item:hover {
    background-color: %BG_HIGHLIGHT%;
    color: %FG%;
}
QTreeView#MoonFilesTree::item:selected, QTreeWidget#MoonTocTree::item:selected {
    background-color: %BG_VISUAL%;
    color: %FG%;
    border: 1px solid %HC_BORDER%;
}
QDockWidget {
    background-color: %BG_DARK%;
    color: %FG%;
    titlebar-close-icon: none;
}
QDockWidget::title {
    background-color: %BG_DARK%;
    color: %FG_DARK%;
    padding: 6px 10px;
    border-bottom: 1px solid %BORDER%;
    font-weight: 700;
}
QTreeView, QListView, QListWidget, QTableView, QTableWidget {
    background-color: %BG_DARK%;
    alternate-background-color: %BG%;
    color: %FG%;
    border: 1px solid %BORDER%;
    selection-background-color: %BG_VISUAL%;
    selection-color: %CYAN%;
    outline: none;
}
QLineEdit, QComboBox, QSpinBox {
    background-color: %BG_CARD%;
    color: %FG%;
    border: 1px solid %BORDER%;
    border-radius: 7px;
    padding: 5px 8px;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus {
    border: 1px solid %BLUE%;
}
QComboBox QAbstractItemView {
    background-color: %BG_DARK%;
    color: %FG%;
    border: 1px solid %BORDER%;
    selection-background-color: %BG_VISUAL%;
}
QPushButton {
    background-color: %BG_CARD%;
    color: %FG%;
    border: 1px solid %BORDER%;
    border-radius: 7px;
    padding: 6px 12px;
    font-weight: 600;
}
QPushButton:hover {
    background-color: %BG_HIGHLIGHT%;
    border-color: %BLUE%;
}
QPushButton#MoonPrimaryBtn {
    background-color: %BG_SEARCH%;
    border: 1px solid %BLUE%;
    color: #ffffff;
    font-weight: 700;
}
QFrame#MoonSettingCard {
    background-color: %BG_DARK%;
    border: 1px solid %BORDER%;
    border-radius: 10px;
}
QCheckBox {
    spacing: 8px;
    color: %FG%;
}
QSlider::groove:horizontal {
    height: 6px;
    background: %BG_HIGHLIGHT%;
    border-radius: 3px;
}
QSlider::sub-page:horizontal {
    background: %BLUE%;
    border-radius: 3px;
}
QSlider::handle:horizontal {
    background: %CYAN%;
    border: 2px solid %BG_DARK%;
    width: 14px;
    height: 14px;
    margin: -5px 0;
    border-radius: 8px;
}
QAbstractScrollArea::corner {
    background: transparent;
    border: none;
}
QScrollBar:vertical {
    background: transparent;
    width: 12px;
    margin: 0px;
    padding: 2px 0px;
    border: none;
}
QScrollBar:vertical:hover {
    background: %SCROLL_TRACK_HOVER%;
    border-radius: 6px;
}
QScrollBar::handle:vertical {
    background: %SCROLL_THUMB%;
    border-radius: 3px;
    margin: 0px 3px;
    min-height: 44px;
}
QScrollBar::handle:vertical:hover {
    background: %SCROLL_HOVER%;
    border-radius: 4px;
    margin: 0px 2px;
}
QScrollBar::handle:vertical:pressed {
    background: %SCROLL_PRESSED%;
    border-radius: 4px;
    margin: 0px 2px;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::up-arrow:vertical, QScrollBar::down-arrow:vertical {
    height: 0px;
    width: 0px;
    border: none;
    background: none;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: none;
}
QScrollBar:horizontal {
    background: transparent;
    height: 12px;
    margin: 0px;
    padding: 0px 2px;
    border: none;
}
QScrollBar:horizontal:hover {
    background: %SCROLL_TRACK_HOVER%;
    border-radius: 6px;
}
QScrollBar::handle:horizontal {
    background: %SCROLL_THUMB%;
    border-radius: 3px;
    margin: 3px 0px;
    min-width: 44px;
}
QScrollBar::handle:horizontal:hover {
    background: %SCROLL_HOVER%;
    border-radius: 4px;
    margin: 2px 0px;
}
QScrollBar::handle:horizontal:pressed {
    background: %SCROLL_PRESSED%;
    border-radius: 4px;
    margin: 2px 0px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
QScrollBar::left-arrow:horizontal, QScrollBar::right-arrow:horizontal {
    height: 0px;
    width: 0px;
    border: none;
    background: none;
}
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: none;
}
QToolTip {
    background-color: %BG_DARK%;
    color: %FG%;
    border: 1px solid %BLUE%;
    border-radius: 6px;
    padding: 5px 8px;
}
#lineNumberPanel, #foldPanel, #lineMarkPanel {
    background-color: %GUTTER_BG%;
    color: %COMMENT%;
    border: none;
}
#statusPanel {
    background-color: %BG_DARK%;
    color: %COMMENT%;
    border-top: 1px solid %BORDER%;
}
)");
    qss.replace("%WIN_BG%", winBg);
    qss.replace("%GUTTER_BG%", gutterBg);
    qss.replace("%BG_SURF%", bgSurface);
    qss.replace("%BG_DARK_SURF%", bgDarkSurface);
    qss.replace("%BG_DARK%", t.bgDark);
    qss.replace("%BG%", t.bg);
    qss.replace("%BG_CARD%", t.bgCard);
    qss.replace("%BG_HIGHLIGHT%", t.bgHighlight);
    qss.replace("%BG_VISUAL%", t.bgVisual);
    qss.replace("%BG_SEARCH%", t.bgSearch);
    qss.replace("%BORDER%", t.border);
    qss.replace("%FG%", t.fg);
    qss.replace("%FG_DARK%", t.fgDark);
    qss.replace("%COMMENT%", t.comment);
    qss.replace("%BLUE%", t.blue);
    qss.replace("%CYAN%", t.cyan);
    qss.replace("%GREEN%", t.green);
    qss.replace("%SCROLL_THUMB%", scrollThumb);
    qss.replace("%SCROLL_HOVER%", scrollHover);
    qss.replace("%SCROLL_PRESSED%", scrollPressed);
    qss.replace("%SCROLL_TRACK_HOVER%", scrollTrackHover);
    qss.replace("%HC_BORDER%", t.highContrast ? t.border : QStringLiteral("transparent"));
    qss.replace("%UI_FONT%", uiFont);
    qss.replace("%MONO%", monoFont);
    return qss;
}

void MoonStyleManager::applyThemeToFormatScheme(QFormatScheme *scheme, const MoonTheme &t)
{
    if (!scheme) return;

    auto setFg = [&](const char *id, const QString &hex, bool bold = false, bool italic = false) {
        QString key = QString::fromLatin1(id);
        if (!scheme->exists(key)) return;
        QFormat f = scheme->format(key);
        f.foreground = QColor(hex);
        f.weight = bold ? QFont::Bold : QFont::Normal;
        f.italic = italic;
        scheme->setFormat(key, f);
    };
    auto setBg = [&](const char *id, const QString &hex, int alpha = 255) {
        QString key = QString::fromLatin1(id);
        if (!scheme->exists(key)) return;
        QFormat f = scheme->format(key);
        QColor c(hex);
        c.setAlpha(alpha);
        f.background = c;
        scheme->setFormat(key, f);
    };

    // Base editor background & normal text
    if (scheme->exists(QStringLiteral("background"))) {
        QFormat bg = scheme->format(QStringLiteral("background"));
        bg.background = QColor(t.bg);
        bg.foreground = QColor(t.fg);
        bg.linescolor = QColor(t.border);
        scheme->setFormat(QStringLiteral("background"), bg);
    }
    if (scheme->exists(QStringLiteral("normal"))) {
        QFormat norm = scheme->format(QStringLiteral("normal"));
        norm.foreground = QColor(t.fg);
        norm.background = QColor(t.bg);
        scheme->setFormat(QStringLiteral("normal"), norm);
    }
    setFg("text", t.fg);
    setBg("current", t.bgHighlight);
    setBg("selection", t.bgVisual);
    setBg("search", t.bgSearch, 140);
    setBg("braceMatch", t.bgVisual);

    setFg("comment", t.comment, false, true);
    setFg("magicComment", t.cyan, false, true);
    setFg("commentTodo", t.yellow, true, false);
    setFg("keyword", t.blue, false, false);
    setFg("extra-keyword", t.magenta, true, false);
    setFg("structure", t.magenta, true, false);
    setFg("environment", t.green, true, false);
    setFg("math-delimiter", t.teal, false, false);
    setFg("math-keyword", t.teal, false, false);
    setFg("math-text", t.teal, false, false);
    setFg("align-ampersand", t.yellow, true, false);
    setFg("numbers", t.orange, false, false);
    setFg("verbatim", t.green, false, false);
    setFg("escapeseq", t.cyan, false, false);
    setFg("link", t.cyan, false, false);
    setFg("referencePresent", t.green, false, false);
    setFg("citationPresent", t.green, false, false);
    setFg("packagePresent", t.green, false, false);

    setBg("line:error", t.red, 55);
    setBg("line:warning", t.yellow, 45);
    setBg("line:badbox", t.blue, 40);
    setBg("latexSyntaxMistake", t.red, 60);
}

void MoonStyleManager::applyWindowBackdrop(QMainWindow *win, const MoonSettings &settings)
{
    if (!win) return;
    const MoonTheme t = themeById(settings.themeId);
    const int mode = qBound(0, settings.blurMode, 3);
    const bool enableBlur = (mode > 0);

    win->setWindowOpacity(qBound(50, settings.opacity, 100) / 100.0);

#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(win->winId());
    if (!hwnd) return;

    struct MoonMargins {
        int cxLeftWidth;
        int cxRightWidth;
        int cyTopHeight;
        int cyBottomHeight;
    };
    using FnDwmSetWindowAttribute = HRESULT (WINAPI *)(HWND, DWORD, LPCVOID, DWORD);
    using FnDwmExtendFrameIntoClientArea = HRESULT (WINAPI *)(HWND, const MoonMargins *);

    HMODULE hDwm = LoadLibraryW(L"dwmapi.dll");
    FnDwmSetWindowAttribute fnSetAttr = hDwm
        ? reinterpret_cast<FnDwmSetWindowAttribute>(reinterpret_cast<void *>(GetProcAddress(hDwm, "DwmSetWindowAttribute")))
        : nullptr;
    FnDwmExtendFrameIntoClientArea fnExtend = hDwm
        ? reinterpret_cast<FnDwmExtendFrameIntoClientArea>(reinterpret_cast<void *>(GetProcAddress(hDwm, "DwmExtendFrameIntoClientArea")))
        : nullptr;

    // Match Windows title bar dark/light mode to active theme
    if (fnSetAttr) {
        const BOOL useDark = t.isLight ? FALSE : TRUE;
        if (FAILED(fnSetAttr(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &useDark, sizeof(useDark)))) {
            fnSetAttr(hwnd, 19 /* Win10 1903 fallback */, &useDark, sizeof(useDark));
        }
    }

    win->setAttribute(Qt::WA_NoSystemBackground, enableBlur);
    win->setAutoFillBackground(!enableBlur);

    if (fnExtend) {
        MoonMargins margins = enableBlur ? MoonMargins{-1, -1, -1, -1} : MoonMargins{0, 0, 0, 0};
        fnExtend(hwnd, &margins);
    }

    bool win11Applied = false;
    if (fnSetAttr) {
        // 1=None, 2=Mica, 3=Acrylic, 4=MicaAlt
        int backdropType = 1;
        if (mode == 1) backdropType = 3;
        else if (mode == 2) backdropType = 2;
        else if (mode == 3) backdropType = 4;
        HRESULT hr = fnSetAttr(hwnd, 38 /* DWMWA_SYSTEMBACKDROP_TYPE */, &backdropType, sizeof(backdropType));
        win11Applied = SUCCEEDED(hr);
    }

    // Fallback for Windows 10 / older Win11 via SetWindowCompositionAttribute
    if (!win11Applied || !enableBlur) {
        struct MoonAccentPolicy {
            int AccentState;
            int AccentFlags;
            DWORD GradientColor;
            int AnimationId;
        };
        struct MoonWindowCompositionAttribData {
            int Attrib;
            PVOID pvData;
            SIZE_T cbData;
        };
        using FnSetWindowCompositionAttribute = BOOL (WINAPI *)(HWND, MoonWindowCompositionAttribData *);
        HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
        auto fnSetComp = hUser32
            ? reinterpret_cast<FnSetWindowCompositionAttribute>(reinterpret_cast<void *>(GetProcAddress(hUser32, "SetWindowCompositionAttribute")))
            : nullptr;
        if (fnSetComp) {
            MoonAccentPolicy accent{};
            if (!enableBlur) {
                accent.AccentState = 0; // ACCENT_DISABLED
            } else {
                const QColor base(t.bgDark);
                const DWORD alphaByte = static_cast<DWORD>(qBound(40, qRound(255.0 * settings.glassOpacity / 100.0), 235));
                accent.AccentState = (mode == 1) ? 4 /* ACRYLIC */ : 3 /* BLURBEHIND */;
                accent.AccentFlags = 2;
                accent.GradientColor = (alphaByte << 24)
                    | (static_cast<DWORD>(base.blue()) << 16)
                    | (static_cast<DWORD>(base.green()) << 8)
                    | static_cast<DWORD>(base.red());
            }
            MoonWindowCompositionAttribData data{};
            data.Attrib = 19; // WCA_ACCENT_POLICY
            data.pvData = &accent;
            data.cbData = sizeof(accent);
            fnSetComp(hwnd, &data);
        }
    }

    if (hDwm) {
        FreeLibrary(hDwm);
    }
    win->update();
#else
    Q_UNUSED(t)
    Q_UNUSED(enableBlur)
#endif
}

void MoonStyleManager::applyAll(QMainWindow *win, QFormatScheme *scheme, const MoonSettings &settings)
{
    static QString s_lastQssKey;
    static QString s_lastThemeId;
    static QString s_lastBackdropKey;
    static int s_lastBgAlpha = -1;

    const MoonTheme t = themeById(settings.themeId);
    const QString mono = resolveMonoFontFamily();
    const QString uiFont = resolveUiFontFamily(settings.uiFontFamily);

    const QString qssKey = QStringLiteral("%1|%2|%3|%4|%5")
        .arg(t.id, mono, uiFont)
        .arg(settings.blurMode)
        .arg(settings.blurMode > 0 ? settings.glassOpacity : 100);
    const bool qssChanged = (qssKey != s_lastQssKey) || (qApp && qApp->styleSheet().isEmpty());
    const bool themeChanged = (t.id != s_lastThemeId);

    if (qApp && qssChanged) {
        s_lastQssKey = qssKey;
        if (!settings.uiFontFamily.isEmpty()) {
            QFont appFont = qApp->font();
            if (appFont.family() != uiFont) {
                appFont.setFamily(uiFont);
                qApp->setFont(appFont);
            }
        }
        qApp->setStyleSheet(buildStyleSheet(t, mono, uiFont, settings.blurMode, settings.glassOpacity));
        if (themeChanged) {
            QPalette pal = qApp->palette();
            pal.setColor(QPalette::Window, QColor(t.bg));
            pal.setColor(QPalette::WindowText, QColor(t.fg));
            pal.setColor(QPalette::Base, QColor(t.bg));
            pal.setColor(QPalette::AlternateBase, QColor(t.bgDark));
            pal.setColor(QPalette::Text, QColor(t.fg));
            pal.setColor(QPalette::Button, QColor(t.bgCard));
            pal.setColor(QPalette::ButtonText, QColor(t.fg));
            pal.setColor(QPalette::Highlight, QColor(t.bgVisual));
            pal.setColor(QPalette::HighlightedText, QColor(t.fg));
            pal.setColor(QPalette::ToolTipBase, QColor(t.bgDark));
            pal.setColor(QPalette::ToolTipText, QColor(t.fg));
            qApp->setPalette(pal);
        }
    }

    if (themeChanged) {
        s_lastThemeId = t.id;
        applyThemeToFormatScheme(scheme, t);
        QEditor::setSmoothCaretColor(t.highContrast ? QColor(t.fg) : QColor(t.cyan));
        for (QEditor *ed : QEditor::editors()) {
            if (!ed) continue;
            if (ed->document()) {
                ed->document()->markFormatCacheDirty();
                ed->document()->markViewDirty();
            }
            ed->viewport()->update();
            ed->update();
        }
    }

    if (QEditor::isSmoothCursorEnabled() != settings.smoothCursor) {
        QEditor::setSmoothCursorEnabled(settings.smoothCursor);
    }
    const int targetBgAlpha = settings.blurMode > 0 ? qBound(60, qRound(255.0 * settings.glassOpacity / 100.0), 245) : 255;
    if (targetBgAlpha != s_lastBgAlpha) {
        s_lastBgAlpha = targetBgAlpha;
        QEditor::setBackgroundAlpha(targetBgAlpha);
    }
    if (QLineNumberPanel::lineNumberMode() != settings.lineNumberMode) {
        QLineNumberPanel::setLineNumberMode(settings.lineNumberMode);
    }

    if (win) {
        const QString backdropKey = QStringLiteral("%1|%2|%3")
            .arg(t.isLight ? 1 : 0)
            .arg(settings.blurMode)
            .arg(settings.blurMode > 0 ? settings.glassOpacity : 100);
        if (backdropKey != s_lastBackdropKey) {
            s_lastBackdropKey = backdropKey;
            applyWindowBackdrop(win, settings);
        } else {
            const qreal targetOpacity = qBound(50, settings.opacity, 100) / 100.0;
            if (!qFuzzyCompare(win->windowOpacity(), targetOpacity)) {
                win->setWindowOpacity(targetOpacity);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Floating VS Code-style Command Palette
// ---------------------------------------------------------------------------
MoonCommandPalette::MoonCommandPalette(const MoonTheme &theme, const QList<MoonPaletteItem> &items, QWidget *parent)
    : QDialog(parent, Qt::Popup | Qt::FramelessWindowHint), m_theme(theme), m_allItems(items)
{
    setObjectName(QStringLiteral("MoonCommandPalette"));
    setModal(false);
    setFixedWidth(580);
    setMaximumHeight(420);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(12, 12, 12, 10);
    lay->setSpacing(8);

    m_input = new QLineEdit(this);
    m_input->setObjectName(QStringLiteral("MoonPaletteInput"));
    m_input->setPlaceholderText(tr("Search commands, files, themes, or :line  (Esc to close)"));
    m_input->setClearButtonEnabled(true);
    m_input->installEventFilter(this);
    lay->addWidget(m_input);

    m_list = new QListWidget(this);
    m_list->setObjectName(QStringLiteral("MoonPaletteList"));
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setUniformItemSizes(true);
    m_list->setMinimumHeight(260);
    m_list->setMaximumHeight(330);
    lay->addWidget(m_list, 1);

    auto *hint = new QLabel(tr("↑↓ Navigate   ↵ Run   > Commands   :123 Go to Line   Esc Close"), this);
    hint->setStyleSheet(QStringLiteral("color: %1; font-size: 10.5px; padding: 2px 4px; background: transparent; border: none;").arg(m_theme.comment));
    lay->addWidget(hint);

    connect(m_input, &QLineEdit::textChanged, this, &MoonCommandPalette::onFilterChanged);
    connect(m_list, &QListWidget::itemActivated, this, &MoonCommandPalette::onItemActivated);
    connect(m_list, &QListWidget::itemClicked, this, &MoonCommandPalette::onItemActivated);

    populateList(QString());
    m_input->setFocus();
}

int MoonCommandPalette::fuzzyScore(const QString &query, const QString &haystack)
{
    if (query.isEmpty()) return 1;
    const QString q = query.toLower();
    const QString h = haystack.toLower();
    if (h == q) return 10000;
    if (h.startsWith(q)) return 8000 - h.length();
    const int subIdx = h.indexOf(q);
    if (subIdx >= 0) return 6000 - subIdx * 8 - h.length();

    int qi = 0;
    int score = 0;
    int consec = 0;
    for (int hi = 0; hi < h.length() && qi < q.length(); ++hi) {
        if (h.at(hi) == q.at(qi)) {
            ++qi;
            ++consec;
            score += 20 + consec * 15;
            if (hi == 0 || h.at(hi - 1) == QLatin1Char(' ') || h.at(hi - 1) == QLatin1Char(':') || h.at(hi - 1) == QLatin1Char('/')) {
                score += 25;
            }
        } else {
            consec = 0;
        }
    }
    return (qi == q.length()) ? (2000 + score - h.length()) : -1;
}

void MoonCommandPalette::populateList(const QString &rawQuery)
{
    m_list->clear();
    QString q = rawQuery.trimmed();

    // :123 -> Go to line
    if (q.startsWith(QLatin1Char(':'))) {
        bool ok = false;
        const int lineNum = q.mid(1).trimmed().toInt(&ok);
        auto *it = new QListWidgetItem(
            ok && lineNum > 0
                ? tr("Go to Line %1").arg(lineNum)
                : tr("Type a line number, e.g. :42"),
            m_list);
        it->setData(Qt::UserRole, -2);
        it->setData(Qt::UserRole + 1, ok && lineNum > 0 ? lineNum : 0);
        m_list->addItem(it);
        m_list->setCurrentRow(0);
        return;
    }

    bool commandsOnly = false;
    if (q.startsWith(QLatin1Char('>'))) {
        commandsOnly = true;
        q = q.mid(1).trimmed();
    }

    struct Scored {
        int score;
        int idx;
    };
    QVector<Scored> matches;
    matches.reserve(m_allItems.size());

    for (int i = 0; i < m_allItems.size(); ++i) {
        const MoonPaletteItem &item = m_allItems.at(i);
        if (commandsOnly && item.kind == QLatin1String("file")) continue;
        const QString hay = item.subtitle.isEmpty()
            ? item.title
            : (item.subtitle + QLatin1Char(' ') + item.title);
        const int sc = fuzzyScore(q, hay);
        if (sc >= 0) {
            matches.append({sc, i});
        }
    }

    if (!q.isEmpty()) {
        std::stable_sort(matches.begin(), matches.end(), [](const Scored &a, const Scored &b) {
            return a.score > b.score;
        });
    }

    const int limit = qMin(matches.size(), 60);
    for (int i = 0; i < limit; ++i) {
        const MoonPaletteItem &item = m_allItems.at(matches.at(i).idx);
        QString label = item.subtitle.isEmpty()
            ? item.title
            : QStringLiteral("%1  —  %2").arg(item.subtitle, item.title);
        if (!item.shortcut.isEmpty()) {
            label += QStringLiteral("   [%1]").arg(item.shortcut);
        }
        auto *lwItem = new QListWidgetItem(label, m_list);
        lwItem->setData(Qt::UserRole, matches.at(i).idx);
        m_list->addItem(lwItem);
    }

    if (m_list->count() > 0) {
        m_list->setCurrentRow(0);
    }
}

void MoonCommandPalette::onFilterChanged(const QString &text)
{
    populateList(text);
}

void MoonCommandPalette::onItemActivated(QListWidgetItem *item)
{
    if (!item) return;
    const int idx = item->data(Qt::UserRole).toInt();
    if (idx == -2) {
        const int lineNum = item->data(Qt::UserRole + 1).toInt();
        if (lineNum > 0) {
            m_selected = MoonPaletteItem{};
            m_selected.kind = QStringLiteral("line");
            m_selected.payload = QString::number(lineNum);
            m_hasSelection = true;
            accept();
        }
        return;
    }
    if (idx >= 0 && idx < m_allItems.size()) {
        m_selected = m_allItems.at(idx);
        m_hasSelection = true;
        accept();
    }
}

bool MoonCommandPalette::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == m_input && ev->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(ev);
        if (ke->key() == Qt::Key_Escape) {
            reject();
            return true;
        }
        if (ke->key() == Qt::Key_Down) {
            if (m_list->count() > 0) {
                m_list->setCurrentRow((m_list->currentRow() + 1) % m_list->count());
            }
            return true;
        }
        if (ke->key() == Qt::Key_Up) {
            if (m_list->count() > 0) {
                const int cur = m_list->currentRow();
                m_list->setCurrentRow(cur <= 0 ? m_list->count() - 1 : cur - 1);
            }
            return true;
        }
        if (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) {
            onItemActivated(m_list->currentItem());
            return true;
        }
    }
    return QDialog::eventFilter(obj, ev);
}

void MoonCommandPalette::showEvent(QShowEvent *ev)
{
    QDialog::showEvent(ev);
    if (m_input) {
        m_input->setFocus(Qt::PopupFocusReason);
        m_input->selectAll();
    }
}

// ---------------------------------------------------------------------------
// Visual Theme Preview Card
// ---------------------------------------------------------------------------
MoonThemeCard::MoonThemeCard(const MoonTheme &theme, bool selected, QWidget *parent)
    : QFrame(parent), m_theme(theme)
{
    setCursor(Qt::PointingHandCursor);
    setFixedHeight(112);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(10, 8, 10, 8);
    lay->setSpacing(5);

    auto *hdr = new QHBoxLayout();
    auto *nameLbl = new QLabel(theme.name, this);
    nameLbl->setStyleSheet(QStringLiteral("color: %1; font-weight: 700; font-size: 12px; background: transparent; border: none;")
                           .arg(theme.fg));
    m_checkLabel = new QLabel(selected ? QStringLiteral("✓") : QString(), this);
    m_checkLabel->setStyleSheet(QStringLiteral("color: %1; font-weight: 800; font-size: 13px; background: transparent; border: none;")
                                .arg(theme.green));
    hdr->addWidget(nameLbl);
    hdr->addStretch();
    hdr->addWidget(m_checkLabel);
    lay->addLayout(hdr);

    const QString mono = MoonStyleManager::resolveMonoFontFamily();
    auto *code = new QLabel(
        QStringLiteral(
            "<span style='color:%1;font-weight:700;'>\\section</span>"
            "<span style='color:%2;'>{</span><span style='color:%3;'>Intro</span><span style='color:%2;'>}</span> "
            "<span style='color:%4;'>$e^{i\\pi}+1=0$</span><br>"
            "<span style='color:%5;'>\\textbf</span>"
            "<span style='color:%2;'>{</span><span style='color:%3;'>TeXstudio</span><span style='color:%2;'>}</span> "
            "<span style='color:%6;font-style:italic;'>% preview</span>")
            .arg(theme.magenta, theme.yellow, theme.fg, theme.teal, theme.blue, theme.comment),
        this);
    code->setStyleSheet(
        QStringLiteral("background-color: %1; border: 1px solid %2; border-radius: 6px; padding: 5px 7px; font-family: '%3', Consolas, monospace; font-size: 10px;")
            .arg(theme.bgDark, theme.border, mono));
    lay->addWidget(code);

    auto *dots = new QHBoxLayout();
    dots->setSpacing(5);
    const QStringList swatchColors = {theme.blue, theme.cyan, theme.teal, theme.green, theme.yellow, theme.magenta, theme.red};
    for (const QString &hex : swatchColors) {
        auto *dot = new QLabel(this);
        dot->setFixedSize(11, 11);
        dot->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 5px; border: none;").arg(hex));
        dots->addWidget(dot);
    }
    dots->addStretch();
    lay->addLayout(dots);

    setSelected(selected);
}

void MoonThemeCard::setSelected(bool selected)
{
    m_checkLabel->setText(selected ? QStringLiteral("✓") : QString());
    const QString borderCol = selected ? m_theme.blue : m_theme.border;
    const QString bw = selected ? QStringLiteral("2px") : QStringLiteral("1px");
    setStyleSheet(QStringLiteral("MoonThemeCard { background-color: %1; border: %2 solid %3; border-radius: 10px; }")
                      .arg(m_theme.bg, bw, borderCol));
}

void MoonThemeCard::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit clicked(m_theme.id);
    }
    QFrame::mousePressEvent(event);
}

// ---------------------------------------------------------------------------
// MoonAppearanceDialog (Themes Gallery + Smooth Cursor + Relative Lines + Opacity)
// ---------------------------------------------------------------------------
MoonAppearanceDialog::MoonAppearanceDialog(QMainWindow *parentWin, QFormatScheme *scheme,
                                           const MoonSettings &current, QWidget *parent)
    : QDialog(parent), m_parentWin(parentWin), m_scheme(scheme), m_original(current), m_working(current)
{
    setWindowTitle(tr("MoonStyle — Themes, Editor & Opacity"));
    resize(840, 580);

    m_glassDebounceTimer = new QTimer(this);
    m_glassDebounceTimer->setSingleShot(true);
    m_glassDebounceTimer->setInterval(120);
    connect(m_glassDebounceTimer, &QTimer::timeout, this, [this]() {
        emit liveSettingsChanged(m_working);
    });

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->setSpacing(10);

    m_tabs = new QTabWidget(this);
    m_tabs->addTab(buildThemesTab(), tr("Themes (%1)").arg(MoonStyleManager::themes().size()));
    m_tabs->addTab(buildEditorTab(), tr("Editor & Minimal UI"));
    lay->addWidget(m_tabs, 1);

    auto *btns = new QHBoxLayout();
    auto *btnReset = new QPushButton(tr("Reset Defaults"), this);
    auto *btnCancel = new QPushButton(tr("Cancel"), this);
    auto *btnSave = new QPushButton(tr("Save & Apply"), this);
    btnSave->setObjectName(QStringLiteral("MoonPrimaryBtn"));

    connect(btnReset, &QPushButton::clicked, this, &MoonAppearanceDialog::onResetCurrentTab);
    connect(btnCancel, &QPushButton::clicked, this, &MoonAppearanceDialog::onCancel);
    connect(btnSave, &QPushButton::clicked, this, &MoonAppearanceDialog::onSave);

    btns->addWidget(btnReset);
    btns->addStretch();
    btns->addWidget(btnCancel);
    btns->addWidget(btnSave);
    lay->addLayout(btns);
}

QWidget *MoonAppearanceDialog::buildThemesTab()
{
    auto *tab = new QWidget(this);
    auto *tlay = new QVBoxLayout(tab);
    tlay->setContentsMargins(12, 12, 12, 12);
    tlay->setSpacing(8);

    auto *hint = new QLabel(tr("Click any theme card to preview live across TeXstudio:"), tab);
    tlay->addWidget(hint);

    auto *scroll = new QScrollArea(tab);
    scroll->setWidgetResizable(true);
    auto *host = new QWidget(scroll);
    auto *grid = new QGridLayout(host);
    grid->setContentsMargins(6, 6, 6, 6);
    grid->setSpacing(10);

    const auto &all = MoonStyleManager::themes();
    const int cols = 3;
    for (int i = 0; i < all.size(); ++i) {
        const MoonTheme &th = all.at(i);
        auto *card = new MoonThemeCard(th, th.id == m_working.themeId, host);
        connect(card, &MoonThemeCard::clicked, this, &MoonAppearanceDialog::onThemeClicked);
        grid->addWidget(card, i / cols, i % cols);
        m_cards.insert(th.id, card);
    }

    scroll->setWidget(host);
    tlay->addWidget(scroll, 1);
    return tab;
}

QWidget *MoonAppearanceDialog::buildEditorTab()
{
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *tab = new QWidget(scroll);
    auto *tlay = new QVBoxLayout(tab);
    tlay->setContentsMargins(16, 16, 16, 16);
    tlay->setSpacing(12);

    // Card 1: Minimal UI & Smooth Cursor
    auto *c1 = new QFrame(tab);
    c1->setObjectName(QStringLiteral("MoonSettingCard"));
    auto *c1Lay = new QVBoxLayout(c1);
    c1Lay->setContentsMargins(14, 12, 14, 12);
    c1Lay->setSpacing(8);

    m_chkMinimalUI = new QCheckBox(tr("Texifier-clean Minimal UI (split Files/TOC sidebar, minimal toolbar)"), c1);
    m_chkMinimalUI->setChecked(m_working.minimalUI);
    connect(m_chkMinimalUI, &QCheckBox::toggled, this, [this](bool on) {
        m_working.minimalUI = on;
        emit liveSettingsChanged(m_working);
    });
    c1Lay->addWidget(m_chkMinimalUI);

    m_chkHideStatusBar = new QCheckBox(tr("Hide bottom status bar & cursor bar (clean full-height editor)"), c1);
    m_chkHideStatusBar->setChecked(m_working.hideStatusBar);
    connect(m_chkHideStatusBar, &QCheckBox::toggled, this, [this](bool on) {
        m_working.hideStatusBar = on;
        emit liveSettingsChanged(m_working);
    });
    c1Lay->addWidget(m_chkHideStatusBar);

    m_chkHideMenuBar = new QCheckBox(tr("Hide classic menu bar (use unified Texifier header + ≡ toggle)"), c1);
    m_chkHideMenuBar->setChecked(m_working.hideMenuBar);
    connect(m_chkHideMenuBar, &QCheckBox::toggled, this, [this](bool on) {
        m_working.hideMenuBar = on;
        emit liveSettingsChanged(m_working);
    });
    c1Lay->addWidget(m_chkHideMenuBar);

    m_chkSmoothCursor = new QCheckBox(tr("120Hz Smooth Cursor (gliding caret + smooth breathing blink)"), c1);
    m_chkSmoothCursor->setChecked(m_working.smoothCursor);
    connect(m_chkSmoothCursor, &QCheckBox::toggled, this, [this](bool on) {
        m_working.smoothCursor = on;
        emit liveSettingsChanged(m_working);
    });
    c1Lay->addWidget(m_chkSmoothCursor);

    m_chkAutoOpenLog = new QCheckBox(tr("Auto-open Log panel on compile error (OFF by default)"), c1);
    m_chkAutoOpenLog->setChecked(m_working.autoOpenLogOnError);
    connect(m_chkAutoOpenLog, &QCheckBox::toggled, this, [this](bool on) {
        m_working.autoOpenLogOnError = on;
        emit liveSettingsChanged(m_working);
    });
    c1Lay->addWidget(m_chkAutoOpenLog);

    tlay->addWidget(c1);

    // Card 2: UI Font & Line Number Mode
    auto *c2 = new QFrame(tab);
    c2->setObjectName(QStringLiteral("MoonSettingCard"));
    auto *c2Lay = new QVBoxLayout(c2);
    c2Lay->setContentsMargins(14, 12, 14, 12);
    c2Lay->setSpacing(6);

    auto *ufTitle = new QLabel(tr("Interface Font (Top bar, Sidebar Files & Outline)"), c2);
    ufTitle->setStyleSheet(QStringLiteral("font-weight: 700;"));
    c2Lay->addWidget(ufTitle);

    m_cmbUiFont = new QComboBox(c2);
    m_cmbUiFont->addItem(tr("Follow TeXstudio Settings (%1)").arg(MoonStyleManager::resolveUiFontFamily()), QString());
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QStringList allFams = QFontDatabase::families();
#else
    const QStringList allFams = QFontDatabase().families();
#endif
    const QStringList pinnedUiFonts = {
        QStringLiteral("SF Pro Text"),
        QStringLiteral("SF Pro Display"),
        QStringLiteral("SF Pro"),
        QStringLiteral("SF Pro Rounded"),
        QStringLiteral("Inter"),
        QStringLiteral("VictorMono NF"),
        QStringLiteral("VictorMono NFP"),
        QStringLiteral("FiraCode NFP"),
        QStringLiteral("FiraCode NF"),
        QStringLiteral("JetBrainsMono NF"),
        QStringLiteral("Segoe UI Variable"),
        QStringLiteral("Segoe UI"),
    };
    QSet<QString> addedFams;
    for (const QString &cand : pinnedUiFonts) {
        for (const QString &fam : allFams) {
            if (fam.compare(cand, Qt::CaseInsensitive) == 0 && !addedFams.contains(fam)) {
                m_cmbUiFont->addItem(fam, fam);
                addedFams.insert(fam);
            }
        }
    }
    m_cmbUiFont->insertSeparator(m_cmbUiFont->count());
    for (const QString &fam : allFams) {
        if (!addedFams.contains(fam)) {
            m_cmbUiFont->addItem(fam, fam);
            addedFams.insert(fam);
        }
    }
    int curFontIdx = m_cmbUiFont->findData(m_working.uiFontFamily);
    if (curFontIdx < 0) curFontIdx = 0;
    m_cmbUiFont->setCurrentIndex(curFontIdx);
    connect(m_cmbUiFont, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        m_working.uiFontFamily = m_cmbUiFont->itemData(idx).toString();
        emit liveSettingsChanged(m_working);
    });
    c2Lay->addWidget(m_cmbUiFont);

    auto *lnTitle = new QLabel(tr("Line Number Mode"), c2);
    lnTitle->setStyleSheet(QStringLiteral("font-weight: 700;"));
    c2Lay->addWidget(lnTitle);

    m_cmbLineNumbers = new QComboBox(c2);
    m_cmbLineNumbers->addItem(tr("Absolute (1, 2, 3...)"), 0);
    m_cmbLineNumbers->addItem(tr("Hybrid — Neovim style (current line + relative distance)"), 1);
    m_cmbLineNumbers->addItem(tr("Relative (2, 1, 0, 1, 2)"), 2);
    m_cmbLineNumbers->setCurrentIndex(qBound(0, m_working.lineNumberMode, 2));
    connect(m_cmbLineNumbers, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        m_working.lineNumberMode = qBound(0, idx, 2);
        emit liveSettingsChanged(m_working);
    });
    c2Lay->addWidget(m_cmbLineNumbers);
    tlay->addWidget(c2);

    // Card 3: Backdrop Blur & Window Transparency %
    auto *c3 = new QFrame(tab);
    c3->setObjectName(QStringLiteral("MoonSettingCard"));
    auto *c3Lay = new QVBoxLayout(c3);
    c3Lay->setContentsMargins(14, 12, 14, 12);
    c3Lay->setSpacing(8);

    auto *bTitle = new QLabel(tr("Backdrop Blur (Windows 10/11 Frosted Glass)"), c3);
    bTitle->setStyleSheet(QStringLiteral("font-weight: 700;"));
    c3Lay->addWidget(bTitle);

    m_cmbBlurMode = new QComboBox(c3);
    m_cmbBlurMode->addItem(tr("Off — Solid Background"), 0);
    m_cmbBlurMode->addItem(tr("Acrylic Blur — Frosted Glass"), 1);
    m_cmbBlurMode->addItem(tr("Mica — Windows 11 Wallpaper Tint"), 2);
    m_cmbBlurMode->addItem(tr("Mica Alt — Deep Tinted Glass"), 3);
    m_cmbBlurMode->setCurrentIndex(qBound(0, m_working.blurMode, 3));
    connect(m_cmbBlurMode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        m_working.blurMode = qBound(0, idx, 3);
        if (m_sliderGlassOpacity) m_sliderGlassOpacity->setEnabled(m_working.blurMode > 0);
        emit liveSettingsChanged(m_working);
    });
    c3Lay->addWidget(m_cmbBlurMode);

    auto *gHdr = new QHBoxLayout();
    auto *gTitle = new QLabel(tr("Glass Background Opacity (keeps text 100% sharp)"), c3);
    m_lblGlassOpacity = new QLabel(QStringLiteral("%1%").arg(m_working.glassOpacity), c3);
    m_lblGlassOpacity->setStyleSheet(QStringLiteral("font-weight: 700;"));
    gHdr->addWidget(gTitle);
    gHdr->addStretch();
    gHdr->addWidget(m_lblGlassOpacity);
    c3Lay->addLayout(gHdr);

    m_sliderGlassOpacity = new QSlider(Qt::Horizontal, c3);
    m_sliderGlassOpacity->setRange(35, 98);
    m_sliderGlassOpacity->setValue(qBound(35, m_working.glassOpacity, 98));
    m_sliderGlassOpacity->setEnabled(m_working.blurMode > 0);
    connect(m_sliderGlassOpacity, &QSlider::valueChanged, this, &MoonAppearanceDialog::onGlassOpacityChanged);
    c3Lay->addWidget(m_sliderGlassOpacity);

    auto *oHdr = new QHBoxLayout();
    auto *oTitle = new QLabel(tr("Window Transparency / Overall Opacity"), c3);
    oTitle->setStyleSheet(QStringLiteral("font-weight: 700;"));
    m_lblOpacity = new QLabel(QStringLiteral("%1%").arg(m_working.opacity), c3);
    m_lblOpacity->setStyleSheet(QStringLiteral("font-weight: 700;"));
    oHdr->addWidget(oTitle);
    oHdr->addStretch();
    oHdr->addWidget(m_lblOpacity);
    c3Lay->addLayout(oHdr);

    m_sliderOpacity = new QSlider(Qt::Horizontal, c3);
    m_sliderOpacity->setRange(50, 100);
    m_sliderOpacity->setValue(m_working.opacity);
    connect(m_sliderOpacity, &QSlider::valueChanged, this, &MoonAppearanceDialog::onOpacityChanged);
    c3Lay->addWidget(m_sliderOpacity);
    tlay->addWidget(c3);

    // Card 4: Auto Compile Delay (1s..30s, default 10s)
    auto *c4 = new QFrame(tab);
    c4->setObjectName(QStringLiteral("MoonSettingCard"));
    auto *c4Lay = new QVBoxLayout(c4);
    c4Lay->setContentsMargins(14, 12, 14, 12);
    c4Lay->setSpacing(6);

    auto *dHdr = new QHBoxLayout();
    auto *dTitle = new QLabel(tr("Auto Compile Delay after pausing typing"), c4);
    dTitle->setStyleSheet(QStringLiteral("font-weight: 700;"));
    m_lblDelay = new QLabel(QStringLiteral("%1s").arg(m_working.autoCompileDelayMs / 1000), c4);
    m_lblDelay->setStyleSheet(QStringLiteral("font-weight: 700;"));
    dHdr->addWidget(dTitle);
    dHdr->addStretch();
    dHdr->addWidget(m_lblDelay);
    c4Lay->addLayout(dHdr);

    m_sliderDelay = new QSlider(Qt::Horizontal, c4);
    m_sliderDelay->setRange(1, 30);
    m_sliderDelay->setValue(qBound(1, m_working.autoCompileDelayMs / 1000, 30));
    connect(m_sliderDelay, &QSlider::valueChanged, this, &MoonAppearanceDialog::onDelayChanged);
    c4Lay->addWidget(m_sliderDelay);
    tlay->addWidget(c4);

    tlay->addStretch();
    scroll->setWidget(tab);
    return scroll;
}

void MoonAppearanceDialog::onThemeClicked(const QString &themeId)
{
    if (m_working.themeId == themeId) return;
    m_working.themeId = themeId;
    for (auto it = m_cards.cbegin(); it != m_cards.cend(); ++it) {
        it.value()->setSelected(it.key() == themeId);
    }
    emit liveSettingsChanged(m_working);
}

void MoonAppearanceDialog::onOpacityChanged(int val)
{
    m_working.opacity = val;
    m_lblOpacity->setText(QStringLiteral("%1%").arg(val));
    if (m_parentWin) {
        m_parentWin->setWindowOpacity(val / 100.0);
    }
}

void MoonAppearanceDialog::onGlassOpacityChanged(int val)
{
    m_working.glassOpacity = val;
    if (m_lblGlassOpacity) {
        m_lblGlassOpacity->setText(QStringLiteral("%1%").arg(val));
    }
    if (m_glassDebounceTimer) {
        m_glassDebounceTimer->start();
    }
}

void MoonAppearanceDialog::onDelayChanged(int val)
{
    m_working.autoCompileDelayMs = val * 1000;
    m_lblDelay->setText(QStringLiteral("%1s").arg(val));
}

void MoonAppearanceDialog::onResetCurrentTab()
{
    if (m_tabs->currentIndex() == 0) {
        onThemeClicked(QStringLiteral("tokyonight_moon"));
    } else {
        if (m_glassDebounceTimer) m_glassDebounceTimer->stop();
        const QSignalBlocker b1(m_chkMinimalUI);
        const QSignalBlocker b2(m_chkHideStatusBar);
        const QSignalBlocker b3(m_chkHideMenuBar);
        const QSignalBlocker b4(m_chkSmoothCursor);
        const QSignalBlocker b5(m_chkAutoOpenLog);
        const QSignalBlocker b6(m_cmbUiFont);
        const QSignalBlocker b7(m_cmbLineNumbers);
        const QSignalBlocker b8(m_cmbBlurMode);
        const QSignalBlocker b9(m_sliderGlassOpacity);
        const QSignalBlocker b10(m_sliderOpacity);
        const QSignalBlocker b11(m_sliderDelay);

        m_chkMinimalUI->setChecked(true);
        m_chkHideStatusBar->setChecked(true);
        m_chkHideMenuBar->setChecked(true);
        m_chkSmoothCursor->setChecked(true);
        m_chkAutoOpenLog->setChecked(false);
        m_cmbUiFont->setCurrentIndex(0);
        m_cmbLineNumbers->setCurrentIndex(0);
        m_cmbBlurMode->setCurrentIndex(0);
        m_sliderGlassOpacity->setValue(78);
        m_sliderGlassOpacity->setEnabled(false);
        m_lblGlassOpacity->setText(QStringLiteral("78%"));
        m_sliderOpacity->setValue(100);
        m_lblOpacity->setText(QStringLiteral("100%"));
        m_sliderDelay->setValue(10);
        m_lblDelay->setText(QStringLiteral("10s"));

        m_working.minimalUI = true;
        m_working.hideStatusBar = true;
        m_working.hideMenuBar = true;
        m_working.smoothCursor = true;
        m_working.autoOpenLogOnError = false;
        m_working.uiFontFamily.clear();
        m_working.lineNumberMode = 0;
        m_working.blurMode = 0;
        m_working.glassOpacity = 78;
        m_working.opacity = 100;
        m_working.autoCompileDelayMs = 10000;
        emit liveSettingsChanged(m_working);
    }
}

void MoonAppearanceDialog::onCancel()
{
    if (m_glassDebounceTimer) m_glassDebounceTimer->stop();
    reject();
}

void MoonAppearanceDialog::onSave()
{
    if (m_glassDebounceTimer) m_glassDebounceTimer->stop();
    m_working.minimalUI = m_chkMinimalUI->isChecked();
    m_working.hideStatusBar = m_chkHideStatusBar->isChecked();
    m_working.hideMenuBar = m_chkHideMenuBar->isChecked();
    m_working.smoothCursor = m_chkSmoothCursor->isChecked();
    m_working.autoOpenLogOnError = m_chkAutoOpenLog->isChecked();
    m_working.uiFontFamily = m_cmbUiFont->currentData().toString();
    m_working.lineNumberMode = m_cmbLineNumbers->currentData().toInt();
    m_working.blurMode = m_cmbBlurMode->currentData().toInt();
    m_working.glassOpacity = m_sliderGlassOpacity->value();
    m_working.opacity = m_sliderOpacity->value();
    m_working.autoCompileDelayMs = m_sliderDelay->value() * 1000;
    accept();
}
