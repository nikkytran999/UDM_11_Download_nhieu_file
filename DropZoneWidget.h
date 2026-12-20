#pragma once

#include <QFrame>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QLabel>
#include <QHash>
#include "DownloadItemWidget.h"

class DropZoneWidget : public QFrame {
    Q_OBJECT
public:
    explicit DropZoneWidget(QWidget* parent = nullptr);

    DownloadItemWidget* addDownloadItem(const QString& taskId,
                                        const QString& fileName,
                                        qint64 totalBytes);
    DownloadItemWidget* itemById(const QString& taskId) const;
    void clearFinishedItems();

signals:
    // Phát ra danh sách tên file khi người dùng kéo thả từ bảng Server vào
    void serverFilesDropped(const QStringList& fileNames);
    void cancelTaskRequested(const QString& taskId);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void setHighlight(bool active);

    QLabel* m_hintLabel = nullptr;
    QScrollArea* m_scrollArea = nullptr;
    QWidget* m_listContainer = nullptr;
    QVBoxLayout* m_listLayout = nullptr;
    QHash<QString, DownloadItemWidget*> m_items;
};