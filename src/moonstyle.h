#ifndef HEADER_MOONSTYLE
#define HEADER_MOONSTYLE

#include "mostQtHeaders.h"
#include <QSortFilterProxyModel>

class QFormatScheme;
class QMainWindow;
class QSettings;
class QCheckBox;
class QComboBox;
class QSlider;
class QLabel;
class QTabWidget;
class QLineEdit;
class QListWidget;
class QListWidgetItem;

struct MoonTheme {
    QString id;
    QString name;
    bool isLight;
    bool highContrast;
    QString bgDark;
    QString bg;
    QString bgCard;
    QString bgHighlight;
    QString bgVisual;
    QString bgSearch;
    QString border;
    QString fg;
    QString fgDark;
    QString comment;
    QString blue;
    QString cyan;
    QString teal;
    QString green;
    QString yellow;
    QString orange;
    QString magenta;
    QString red;
};

struct MoonSettings {
    QString themeId = QStringLiteral("tokyonight_moon");
    QString uiFontFamily;   // empty = auto (VictorMono NF / VictorMono NFP)
    bool smoothCursor = true;
    int lineNumberMode = 0; // 0 = Absolute, 1 = Hybrid (Neovim), 2 = Relative
    int opacity = 100;      // 50..100 (%) overall window opacity
    int blurMode = 0;       // 0 = Off, 1 = Acrylic, 2 = Mica, 3 = Mica Alt
    int glassOpacity = 78;  // 35..100 (%) surface alpha when blur is enabled
    bool autoCompile = false;
    int autoCompileDelayMs = 10000; // 10 seconds default
    bool autoOpenLogOnError = false;
    bool minimalUI = true;
    bool hideStatusBar = true;
    bool hideMenuBar = true;
    bool sidebarVisible = true;
    int sidebarWidth = 240;
    int editorZoomOffset = 0;
    QByteArray sidebarSplitterState;

    void load(QSettings *settings);
    void save(QSettings *settings) const;
};

class MoonStyleManager
{
public:
    static const QList<MoonTheme> &themes();
    static MoonTheme themeById(const QString &id);
    static QString resolveMonoFontFamily();
    static QString resolveUiFontFamily(const QString &preferred = QString());
    static QIcon makeIcon(const QString &name, const QString &colorHex, int sizePx = 15);
    static QString buildStyleSheet(const MoonTheme &t, const QString &monoFont,
                                   const QString &uiFont,
                                   int blurMode = 0, int glassOpacity = 100);
    static void applyThemeToFormatScheme(QFormatScheme *scheme, const MoonTheme &t);
    static void applyWindowBackdrop(QMainWindow *win, const MoonSettings &settings);
    static void applyAll(QMainWindow *win, QFormatScheme *scheme, const MoonSettings &settings);
};

class MoonFilesFilterProxy : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit MoonFilesFilterProxy(QObject *parent = nullptr);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
};

struct MoonPaletteItem {
    QString title;
    QString subtitle;
    QString shortcut;
    QString kind; // "action", "file", "theme", "line"
    QString payload;
    QAction *action = nullptr;
};

class MoonCommandPalette : public QDialog
{
    Q_OBJECT
public:
    explicit MoonCommandPalette(const MoonTheme &theme, const QList<MoonPaletteItem> &items,
                                QWidget *parent = nullptr);
    bool hasSelection() const { return m_hasSelection; }
    MoonPaletteItem selectedItem() const { return m_selected; }

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override;
    void showEvent(QShowEvent *ev) override;

private slots:
    void onFilterChanged(const QString &text);
    void onItemActivated(QListWidgetItem *item);

private:
    static int fuzzyScore(const QString &query, const QString &haystack);
    void populateList(const QString &query);

    MoonTheme m_theme;
    QList<MoonPaletteItem> m_allItems;
    QLineEdit *m_input = nullptr;
    QListWidget *m_list = nullptr;
    bool m_hasSelection = false;
    MoonPaletteItem m_selected;
};

class MoonThemeCard : public QFrame
{
    Q_OBJECT
public:
    MoonThemeCard(const MoonTheme &theme, bool selected, QWidget *parent = nullptr);
    void setSelected(bool selected);
    QString themeId() const { return m_theme.id; }

signals:
    void clicked(const QString &themeId);

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    MoonTheme m_theme;
    QLabel *m_checkLabel;
};

class MoonAppearanceDialog : public QDialog
{
    Q_OBJECT
public:
    MoonAppearanceDialog(QMainWindow *parentWin, QFormatScheme *scheme,
                         const MoonSettings &current, QWidget *parent = nullptr);
    MoonSettings resultSettings() const { return m_working; }
    MoonSettings settings() const { return m_working; }

signals:
    void liveSettingsChanged(const MoonSettings &settings);

private slots:
    void onThemeClicked(const QString &themeId);
    void onOpacityChanged(int val);
    void onGlassOpacityChanged(int val);
    void onDelayChanged(int val);
    void onResetCurrentTab();
    void onCancel();
    void onSave();

private:
    QWidget *buildThemesTab();
    QWidget *buildEditorTab();

    QMainWindow *m_parentWin;
    QFormatScheme *m_scheme;
    MoonSettings m_original;
    MoonSettings m_working;

    QTimer *m_glassDebounceTimer = nullptr;
    QTabWidget *m_tabs = nullptr;
    QMap<QString, MoonThemeCard *> m_cards;

    QCheckBox *m_chkMinimalUI = nullptr;
    QCheckBox *m_chkHideStatusBar = nullptr;
    QCheckBox *m_chkHideMenuBar = nullptr;
    QCheckBox *m_chkSmoothCursor = nullptr;
    QCheckBox *m_chkAutoOpenLog = nullptr;
    QComboBox *m_cmbUiFont = nullptr;
    QComboBox *m_cmbLineNumbers = nullptr;
    QComboBox *m_cmbBlurMode = nullptr;
    QSlider *m_sliderGlassOpacity = nullptr;
    QLabel *m_lblGlassOpacity = nullptr;
    QSlider *m_sliderOpacity = nullptr;
    QLabel *m_lblOpacity = nullptr;
    QSlider *m_sliderDelay = nullptr;
    QLabel *m_lblDelay = nullptr;
};

#endif // HEADER_MOONSTYLE
