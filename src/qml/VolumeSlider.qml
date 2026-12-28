/*
 * SPDX-FileCopyrightText: 2023 George Florea Bănuș <georgefb899@gmail.com>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Controls

import org.kde.haruna
import org.kde.haruna.settings

Slider {
    id: root

    required property MpvItem m_mpv

    property alias label: volumeLabel

    from: 0
    to: root.m_mpv.volumeMax
    value: root.m_mpv.volume
    implicitWidth: 100
    implicitHeight: 28
    wheelEnabled: true
    stepSize: AudioSettings.volumeStep
    leftPadding: 0
    rightPadding: 0

    handle: Item { visible: false }
    background: Item {
        scale: root.mirrored ? -1 : 1

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: 6
            radius: Math.min(3, theme.radius)
            color: theme.lighterBackground

            Rectangle {
                width: root.position * parent.width
                height: parent.height
                radius: Math.min(3, theme.radius)
                color: theme.accent
            }
        }
    }

    onPressedChanged: {
        root.m_mpv.volume = value.toFixed(0)
    }

    onValueChanged: {
        if (!root.m_mpv.isReady) {
            return
        }

        root.m_mpv.volume = value.toFixed(0)
    }

    Label {
        id: volumeLabel
        text: Math.round(root.value)
        anchors.centerIn: root
        color: theme.brightForeground
        font.family: theme.fontFamily
        padding: 2
        leftPadding: 5
        rightPadding: 5
        background: Rectangle {
            color: theme.darkBackground
            radius: 3
            border.width: 1
            border.color: theme.accent
        }
    }
}
