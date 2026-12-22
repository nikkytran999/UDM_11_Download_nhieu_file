#include "DropZoneWidget.h"
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QDataStream>
#include <QIODevice>

static const char* MIME_SERVER_FILES = "application/x-udm11-server-files";

DropZoneWidget::DropZoneWidget(QWidget* parent) : QFrame(parent) {
    setAcceptDrops(true);
    setMinimumWidth(420);
    setHighlight(false);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    m_hintLabel = new QLabel("Kéo & thả 1 hoặc nhiều file từ bảng bên trái vào đây để tải", this);
    m_hintLabel->setAlignment(Qt::AlignCenter);
    m_hintLabel->setStyleSheet("color: #64748b; font-style: italic; padding: 8px; border: none;");
    mainLayout->addWidget(m_hintLabel);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setStyleSheet("background: transparent;");

    m_listContainer = new QWidget(m_scrollArea);
    m_listLayout = new QVBoxLayout(m_listContainer);
    m_listLayout->setContentsMargins(0, 0, 0, 0);
    m_listLayout->setSpacing(8);
    m_listLayout->addStretch();

    m_scrollArea->setWidget(m_listContainer);
    mainLayout->addWidget(m_scrollArea, 1);
}

DownloadItemWidget* DropZoneWidget::addDownloadItem(const QString& taskId,
                                                    const QString& fileName,
                                                    qint64 totalBytes) {
    auto* item = new DownloadItemWidget(taskId, fileName, totalBytes, m_listContainer);
    connect(item, &DownloadItemWidget::cancelRequested,
            this, &DropZoneWidget::cancelTaskRequested);

    // Chèn lên trên phần stretch cuối cùng
    m_listLayout->insertWidget(m_listLayout->count() - 1, item);
    m_items.insert(taskId, item);
    m_hintLabel->setVisible(false);
    return item;
}

DownloadItemWidget* DropZoneWidget::itemById(const QString& taskId) const {
    return m_items.value(taskId, nullptr);
}

void DropZoneWidget::clearFinishedItems() {
    for (auto it = m_items.begin(); it != m_items.end(); ) {
        auto st = it.value()->status();
        if (st == TransferStatus::Completed || st == TransferStatus::FailedOrCanceled) {
            it.value()->deleteLater();
            it = m_items.erase(it);
        } else {
            ++it;
        }
    }
    if (m_items.isEmpty()) {
        m_hintLabel->setVisible(true);
    }
}

void DropZoneWidget::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasFormat(MIME_SERVER_FILES)) {
        event->acceptProposedAction();
        setHighlight(true);
    }
}

void DropZoneWidget::dragLeaveEvent(QDragLeaveEvent* event) {
    Q_UNUSED(event);
    setHighlight(false);
}

void DropZoneWidget::dropEvent(QDropEvent* event) {
    setHighlight(false);
    if (!event->mimeData()->hasFormat(MIME_SERVER_FILES)) {
        return;
    }

    QByteArray encoded = event->mimeData()->data(MIME_SERVER_FILES);
    QDataStream stream(&encoded, QIODevice::ReadOnly);
    QStringList fileNames;
    stream >> fileNames;

    if (!fileNames.isEmpty()) {
        emit serverFilesDropped(fileNames);
        event->acceptProposedAction();
    }
}

void DropZoneWidget::setHighlight(bool active) {
    if (active) {
        setStyleSheet(
            "DropZoneWidget { background: #eff6ff; border: 2px dashed #2563eb; border-radius: 8px; }");
    } else {
        setStyleSheet(
            "DropZoneWidget { background: #f8fafc; border: 2px dashed #94a3b8; border-radius: 8px; }");
    }
}