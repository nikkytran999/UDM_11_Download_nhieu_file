#pragma once

#include <QMainWindow>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QTableWidget>
#include <QHash>
#include "DropZoneWidget.h"

enum class ConflictMode {
    Rename,     // Mặc định: report (1).pdf
    Overwrite,  // Ghi đè
    Skip        // Bỏ qua
};

struct ServerFileInfo {
    QString name;
    qint64 size = 0;
    QString lastModified;
};

// Bảng danh sách file hỗ trợ kéo nhiều dòng sang DropZoneWidget
class ServerFileTable : public QTableWidget {
    Q_OBJECT
public:
    explicit ServerFileTable(QWidget* parent = nullptr);

protected:
    QMimeData* mimeData(const QList<QTableWidgetItem*>& items) const override;
    QStringList mimeTypes() const override;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    // Hàm tiện ích xử lý trùng tên file (TC-03)
    static QString resolveSavePath(const QString& saveDir,
                                   const QString& fileName,
                                   ConflictMode mode);

    ConflictMode currentConflictMode() const;
    QString currentSaveDir() const { return m_saveDirEdit->text().trimmed(); }

public slots:
    void setConnectedState(bool connected);
    void setServerFileList(const QVector<ServerFileInfo>& files);
    void onWorkerProgress(const QString& taskId, qint64 received, qint64 total);
    void onWorkerStatusChanged(const QString& taskId, TransferStatus status, const QString& message = QString());

signals:
    void connectRequested(const QString& ip, int controlPort, int dataPort);
    void disconnectRequested();
    void refreshListRequested();
    void downloadRequested(const QString& taskId,
                           const QString& serverFileName,
                           const QString& finalSavePath,
                           ConflictMode mode);
    void cancelDownloadRequested(const QString& taskId);

private slots:
    void onConnectClicked();
    void onChooseDirClicked();
    void onFilesDropped(const QStringList& fileNames);

private:
    void setupUi();
    void loadConfig();
    static QString formatSize(qint64 bytes);

    bool m_isConnected = false;

    // Thanh kết nối
    QLineEdit* m_ipEdit = nullptr;
    QLineEdit* m_controlPortEdit = nullptr;
    QLineEdit* m_dataPortEdit = nullptr;
    QPushButton* m_connectBtn = nullptr;
    QPushButton* m_refreshBtn = nullptr;
    QLabel* m_statusLed = nullptr;
    QLabel* m_statusText = nullptr;

    // Cấu hình lưu & trùng tên
    QLineEdit* m_saveDirEdit = nullptr;
    QPushButton* m_browseBtn = nullptr;
    QComboBox* m_conflictCombo = nullptr;

    // 2 khu vực chính
    ServerFileTable* m_fileTable = nullptr;
    DropZoneWidget* m_dropZone = nullptr;

    QHash<QString, ServerFileInfo> m_serverFiles;
};