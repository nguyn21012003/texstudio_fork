#ifndef HEADER_MOONSTYLE
#define HEADER_MOONSTYLE

#include "mostQtHeaders.h"

class QFormatScheme;
class QMainWindow;
class QSettings;
class QCheckBox;
class QComboBox;
class QSlider;
class QLabel;
class QTabWidget;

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
    bool smoothCursor = true;
    int lineNumberMode = 0; // 0 = Absolute, 1 = Hybrid (Neovim), 2 = Relative
    int opacity = 100;      // 50..100 (%)
    bool autoCompile = false;
    int autoCompileDelayMs = 10000; // 10 seconds default
    bool autoOpenLogOnError = false;
    bool minimalUI = true;
    bool hideStatusBar = true;
    bool sidebarVisible = true;
    int sidebarWidth = 240;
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
    static QString buildStyleSheet(const MoonTheme &t, const QString &monoFont);
    static void applyThemeToFormatScheme(QFormatScheme *scheme, const MoonTheme &t);
    static void applyAll(QMainWindow *win, QFormatScheme *scheme, const MoonSettings &settings);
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

    QTabWidget *m_tabs = nullptr;
    QMap<QString, MoonThemeCard *> m_cards;

    QCheckBox *m_chkMinimalUI = nullptr;
    QCheckBox *m_chkHideStatusBar = nullptr;
    QCheckBox *m_chkSmoothCursor = nullptr;
    QCheckBox *m_chkAutoOpenLog = nullptr;
    QComboBox *m_cmbLineNumbers = nullptr;
    QSlider *m_sliderOpacity = nullptr;
    QLabel *m_lblOpacity = nullptr;
    QSlider *m_sliderDelay = nullptr;
    QLabel *m_lblDelay = nullptr;
};

#endif // HEADER_MOONSTYLE
