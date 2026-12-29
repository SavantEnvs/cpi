// Fuzzes CodeGenerator::generateMainFunc (codegenerator.cpp): the template wrapping of interactive
// input (the `main` detection regex, modifyCode, QString::arg substitution).
// Input: byte 0 = flags (bit0: -qt option, bit1: safe code); the rest is split at the first NUL into
// headers and code (no NUL: all code).
#include "../codegenerator.h"
#include "../compiler.h"
#include "../global.h"
#include <QtCore/QtCore>
#include <cstdint>
#include <cstdlib>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 1) {
        return -1;
    }
    cpiArgs.clear();  // reset per input: the result depends only on the input
    if (data[0] & 1) {
        cpiArgs << "-qt";
    }
    const bool safe = data[0] & 2;

    const QByteArray body(reinterpret_cast<const char *>(data + 1), static_cast<qsizetype>(size - 1));
    const qsizetype nul = body.indexOf('\0');
    const QString headers = nul < 0 ? QString() : QString::fromUtf8(body.left(nul));
    const QString code = QString::fromUtf8(nul < 0 ? body : body.mid(nul + 1));

    CodeGenerator gen(headers, code);
    const QString src = gen.generateMainFunc(safe);

    // Known-answer invariants of the template.
    if (code.contains(QRegularExpression(" main\\s*\\("))) {
        if (src != headers + "\n" + code) {
            abort();
        }
    } else if (!src.contains("int main() {") || !src.contains("auto x_x = ({")) {
        abort();
    }
    return 0;
}
