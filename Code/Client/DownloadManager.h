// ============================================================================
//  DownloadManager.h  -  hang doi tai va gioi han so file tai song song (TV4)
//
//  GUI goi enqueue() / cancel(); manager chay toi da maxConcurrent worker cung
//  luc, file con lai xep hang (vao truoc chay truoc) va tu chay khi co cho trong.
//
//  Moi ham public phai goi tu thread tao ra manager (UI thread). Moi signal cung
//  duoc phat tren thread do nen GUI cap nhat widget truc tiep duoc.
//
//  Moi id nhan dung MOT finished. File bi huy khi con xep hang thi khong co started.
// ============================================================================
#pragma once

#include <QHash>
#include <QObject>
#include <QQueue>
#include <QString>
#include <QThreadPool>

#include "DownloadWorker.h"

class DownloadManager : public QObject {
    Q_OBJECT
public:
    explicit DownloadManager(int maxConcurrent = 3, QObject* parent = nullptr);

    // Huy moi file dang tai va cho cac worker thoat (khong phat finished nua).
    ~DownloadManager() override;

    // Them file vao hang doi, tra ve id (> 0) do manager cap; task.id bi bo qua.
    // Worker khong bao gio bat dau ngay trong enqueue(), nen GUI kip luu id
    // truoc khi nhan signal dau tien.
    int enqueue(DownloadTask task);

    // Huy mot file dang cho hoac dang tai. Id la hoac da xong thi bo qua.
    void cancel(int id);
    void cancelAll();

    int maxConcurrent() const { return maxConcurrent_; }
    int activeCount() const { return static_cast<int>(active_.size()); }
    int queuedCount() const { return static_cast<int>(queue_.size()); }

signals:
    void started(int id);
    void progress(int id, qint64 received, qint64 total, double bytesPerSec);
    void finished(int id, DownloadWorker::Result result, QString error);
    void allFinished();   // khong con file nao dang tai hoac dang cho

protected:
    // Tach rieng de test thay bang worker khac.
    virtual DownloadWorker* createWorker(const DownloadTask& task);

private:
    struct Active {
        DownloadWorker*        worker = nullptr;
        bool                   reported = false;   // worker da phat finished chua
        DownloadWorker::Result result = DownloadWorker::Result::Failed;
        QString                error;
    };

    void scheduleLater();
    void startNext();
    void startWorker(const DownloadTask& task);
    void onWorkerReturned(int id);
    void emitIfIdle();

    const int           maxConcurrent_;
    int                 nextId_ = 1;
    bool                busy_ = false;   // da co file ma chua phat allFinished
    QQueue<DownloadTask> queue_;
    QHash<int, Active>  active_;
    QThreadPool         pool_;   // rieng cho viec tai, khong dung chung globalInstance
};
