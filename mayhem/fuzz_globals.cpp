// Definitions main.cpp would provide (the harnesses don't link main.cpp, which owns main(),
// signal handling and the pty loop).
#include <QtCore/QtCore>
#include <atomic>
#include <memory>

std::unique_ptr<QSettings> conf;
QStringList cppsArgs;
QStringList cpiArgs;
std::atomic_bool gQuitRequested = false;

QString aoutName()
{
    return QDir::tempPath() + "/.cpi-fuzz.out";
}
