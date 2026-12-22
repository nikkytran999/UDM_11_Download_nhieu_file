// Chay thu DownloadWorker (tam thoi, TV3 se thay bang main cua GUI)
#include <QCoreApplication>
#include <QDebug>
#include <QThreadPool>

#include "DownloadWorker.h"

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);

    DownloadTask task;
    task.id = 1;
    task.fileName = "test.bin";
    DownloadWorker worker(task);

    QObject::connect(&worker, &DownloadWorker::progress, &app,
        [](int id, qint64 got, qint64 total, double speed) {
            qDebug() << "file" << id << got * 100 / total << "%" << speed / 1024 << "KB/s";
        });
    QObject::connect(&worker, &DownloadWorker::finished, &app,
        [&app](int id, DownloadWorker::Result r, const QString&) {
            qDebug() << "file" << id << "xong:" << r;
            app.quit();
        });

    QThreadPool::globalInstance()->start(&worker);
    const int code = app.exec();
    QThreadPool::globalInstance()->waitForDone();
    return code;
}
