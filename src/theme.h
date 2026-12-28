/*
 * SPDX-FileCopyrightText: 2026 Haruna contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>

class QEvent;
class QWindow;

// Follows the live Omarchy theme like the other huru apps: the palette from
// colors.toml, the shell font from shell.toml and Hyprland's window rounding.
// Omarchy replaces the theme directory's contents on a switch (files rewritten
// and re-symlinked), so the watcher is re-armed on every change instead of
// trusted to keep firing.
class Theme : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString background READ background NOTIFY changed)
    Q_PROPERTY(QString darkBackground READ darkBackground NOTIFY changed)
    Q_PROPERTY(QString darkerBackground READ darkerBackground NOTIFY changed)
    Q_PROPERTY(QString lighterBackground READ lighterBackground NOTIFY changed)
    Q_PROPERTY(QString foreground READ foreground NOTIFY changed)
    Q_PROPERTY(QString brightForeground READ brightForeground NOTIFY changed)
    Q_PROPERTY(QString muted READ muted NOTIFY changed)
    Q_PROPERTY(QString selection READ selection NOTIFY changed)
    Q_PROPERTY(QString red READ red NOTIFY changed)
    Q_PROPERTY(QString yellow READ yellow NOTIFY changed)
    Q_PROPERTY(QString green READ green NOTIFY changed)
    Q_PROPERTY(QString fontFamily READ fontFamily NOTIFY changed)
    // The image's pixel face for the wordmark; falls back to fontFamily on a
    // machine that does not have it. No NOTIFY: Qt caches its font database per
    // process, so nothing installed at runtime can appear until the next start.
    // CONSTANT, not NOTIFY-less-and-mutable: the value is resolved once in the
    // constructor and a binding on it must not warn.
    Q_PROPERTY(QString pixelFontFamily READ pixelFontFamily CONSTANT)
    Q_PROPERTY(int radius READ radius NOTIFY changed)
    Q_PROPERTY(bool paletteEnabled READ paletteEnabled NOTIFY paletteEnabledChanged)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr,
                   const QString &hyprctl = {});
    ~Theme() override;

    QString name() const { return m_name; }
    QString accent() const { return m_accent; }
    QString background() const { return m_background; }
    QString darkBackground() const { return m_darkBackground; }
    QString darkerBackground() const { return m_darkerBackground; }
    QString lighterBackground() const { return m_lighterBackground; }
    QString foreground() const { return m_foreground; }
    QString brightForeground() const { return m_brightForeground; }
    QString muted() const { return m_muted; }
    QString selection() const { return m_selection; }
    QString red() const { return m_red; }
    QString yellow() const { return m_yellow; }
    QString green() const { return m_green; }
    QString fontFamily() const { return m_fontFamily; }
    QString pixelFontFamily() const { return m_pixelFontFamily; }
    int radius() const { return m_radius; }
    bool paletteEnabled() const { return m_paletteEnabled; }

    // Push the Omarchy palette and font into the running application so that
    // stock Qt Quick Controls, Kirigami and the settings pages follow the theme
    // like the hand-drawn huru windows do.
    void apply();
    // A KDE colour scheme chosen in the settings window takes over the palette;
    // the Omarchy theme still drives QML bindings and the font.
    void setPaletteEnabled(bool enabled);

    // Omarchy's colors.toml is a flat `key = "#rrggbb"` list, so a line parser is
    // enough and keeps TOML out of the build. Static for the headless tests.
    static QHash<QString, QString> readColors(const QString &path);
    static QString pixelFamily(const QString &fallback);

Q_SIGNALS:
    void changed();
    void paletteEnabledChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void reload();
    void rearmWatcher();
    void refreshRounding();
    void applyToWindow(QWindow *window);

    QString m_currentDirectory;
    QString m_hyprctl;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QTimer m_roundingPoll;
    QProcess *m_roundProc = nullptr;
    bool m_paletteEnabled = true;
    bool m_watchingWindows = false;

    QString m_name = QStringLiteral("omarchy");
    QString m_accent = QStringLiteral("#7aa2f7");
    QString m_background = QStringLiteral("#1a1b26");
    QString m_darkBackground = QStringLiteral("#13141c");
    QString m_darkerBackground = QStringLiteral("#0e0e14");
    QString m_lighterBackground = QStringLiteral("#24283b");
    QString m_foreground = QStringLiteral("#a9b1d6");
    QString m_brightForeground = QStringLiteral("#c0caf5");
    QString m_muted = QStringLiteral("#414868");
    QString m_selection = QStringLiteral("#364a82");
    QString m_red = QStringLiteral("#f7768e");
    QString m_yellow = QStringLiteral("#e0af68");
    QString m_green = QStringLiteral("#9ece6a");
    QString m_fontFamily = QStringLiteral("monospace");
    QString m_pixelFontFamily = QStringLiteral("monospace");
    int m_radius = 0;
    bool m_lightTheme = false;
};
