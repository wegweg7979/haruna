/*
 * SPDX-FileCopyrightText: 2026 Haruna contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "theme.h"

#include <QApplication>
#include <QColor>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QPalette>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTextStream>
#include <QWindow>

#include <Kirigami/Platform/platformtheme.h>

#include <algorithm>

namespace {

const QRegularExpression &colorLine()
{
    static const QRegularExpression re(
        QStringLiteral(R"re(^\s*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*"([^"]*)"\s*$)re"));
    return re;
}

QString valueFor(const QHash<QString, QString> &colors, const QString &key,
                 const QString &fallback)
{
    const QString value = colors.value(key);
    return value.isEmpty() ? fallback : value;
}

}  // namespace

Theme::Theme(const QString &currentDirectory, QObject *parent, const QString &hyprctl)
    : QObject(parent),
      m_currentDirectory(currentDirectory),
      m_hyprctl(hyprctl.isEmpty() ? QStringLiteral("hyprctl") : hyprctl)
{
    if (m_currentDirectory.isEmpty())
        m_currentDirectory = qEnvironmentVariable(
            "HARUNA_THEME_DIR",
            QDir::homePath() + QStringLiteral("/.local/state/omarchy/current/theme"));

    m_debounce.setSingleShot(true);
    m_debounce.setInterval(120);
    connect(&m_debounce, &QTimer::timeout, this, &Theme::reload);
    // A theme swap rewrites and re-symlinks files, producing a burst of
    // file+directory signals; the debounce absorbs it and reload() re-arms
    // the watcher for the new files.
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this,
            [this](const QString &) { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this,
            [this](const QString &) { m_debounce.start(); });

    // Rounding lives behind `hyprctl`, so poll rather than watch a file.
    m_roundingPoll.setInterval(5000);
    connect(&m_roundingPoll, &QTimer::timeout, this, &Theme::refreshRounding);
    m_roundingPoll.start();

    // Reload the palette right away so the first paint is already themed.
    reload();
    m_pixelFontFamily = pixelFamily(m_fontFamily);
    refreshRounding();
}

Theme::~Theme()
{
    if (m_roundProc) {
        m_roundProc->disconnect(this);
        m_roundProc->kill();
        m_roundProc->waitForFinished(200);
        m_roundProc = nullptr;
    }
}

QHash<QString, QString> Theme::readColors(const QString &path)
{
    QHash<QString, QString> colors;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return colors;
    QTextStream stream(&file);
    while (!stream.atEnd()) {
        const auto match = colorLine().match(stream.readLine());
        if (match.hasMatch())
            colors.insert(match.captured(1), match.captured(2));
    }
    return colors;
}

QString Theme::pixelFamily(const QString &fallback)
{
    // HuruPixel ships in the image, but this app can also be installed on a
    // machine without it, so ask the font database instead of naming it blindly.
    if (!qobject_cast<QGuiApplication *>(QCoreApplication::instance()))
        return fallback;
    const QStringList families = QFontDatabase::families();
    for (const QString &family : families) {
        if (family.compare(QStringLiteral("HuruPixel"), Qt::CaseInsensitive) == 0)
            return family;
    }
    return fallback;
}

void Theme::rearmWatcher()
{
    if (!m_watcher.files().isEmpty())
        m_watcher.removePaths(m_watcher.files());
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());

    if (!m_watcher.directories().contains(m_currentDirectory)
        && QFileInfo(m_currentDirectory).isDir())
        m_watcher.addPath(m_currentDirectory);

    const QString colors = m_currentDirectory + QStringLiteral("/colors.toml");
    if (QFileInfo::exists(colors))
        m_watcher.addPath(colors);
}

void Theme::reload()
{
    const QHash<QString, QString> colors =
        readColors(m_currentDirectory + QStringLiteral("/colors.toml"));

    m_accent = valueFor(colors, QStringLiteral("accent"), m_accent);
    m_background = valueFor(colors, QStringLiteral("background"), m_background);
    m_darkBackground = valueFor(colors, QStringLiteral("dark_background"), m_darkBackground);
    m_darkerBackground = valueFor(colors, QStringLiteral("darker_background"), m_darkerBackground);
    m_lighterBackground = valueFor(colors, QStringLiteral("lighter_background"), m_lighterBackground);
    m_foreground = valueFor(colors, QStringLiteral("foreground"), m_foreground);
    m_brightForeground = valueFor(colors, QStringLiteral("bright_foreground"), m_brightForeground);
    m_muted = valueFor(colors, QStringLiteral("muted"), m_muted);
    m_selection = valueFor(colors, QStringLiteral("selection"), m_selection);
    m_red = valueFor(colors, QStringLiteral("red"), m_red);
    m_yellow = valueFor(colors, QStringLiteral("yellow"), m_yellow);
    m_green = valueFor(colors, QStringLiteral("green"), m_green);
    m_lightTheme = colors.value(QStringLiteral("mode")) == QStringLiteral("light");

    // Omarchy records the theme by name beside the directory it links to.
    const QString themeName =
        QFileInfo(m_currentDirectory).dir().absoluteFilePath(QStringLiteral("theme.name"));
    QFile nameFile(themeName);
    if (nameFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString name = QString::fromUtf8(nameFile.readAll()).trimmed();
        if (!name.isEmpty())
            m_name = name;
    }

    // The shell's own font is what the bar is drawn in; a monospace fallback is
    // the honest default when the setting is missing.
    const QString shellToml = qEnvironmentVariable(
        "HARUNA_SHELL_TOML",
        QDir::homePath() + QStringLiteral("/.config/omarchy/shell.toml"));
    QFile toml(shellToml);
    if (toml.open(QIODevice::ReadOnly | QIODevice::Text)) {
        static const QRegularExpression fontRe(
            QStringLiteral(R"re(^\s*font\s*=\s*"([^"]+)")re"),
            QRegularExpression::MultilineOption);
        const auto match = fontRe.match(QString::fromUtf8(toml.readAll()));
        if (match.hasMatch())
            m_fontFamily = match.captured(1);
    }

    rearmWatcher();
    if (m_paletteEnabled)
        apply();
    Q_EMIT changed();
}

void Theme::setPaletteEnabled(bool enabled)
{
    if (m_paletteEnabled == enabled)
        return;
    m_paletteEnabled = enabled;
    if (enabled)
        apply();
    Q_EMIT paletteEnabledChanged();
}

void Theme::apply()
{
    if (!qobject_cast<QApplication *>(QCoreApplication::instance()))
        return;

    // Map the Omarchy palette onto the standard Qt roles so every stock
    // control, dialog and Kirigami colour set lands on the same dark surfaces.
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(m_background));
    palette.setColor(QPalette::WindowText, QColor(m_foreground));
    palette.setColor(QPalette::Base, QColor(m_darkBackground));
    palette.setColor(QPalette::AlternateBase, QColor(m_background));
    palette.setColor(QPalette::ToolTipBase, QColor(m_darkBackground));
    palette.setColor(QPalette::ToolTipText, QColor(m_brightForeground));
    palette.setColor(QPalette::Text, QColor(m_foreground));
    palette.setColor(QPalette::Button, QColor(m_lighterBackground));
    palette.setColor(QPalette::ButtonText, QColor(m_brightForeground));
    palette.setColor(QPalette::BrightText, QColor(m_red));
    palette.setColor(QPalette::Light, QColor(m_lighterBackground));
    palette.setColor(QPalette::Midlight, QColor(m_background));
    palette.setColor(QPalette::Dark, QColor(m_darkBackground));
    palette.setColor(QPalette::Shadow, QColor(m_darkerBackground));
    palette.setColor(QPalette::Highlight, QColor(m_accent));
    palette.setColor(QPalette::HighlightedText, QColor(m_darkBackground));
    palette.setColor(QPalette::Link, QColor(m_accent));
    palette.setColor(QPalette::LinkVisited, QColor(m_accent));
    palette.setColor(QPalette::PlaceholderText, QColor(m_muted));

    palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(m_muted));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor(m_muted));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(m_muted));
    palette.setColor(QPalette::Disabled, QPalette::Button, QColor(m_darkBackground));
    palette.setColor(QPalette::Disabled, QPalette::Base, QColor(m_darkBackground));
    palette.setColor(QPalette::Disabled, QPalette::Highlight, QColor(m_muted));
    palette.setColor(QPalette::Disabled, QPalette::HighlightedText, QColor(m_darkBackground));

    QApplication::setPalette(palette);
    // Breeze ships a light-tuned variant for dark surfaces; without it the dark
    // Breeze glyphs vanish against the Omarchy backgrounds.
    QIcon::setFallbackThemeName(m_lightTheme ? QStringLiteral("breeze") : QStringLiteral("breeze-dark"));

    QFont font = QApplication::font();
    if (font.family() != m_fontFamily) {
        font.setFamily(m_fontFamily);
        QApplication::setFont(font);
    }

    // Kirigami keeps its own colour model on top of the QPalette, so feed the
    // same Omarchy colours into the attached theme of every window. New windows
    // (settings, menus, popups) get them when they are shown.
    if (QCoreApplication::instance() && !m_watchingWindows) {
        QCoreApplication::instance()->installEventFilter(this);
        m_watchingWindows = true;
    }
    const auto windows = QGuiApplication::allWindows();
    for (QWindow *window : windows) {
        applyToWindow(window);
    }
}

void Theme::applyToWindow(QWindow *window)
{
    auto *quickWindow = qobject_cast<QQuickWindow *>(window);
    if (!quickWindow) {
        return;
    }
    QQuickItem *content = quickWindow->contentItem();
    if (!content) {
        return;
    }
    auto *attached = qobject_cast<Kirigami::Platform::PlatformTheme *>(
        qmlAttachedPropertiesObject<Kirigami::Platform::PlatformTheme>(content, true));
    if (!attached) {
        return;
    }
    attached->setCustomBackgroundColor(QColor(m_background));
    attached->setCustomAlternateBackgroundColor(QColor(m_darkBackground));
    attached->setCustomActiveBackgroundColor(QColor(m_lighterBackground));
    attached->setCustomTextColor(QColor(m_foreground));
    attached->setCustomDisabledTextColor(QColor(m_muted));
    attached->setCustomHighlightColor(QColor(m_accent));
    attached->setCustomHighlightedTextColor(QColor(m_darkBackground));
    attached->setCustomActiveTextColor(QColor(m_brightForeground));
    attached->setCustomLinkColor(QColor(m_accent));
    attached->setCustomVisitedLinkColor(QColor(m_accent));
    attached->setCustomPositiveTextColor(QColor(m_green));
    attached->setCustomNeutralTextColor(QColor(m_yellow));
    attached->setCustomNegativeTextColor(QColor(m_red));
    attached->setCustomHoverColor(QColor(m_lighterBackground));
    attached->setCustomFocusColor(QColor(m_accent));
}

bool Theme::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Show) {
        if (auto *window = qobject_cast<QWindow *>(watched)) {
            applyToWindow(window);
        }
    }
    return QObject::eventFilter(watched, event);
}

void Theme::refreshRounding()
{
    // Async: this runs on a 5 s GUI-thread timer, and a synchronous
    // waitForFinished here froze the window whenever hyprctl was slow.
    if (m_roundProc)
        return;
    QProcess *proc = new QProcess(this);
    m_roundProc = proc;
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        if (m_roundProc == proc)
            m_roundProc = nullptr;
        proc->deleteLater();
    });
    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this, proc](int, QProcess::ExitStatus status) {
                if (m_roundProc == proc)
                    m_roundProc = nullptr;
                const QString out = QString::fromUtf8(proc->readAllStandardOutput());
                proc->deleteLater();
                if (status != QProcess::NormalExit)
                    return;
                static const QRegularExpression intRe(QStringLiteral(R"re("int"\s*:\s*(-?\d+))re"));
                const auto match = intRe.match(out);
                if (!match.hasMatch())
                    return;
                const int radius = std::max(0, match.captured(1).toInt());
                if (radius == m_radius)
                    return;
                m_radius = radius;
                Q_EMIT changed();
            });
    proc->start(m_hyprctl, {QStringLiteral("-j"), QStringLiteral("getoption"),
                            QStringLiteral("decoration:rounding")});
}
