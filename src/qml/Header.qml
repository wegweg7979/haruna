/*
 * SPDX-FileCopyrightText: 2020 George Florea Bănuș <georgefb899@gmail.com>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQml

import org.kde.ki18n
import org.kde.kirigami as Kirigami

import org.kde.haruna
import org.kde.haruna.settings

ToolBar {
    id: root

    required property MpvVideo m_mpv
    required property MenuBarLoader m_menuBarLoader

    property bool isSmallSize: width < 600
    property int buttonSize: isSmallSize ? 16 : 18

    implicitHeight: 44
    padding: 0
    position: ToolBar.Header

    background: Rectangle {
        color: theme.darkBackground

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: theme.lighterBackground
        }
    }

    state: {
        const mainWindow = Window.window as Main
        if (!mainWindow.isFullScreen() && GeneralSettings.showHeader) {
            return "visible"
        } else {
            return "hidden"
        }
    }

    onVisibleChanged: {
        const mainWindow = Window.window as Main
        mainWindow.resizeWindow()
    }

    RowLayout {
        id: headerRow

        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        spacing: 8

        // ---------------- wordmark ----------------
        Text {
            text: "HARUNA"
            font.family: theme.pixelFontFamily
            font.pixelSize: 22
            font.bold: true
            color: theme.accent
            Layout.alignment: Qt.AlignVCenter
        }

        Text {
            text: root.m_mpv.mediaTitle !== "" ? root.m_mpv.mediaTitle : KI18n.i18nc("@info", "media player")
            font.family: theme.fontFamily
            font.pixelSize: 11
            color: theme.muted
            elide: Text.ElideRight
            Layout.maximumWidth: 260
            Layout.alignment: Qt.AlignVCenter
        }

        Rectangle {
            Layout.preferredWidth: 1
            Layout.preferredHeight: 22
            Layout.leftMargin: 4
            Layout.rightMargin: 2
            color: theme.lighterBackground
        }

        HamburgerMenu {
            m_mpv: root.m_mpv
            m_menuBarLoader: root.m_menuBarLoader

            position: HamburgerMenu.Position.Header
            visible: !root.m_menuBarLoader.visible || root.m_menuBarLoader.isShowAnimationRunning

            icon.width: root.buttonSize
            icon.height: root.buttonSize
        }

        HuruToolButton {
            action: HarunaApp.actions.openFileAction
            icon.width: root.buttonSize
            icon.height: root.buttonSize
        }

        HuruToolButton {
            action: HarunaApp.actions.openUrlAction
            icon.width: root.buttonSize
            icon.height: root.buttonSize
        }

        Rectangle {
            Layout.preferredWidth: 1
            Layout.preferredHeight: 22
            color: theme.lighterBackground
        }

        HuruToolButton {
            id: subtitleMenuButton

            text: KI18n.i18nc("@action:intoolbar", "Subtitles")
            icon.name: "add-subtitle"
            icon.width: root.buttonSize
            icon.height: root.buttonSize
            enabled: root.m_mpv.subtitleTracksModel.rowCount > 1
            display: root.isSmallSize ? AbstractButton.IconOnly : AbstractButton.TextBesideIcon

            onReleased: {
                subtitleMenu.visible = !subtitleMenu.visible
            }

            SubtitleTracksMenu {
                id: subtitleMenu

                m_mpv: root.m_mpv
                isPrimarySubtitleMenu: true

                y: parent.height + 6
            }
        }

        HuruToolButton {
            text: KI18n.i18nc("@action:intoolbar", "Audio")
            icon.name: "audio-volume-high"
            icon.width: root.buttonSize
            icon.height: root.buttonSize
            enabled: root.m_mpv.audioTracksModel.rowCount > 0
            display: root.isSmallSize ? AbstractButton.IconOnly : AbstractButton.TextBesideIcon

            onReleased: {
                audioMenu.visible = !audioMenu.visible
            }

            AudioTracksMenu {
                id: audioMenu

                m_mpv: root.m_mpv

                y: parent.height + 6
                model: root.m_mpv.audioTracksModel
            }
        }

        Item {
            Layout.fillWidth: true
        }

        HuruToolButton {
            action: HarunaApp.actions.configureAction
            icon.width: root.buttonSize
            icon.height: root.buttonSize
            display: root.isSmallSize ? AbstractButton.IconOnly : AbstractButton.TextBesideIcon
        }
    }


    states: [
        State {
            name: "hidden"
            PropertyChanges {
                root.height: 0
                root.opacity: 0
                root.visible: false
            }
        },
        State {
            name : "visible"
            PropertyChanges {
                root.height: root.implicitHeight
                root.opacity: 1
                root.visible: true
            }
        }
    ]

    transitions: [
        Transition {
            from: "visible"
            to: "hidden"

            SequentialAnimation {
                ParallelAnimation {
                    NumberAnimation {
                        target: root
                        property: "opacity"
                        duration: Kirigami.Units.veryShortDuration
                        easing.type: Easing.Linear
                    }
                    NumberAnimation {
                        target: root
                        property: "height"
                        duration: Kirigami.Units.veryShortDuration
                        easing.type: Easing.Linear
                    }
                }
                PropertyAction {
                    target: root
                    property: "visible"
                    value: false
                }
            }
        },
        Transition {
            from: "hidden"
            to: "visible"

            SequentialAnimation {
                PropertyAction {
                    target: root
                    property: "visible"
                    value: true
                }
                ParallelAnimation {
                    NumberAnimation {
                        target: root
                        property: "height"
                        duration: Kirigami.Units.veryShortDuration
                        easing.type: Easing.Linear
                    }
                    NumberAnimation {
                        target: root
                        property: "opacity"
                        duration: Kirigami.Units.veryShortDuration
                        easing.type: Easing.Linear
                    }
                }
            }
        }
    ]
}
