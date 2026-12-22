#include "DownloadWorker.h"

#include <QElapsedTimer>
#include <QThread>

DownloadWorker::DownloadWorker(const DownloadTask& task, QObject* parent)
    : QObject(parent), task_(task) {
    setAutoDelete(false);   // DownloadManager goi deleteLater() khi nhan finished
}

void DownloadWorker::cancel() { canceled_ = true; }

// TUAN 1: GIA LAP tai 5 MB de TV3, TV4 ghep thu. Chua dung mang, chua ghi file.
// TUAN 2-3: connectTo -> REQ_DOWNLOAD -> RESP_FILE_INFO -> DATA_CHUNK -> .part -> rename.
// TUAN 4: CANCEL_TRANSFER, mat ket noi, xoa .part.
void DownloadWorker::run() {
    emit started(task_.id);

    const qint64 total = 5 * 1024 * 1024;
    const qint64 chunk = 64 * 1024;
    qint64 received = 0, lastBytes = 0;
    QElapsedTimer timer;
    timer.start();

    while (received < total) {
        if (canceled_) {
            emit finished(task_.id, Result::Canceled, QString());
            return;
        }
        QThread::msleep(50);
        received = qMin(received + chunk, total);

        const qint64 ms = timer.elapsed();
        if (ms >= 500 || received == total) {   // cap nhat moi 500 ms
            const double speed = (received - lastBytes) * 1000.0 / qMax<qint64>(ms, 1);
            emit progress(task_.id, received, total, speed);
            lastBytes = received;
            timer.restart();
        }
    }
    emit finished(task_.id, Result::Completed, QString());
}
