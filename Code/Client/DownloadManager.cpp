#include "DownloadManager.h"

#include <QList>
#include <QMetaObject>

#include <utility>

DownloadManager::DownloadManager(int maxConcurrent, QObject* parent)
    : QObject(parent), maxConcurrent_(qMax(1, maxConcurrent)) {
    pool_.setMaxThreadCount(maxConcurrent_);
}

DownloadManager::~DownloadManager() {
    queue_.clear();
    for (const Active& a : std::as_const(active_)) a.worker->cancel();
    pool_.waitForDone();
    for (const Active& a : std::as_const(active_)) delete a.worker;
}

int DownloadManager::enqueue(DownloadTask task) {
    task.id = nextId_++;
    queue_.enqueue(task);
    busy_ = true;
    scheduleLater();
    return task.id;
}

void DownloadManager::cancel(int id) {
    auto it = active_.constFind(id);
    if (it != active_.cend()) {
        it->worker->cancel();   // finished se den khi worker thoat
        return;
    }
    for (qsizetype i = 0; i < queue_.size(); ++i) {
        if (queue_[i].id != id) continue;
        queue_.removeAt(i);
        emit finished(id, DownloadWorker::Result::Canceled, QString());
        emitIfIdle();
        return;
    }
}

void DownloadManager::cancelAll() {
    // Lay danh sach truoc: noi nhan finished co the goi nguoc lai manager.
    QList<int> ids;
    for (const DownloadTask& t : std::as_const(queue_)) ids << t.id;   // hang doi truoc,
    ids << active_.keys();                                             // de khong file nao kip chay
    for (int id : std::as_const(ids)) cancel(id);
}

DownloadWorker* DownloadManager::createWorker(const DownloadTask& task) {
    return new DownloadWorker(task);
}

void DownloadManager::scheduleLater() {
    QMetaObject::invokeMethod(this, [this] { startNext(); }, Qt::QueuedConnection);
}

void DownloadManager::startNext() {
    while (activeCount() < maxConcurrent_ && !queue_.isEmpty())
        startWorker(queue_.dequeue());
}

void DownloadManager::startWorker(const DownloadTask& task) {
    const int id = task.id;
    DownloadWorker* worker = createWorker(task);
    active_.insert(id, Active{worker});

    // Worker phat signal tu thread cua pool -> xep hang ve thread cua manager.
    connect(worker, &DownloadWorker::started, this, &DownloadManager::started, Qt::QueuedConnection);
    connect(worker, &DownloadWorker::progress, this, &DownloadManager::progress, Qt::QueuedConnection);
    connect(worker, &DownloadWorker::finished, this,
        [this, id](int, DownloadWorker::Result result, const QString& error) {
            auto it = active_.find(id);
            if (it == active_.end() || it->reported) return;
            it->reported = true;
            it->result = result;
            it->error = error;
        }, Qt::QueuedConnection);

    // Khong xoa worker ngay khi nhan finished: luc do run() co the chua thoat han.
    // Chi giai phong va nhuong cho cho file sau khi run() da tra ve.
    pool_.start([this, worker, id] {
        worker->run();
        QMetaObject::invokeMethod(this, [this, id] { onWorkerReturned(id); }, Qt::QueuedConnection);
    });
}

void DownloadManager::onWorkerReturned(int id) {
    const Active a = active_.take(id);
    delete a.worker;
    startNext();

    if (a.reported)
        emit finished(id, a.result, a.error);
    else
        emit finished(id, DownloadWorker::Result::Failed,
                      QStringLiteral("Worker dừng mà không báo kết quả"));
    emitIfIdle();
}

void DownloadManager::emitIfIdle() {
    if (!busy_ || !active_.isEmpty() || !queue_.isEmpty()) return;
    busy_ = false;   // chi phat mot lan cho moi dot tai
    emit allFinished();
}
