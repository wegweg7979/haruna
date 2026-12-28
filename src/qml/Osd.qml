/*
 * SPDX-FileCopyrightText: 2020 George Florea Bănuș <georgefb899@gmail.com>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Controls

import org.kde.haruna.settings

Item {
    id: root

    required property int maxWidth

    property bool active: false

    Label {
        id: label

        property int textWidth: Math.ceil(textMetrics.advanceWidth) + padding * 2

        x: 14
        y: 14
        width: textWidth > root.maxWidth ? root.maxWidth : undefined
        visible: false
        background: Rectangle {
            color: theme.darkBackground
            radius: 4
            border.width: 1
            border.color: theme.lighterBackground
        }
        padding: 10
        color: theme.brightForeground
        font.family: theme.fontFamily
        font.pointSize: parseInt(OsdSettings.osdFontSize)
        maximumLineCount: 5
        wrapMode: Text.WrapAnywhere

        TextMetrics {
            id: textMetrics

            font: label.font
            text: label.text
        }
    }

    Timer {
        id: timer
        running: false
        repeat: false
        interval: 3000

        onTriggered: {
            label.visible = false
        }
    }

    function message(text: string) : void {
        if (!root.active) {
            return
        }

        if (text === "" || text === null || text === undefined) {
            return
        }

        const osdFontSize = parseInt(OsdSettings.osdFontSize)
        if (osdFontSize === 0) {
            return
        }

        timer.restart()
        label.text = text
        label.visible = true
    }

}
