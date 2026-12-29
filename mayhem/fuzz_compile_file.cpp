// Fuzzes the source-file front end of Compiler::compileFileAndExecute (compiler.cpp): shebang
// stripping, decodeText (UTF-8 or local 8-bit), the `// CXX:` and `// CompileOptions[names]:`
// directives, isCompilerNamed, `cmd` / $(cmd) substitution and QProcess::splitCommand.
//
// compiler.cpp is compiled into this translation unit with QProcess replaced by FuzzProcess, which
// never starts a program (the real code would run g++ and the compiled output, and runs commands
// found in the directives). The parsing code itself is unmodified.
#include "../compiler.h"
#include "../global.h"
#include "../print.h"
#include "../ptyprocess.h"
#include <QtCore/QtCore>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <unistd.h>

class FuzzProcess : public QProcess {
public:
    void start(const QString &, const QStringList &) {}
    qint64 write(const QByteArray &d) { return d.size(); }
    bool waitForBytesWritten(int = 30000) { return true; }
    bool waitForStarted(int = 30000) { return true; }
    bool waitForFinished(int = 30000) { return true; }
    void closeWriteChannel() {}
    int exitCode() const { return 0; }
    QProcess::ExitStatus exitStatus() const { return QProcess::NormalExit; }
    QByteArray readAll() { return "/usr/bin/g++\n"; }  // `which` output
    QByteArray readAllStandardOutput() { return "out\n"; }
    QByteArray readAllStandardError() { return QByteArray(); }
};
#define QProcess FuzzProcess
#include "../compiler.cpp"
#undef QProcess

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    conf = std::make_unique<QSettings>(QDir::tempPath() + "/cpi-fuzz-conf.ini", QSettings::IniFormat);
    conf->setValue("CXX", "g++");
    conf->setValue("CXXFLAGS", "-pipe -std=c++2b");
    conf->setValue("LDFLAGS", "");
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size == 0) {
        return -1;
    }
    const char *tmp = getenv("TMPDIR");
    char path[4096];
    snprintf(path, sizeof(path), "%s/cpi-fuzz-XXXXXX", tmp && *tmp ? tmp : "/tmp");
    int fd = mkstemp(path);
    if (fd < 0) {
        abort();
    }
    size_t off = 0;
    while (off < size) {
        ssize_t n = ::write(fd, data + off, size - off);
        if (n <= 0) {
            abort();
        }
        off += static_cast<size_t>(n);
    }
    close(fd);

    Compiler compiler;
    compiler.compileFileAndExecute(QString::fromLocal8Bit(path));
    unlink(path);
    return 0;
}
