#include "DownloadItemWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>

DownloadItemWidget::DownloadItemWidget(const QString& taskId,
                                       const QString& fileName,
                                       qint64 totalBytes,
                                       QWidget* parent)
    : QWidget(parent), m_taskId(taskId), m_fileName(fileName), m_totalBytes(totalBytes) {

    auto* card = new QFrame(this);
    card->setFrameShape(QFrame::StyledPanel);
    card->setStyleSheet("QFrame { background: #ffffff; border: 1px solid #d0d7de; border-radius: 6px; }");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(card);

    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(10, 8, 10, 8);
    cardLayout->setSpacing(6);

    // Dòng 1: Tên file + Nút Hủy
    auto* topRow = new QHBoxLayout();
    m_nameLabel = new QLabel(m_fileName, card);
    m_nameLabel->setStyleSheet("font-weight: bold; border: none;");
    m_cancelBtn = new QPushButton("Hủy", card);
    m_cancelBtn->setFixedWidth(60);
    m_cancelBtn->setStyleSheet(
        "QPushButton { background: #ef4444; color: white; border-radius: 4px; padding: 3px 8px; border: none; }"
        "QPushButton:hover { background: #dc2626; }"
        "QPushButton:disabled { background: #cbd5e1; color: #64748b; }");
    topRow->addWidget(m_nameLabel, 1);
    topRow->addWidget(m_cancelBtn);

    // Dòng 2: Thanh tiến trình
    m_progressBar = new QProgressBar(card);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    m_progressBar->setFixedHeight(18);

    // Dòng 3: Dung lượng | Tốc độ | Trạng thái
    auto* bottomRow = new QHBoxLayout();
    m_sizeLabel = new QLabel(QString("0 B / %1").arg(formatSize(m_totalBytes)), card);
    m_sizeLabel->setStyleSheet("color: #475569; font-size: 12px; border: none;");
    m_speedLabel = new QLabel("0 B/s", card);
    m_speedLabel->setStyleSheet("color: #2563eb; font-size: 12px; border: none;");
    m_statusLabel = new QLabel("Queued", card);
    m_statusLabel->setStyleSheet("color: #64748b; font-weight: 600; font-size: 12px; border: none;");

    bottomRow->addWidget(m_sizeLabel);
    bottomRow->addStretch();
    bottomRow->addWidget(m_speedLabel);
    bottomRow->addSpacing(16);
    bottomRow->addWidget(m_statusLabel);

    cardLayout->addLayout(topRow);
    cardLayout->addWidget(m_progressBar);
    cardLayout->addLayout(bottomRow);

    // Timer cập nhật tốc độ tức thời mỗi 500 ms
    m_speedTimer = new QTimer(this);
    m_speedTimer->setInterval(500);
    connect(m_speedTimer, &QTimer::timeout, this, &DownloadItemWidget::onSpeedTimerTick);

    connect(m_cancelBtn, &QPushButton::clicked, this, [this]() {
        m_cancelBtn->setEnabled(false);
        emit cancelRequested(m_taskId);
    });
}

void DownloadItemWidget::setStatus(TransferStatus status, const QString& detailMessage) {
    m_status = status;
    switch (status) {
    case TransferStatus::Queued:
        m_statusLabel->setText(detailMessage.isEmpty() ? "Queued" : detailMessage);
        m_statusLabel->setStyleSheet("color: #64748b; font-weight: 600; font-size: 12px; border: none;");
        m_speedTimer->stop();
        m_speedLabel->setText("0 B/s");
        m_cancelBtn->setEnabled(true);
        break;

    case TransferStatus::Downloading:
        m_statusLabel->setText("Downloading");
        m_statusLabel->setStyleSheet("color: #2563eb; font-weight: 600; font-size: 12px; border: none;");
        m_lastTickBytes = m_receivedBytes;
        m_elapsed.restart();
        if (!m_speedTimer->isActive()) {
            m_speedTimer->start();
        }
        m_cancelBtn->setEnabled(true);
        break;

    case TransferStatus::Completed:
        m_statusLabel->setText(detailMessage.isEmpty() ? "Completed" : detailMessage);
        m_statusLabel->setStyleSheet("color: #16a34a; font-weight: 600; font-size: 12px; border: none;");
        m_speedTimer->stop();
        m_speedLabel->setText("Done");
        m_progressBar->setValue(100);
        m_cancelBtn->setEnabled(false);
        break;

    case TransferStatus::FailedOrCanceled:
        m_statusLabel->setText(detailMessage.isEmpty() ? "Failed/Canceled" : detailMessage);
        m_statusLabel->setStyleSheet("color: #dc2626; font-weight: 600; font-size: 12px; border: none;");
        m_speedTimer->stop();
        m_speedLabel->setText("0 B/s");
        m_cancelBtn->setEnabled(false);
        break;
    }
}

void DownloadItemWidget::updateReceivedBytes(qint64 bytesReceived, qint64 totalBytes) {
    m_receivedBytes = bytesReceived;
    if (totalBytes > 0) {
        m_totalBytes = totalBytes;
    }
    int percent = (m_totalBytes > 0) ? static_cast<int>((m_receivedBytes * 100) / m_totalBytes) : 0;
    m_progressBar->setValue(qBound(0, percent, 100));
    m_sizeLabel->setText(QString("%1 / %2").arg(formatSize(m_receivedBytes), formatSize(m_totalBytes)));
}

void DownloadItemWidget::onSpeedTimerTick() {
    if (m_status != TransferStatus::Downloading) return;
    qint64 ms = m_elapsed.restart();
    if (ms <= 0) return;

    qint64 delta = m_receivedBytes - m_lastTickBytes;
    m_lastTickBytes = m_receivedBytes;

    double bytesPerSec = (delta * 1000.0) / static_cast<double>(ms);
    m_speedLabel->setText(formatSpeed(qMax(0.0, bytesPerSec)));
}

QString DownloadItemWidget::formatSize(qint64 bytes) {
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    double kb = bytes / 1024.0;
    if (kb < 1024.0) return QString::number(kb, 'f', 1) + " KB";
    double mb = kb / 1024.0;
    if (mb < 1024.0) return QString::number(mb, 'f', 2) + " MB";
    return QString::number(mb / 1024.0, 'f', 2) + " GB";
}

QString DownloadItemWidget::formatSpeed(double bytesPerSec) {
    if (bytesPerSec < 1024.0) return QString::number(bytesPerSec, 'f', 0) + " B/s";
    double kb = bytesPerSec / 1024.0;
    if (kb < 1024.0) return QString::number(kb, 'f', 1) + " KB/s";
    return QString::number(kb / 1024.0, 'f', 2) + " MB/s";
}