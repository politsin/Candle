#pragma once

#include <QCoreApplication>

inline QString candleResourcePath()
{
#ifdef Q_OS_MACOS
    return QCoreApplication::applicationDirPath() + "/../Resources";
#else
    return QCoreApplication::applicationDirPath();
#endif
}
