// DownloadWorker.h - tai MOT file tren mot Data Socket rieng (TV2)
#pragma once

#include <QObject>
#include <QRunnable>
#include <QString>
#include <atomic>

struct DownloadTask {
    int     id = 0;              // DownloadManager cap, GUI dung de tim dung dong
    QString fileName;            // ten file tren Server
    QString savePath;            // duong dan day du, GUI da xu ly trung ten
    bool    overwrite = false;   // true: ghi de file cu
    QString serverIp;
    int     dataPort = 8081;
    int     timeoutSec = 10;
};

class DownloadWorker : public QObject, public QRunnable {
    Q_OBJECT
public:
    enum class Result { Completed, Canceled, Failed };
    Q_ENUM(Result)

    explicit DownloadWorker(const DownloadTask& task, QObject* parent = nullptr);

    void run() override;   // chay trong thread cua QThreadPool
    void cancel();         // goi truc tiep tu thread khac duoc (chi bat co atomic)

signals:
    void started(int id);
    void progress(int id, qint64 received, qint64 total, double bytesPerSec);
    void finished(int id, DownloadWorker::Result result, QString error);  // luon phat dung 1 lan

private:
    const DownloadTask task_;
    std::atomic<bool>  canceled_{false};
};
