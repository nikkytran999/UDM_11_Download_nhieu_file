#pragma once
#include <QtWidgets/QWidget>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtCore/QTimer>
#include <QtCore/QElapsedTimer>

enum class TransferStatus {
    Queued,
    Downloading,
    Completed,
    FailedOrCanceled
};

class DownloadItemWidget : public QWidget {
    Q_OBJECT
public:
    explicit DownloadItemWidget(const QString& taskId,
                                const QString& fileName,
                                qint64 totalBytes,
                                QWidget* parent = nullptr);

    QString taskId() const { return m_taskId; }
    QString fileName() const { return m_fileName; }
    TransferStatus status() const { return m_status; }

    void setStatus(TransferStatus status, const QString& detailMessage = QString());
    void updateReceivedBytes(qint64 bytesReceived, qint64 totalBytes);

signals:
    void cancelRequested(const QString& taskId);

private slots:
    void onSpeedTimerTick();

private:
    static QString formatSize(qint64 bytes);
    static QString formatSpeed(double bytesPerSec);

    QString m_taskId;
    QString m_fileName;
    qint64 m_totalBytes = 0;
    qint64 m_receivedBytes = 0;
    qint64 m_lastTickBytes = 0;
    TransferStatus m_status = TransferStatus::Queued;

    QLabel* m_nameLabel = nullptr;
    QLabel* m_sizeLabel = nullptr;
    QLabel* m_speedLabel = nullptr;
    QLabel* m_statusLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;
    QPushButton* m_cancelBtn = nullptr;

    QTimer* m_speedTimer = nullptr;
    QElapsedTimer m_elapsed;
};