#include <QAtomicScopedValueRollback>
#include <QDebug>
#include <QFile>
#include <QSemaphore>
#include <QTemporaryDir>
#include <QThread>

#include <atomic>
#include <stdexcept>

using namespace Qt::StringLiterals;

// 別のスレッド（進み具合を表示する側など）から読まれる。
static std::atomic<bool> importing = false;

static void importFile(const QString &path)
{
    const QAtomicScopedValueRollback rollback(importing, true);
    qDebug() << "  関数の中:" << importing.load();

    if (!QFile::exists(path))
        return;
    if (path.endsWith(u".broken"_s))
        throw std::runtime_error("壊れたファイル");
    // ファイルを取り込む
}

static std::atomic<int> importedCount = 0;

// 全部を取り込めたときだけ、importedCount を増やしたままにする。
static bool importAll(const QStringList &paths)
{
    QAtomicScopedValueRollback rollback(importedCount);
    for (const QString &path : paths) {
        if (!QFile::exists(path))
            return false;
        ++importedCount;
    }
    rollback.commit();
    return true;
}

static QString createFile(const QTemporaryDir &dir, const QString &name)
{
    const QString path = dir.filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        qFatal("cannot create %s", qPrintable(path));
    return path;
}

int main()
{
    qSetMessagePattern(u"%{message}"_s);

    const QTemporaryDir dir;
    const QString missing = dir.filePath(u"missing.txt"_s);
    const QString broken = createFile(dir, u"sample.broken"_s);
    const QString a = createFile(dir, u"a.txt"_s);
    const QString b = createFile(dir, u"b.txt"_s);

    qDebug() << "見つからないファイル（途中の return）";
    importFile(missing);
    qDebug() << "  関数の後:" << importing.load();

    qDebug() << "壊れたファイル（例外）";
    try {
        importFile(broken);
    } catch (const std::exception &e) {
        qDebug() << "  例外:" << e.what();
    }
    qDebug() << "  関数の後:" << importing.load();

    qDebug() << "別のスレッドから読む";
    QSemaphore started;
    QSemaphore finish;
    std::unique_ptr<QThread> worker(QThread::create([&] {
        const QAtomicScopedValueRollback rollback(importing, true);
        started.release();
        finish.acquire();
    }));
    worker->start();
    started.acquire();
    qDebug() << "  処理の途中:" << importing.load();
    finish.release();
    worker->wait();
    qDebug() << "  処理の後:" << importing.load();

    qDebug() << "commit()";
    qDebug() << "  全部ある:" << importAll({ a, b }) << importedCount.load();
    qDebug() << "  途中で失敗:" << importAll({ a, missing }) << importedCount.load();
    return 0;
}
