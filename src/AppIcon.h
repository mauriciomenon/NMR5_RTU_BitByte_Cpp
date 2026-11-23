#pragma once

#include <QDir>
#include <QIcon>

// Window and taskbar icon on every OS: each PNG of the ":/icon" resource (tools/icon, CMakeLists.txt) at its own
// size. The exe and installer (tools/sfx/nmr5_rtu.ico) and the Linux menu entry (tools/linux) use the same picture.
[[nodiscard]] inline QIcon appIcon()
{
    QIcon icon;
    for (const QFileInfo& file : QDir(QStringLiteral(":/icon")).entryInfoList(QDir::Files)) {
        icon.addFile(file.filePath());
    }
    return icon;
}
