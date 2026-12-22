#include "MainWindow.h"
#include <QTableWidget>
#include <QStringList>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QHeaderView>
#include <QFileDialog>
#include <QIntValidator>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QMimeData>
#include <QDataStream>
#include <QIODevice>
#include <QUuid>
#include <QSettings>
#include <QSet>
#include <QGroupBox>

static const char* MIME_SERVER_FILES = "application/x-udm11-server-files";

// ================= ServerFileTable =================

ServerFileTable::ServerFileTable(QWidget* parent) : QTableWidget(0, 3, parent) {
    setHorizontalHeaderLabels({"Tên file", "Kích thước", "Thời gian cập nhật"});
    horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    verticalHeader()->setVisible(false);

    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setDragEnabled(true);
    setDragDropMode(QAbstractItemView::DragOnly);
}

QStringList ServerFileTable::mimeTypes() const {
    return { MIME_SERVER_FILES };
}

QMimeData* ServerFileTable::mimeData(const QList<QTableWidgetItem*>& items) const {
    QSet<int> rows;
    for (auto* it : items) {
        if (it) rows.insert(it->row());
    }

    QStringList fileNames;
    for (int r : rows) {
        if (auto* nameItem = item(r, 0)) {
            fileNames << nameItem->text();
        }
    }

    QByteArray encoded;
    QDataStream stream(&encoded, QIODevice::WriteOnly);
    stream << fileNames;

    auto* mime = new QMimeData();
    mime->setData(MIME_SERVER_FILES, encoded);
    return mime;
}

// ================= MainWindow =================

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("UDM_11 - Multi-File Drag & Drop Downloader (Qt 6)");
    resize(1100, 650);
    setupUi();
    loadConfig();
    setConnectedState(false);
}

void MainWindow::setupUi() {
    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(10);

    // 1. Thanh kết nối Server
    auto* connGroup = new QGroupBox("Kết nối Server", central);
    auto* connLayout = new QHBoxLayout(connGroup);

    m_ipEdit = new QLineEdit("127.0.0.1", connGroup);
    m_ipEdit->setPlaceholderText("IP Server");
    m_ipEdit->setFixedWidth(130);

    m_controlPortEdit = new QLineEdit("8080", connGroup);
    m_controlPortEdit->setValidator(new QIntValidator(1, 65535, this));
    m_controlPortEdit->setFixedWidth(70);

    m_dataPortEdit = new QLineEdit("8081", connGroup);
    m_dataPortEdit->setValidator(new QIntValidator(1, 65535, this));
    m_dataPortEdit->setFixedWidth(70);

    m_connectBtn = new QPushButton("Kết nối", connGroup);
    m_refreshBtn = new QPushButton("Refresh", connGroup);
    m_refreshBtn->setEnabled(false);

    m_statusLed = new QLabel(connGroup);
    m_statusLed->setFixedSize(14, 14);
    m_statusText = new QLabel("Disconnected", connGroup);

    connLayout->addWidget(new QLabel("IP:", connGroup));
    connLayout->addWidget(m_ipEdit);
    connLayout->addWidget(new QLabel("Control Port:", connGroup));
    connLayout->addWidget(m_controlPortEdit);
    connLayout->addWidget(new QLabel("Data Port:", connGroup));
    connLayout->addWidget(m_dataPortEdit);
    connLayout->addWidget(m_connectBtn);
    connLayout->addWidget(m_refreshBtn);
    connLayout->addStretch();
    connLayout->addWidget(m_statusLed);
    connLayout->addWidget(m_statusText);

    rootLayout->addWidget(connGroup);

    // 2. Thanh cấu hình thư mục lưu & xử lý trùng tên
    auto* saveGroup = new QGroupBox("Cấu hình tải về", central);
    auto* saveLayout = new QHBoxLayout(saveGroup);

    m_saveDirEdit = new QLineEdit("./downloads", saveGroup);
    m_saveDirEdit->setReadOnly(true);
    m_browseBtn = new QPushButton("Chọn thư mục...", saveGroup);

    m_conflictCombo = new QComboBox(saveGroup);
    m_conflictCombo->addItem("Tự động đổi tên", static_cast<int>(ConflictMode::Rename));
    m_conflictCombo->addItem("Ghi đè", static_cast<int>(ConflictMode::Overwrite));
    m_conflictCombo->addItem("Bỏ qua", static_cast<int>(ConflictMode::Skip));

    saveLayout->addWidget(new QLabel("Thư mục lưu:", saveGroup));
    saveLayout->addWidget(m_saveDirEdit, 1);
    saveLayout->addWidget(m_browseBtn);
    saveLayout->addSpacing(20);
    saveLayout->addWidget(new QLabel("Khi trùng tên:", saveGroup));
    saveLayout->addWidget(m_conflictCombo);

    rootLayout->addWidget(saveGroup);

    // 3. Khu vực chính chia đôi: Trái (Bảng file Server) | Phải (DropZoneWidget)
    auto* splitter = new QSplitter(Qt::Horizontal, central);

    auto* leftBox = new QGroupBox("Danh sách file trên Server (Ctrl/Shift để chọn nhiều)", splitter);
    auto* leftLayout = new QVBoxLayout(leftBox);
    m_fileTable = new ServerFileTable(leftBox);
    leftLayout->addWidget(m_fileTable);

    auto* rightBox = new QGroupBox("Khu vực Download (Drop Zone)", splitter);
    auto* rightLayout = new QVBoxLayout(rightBox);
    m_dropZone = new DropZoneWidget(rightBox);
    rightLayout->addWidget(m_dropZone);

    splitter->addWidget(leftBox);
    splitter->addWidget(rightBox);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    rootLayout->addWidget(splitter, 1);

    // Kết nối signals/slots nội bộ
    connect(m_connectBtn, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(m_refreshBtn, &QPushButton::clicked, this, &MainWindow::refreshListRequested);
    connect(m_browseBtn, &QPushButton::clicked, this, &MainWindow::onChooseDirClicked);
    connect(m_dropZone, &DropZoneWidget::serverFilesDropped, this, &MainWindow::onFilesDropped);
    connect(m_dropZone, &DropZoneWidget::cancelTaskRequested, this, &MainWindow::cancelDownloadRequested);
}

void MainWindow::loadConfig() {
    QSettings cfg("client_config.ini", QSettings::IniFormat);
    m_ipEdit->setText(cfg.value("SERVER_IP", "127.0.0.1").toString());
    m_controlPortEdit->setText(cfg.value("CONTROL_PORT", "8080").toString());
    m_dataPortEdit->setText(cfg.value("DATA_PORT", "8081").toString());
    m_saveDirEdit->setText(cfg.value("SAVE_DIR", "./downloads").toString());
}

void MainWindow::setConnectedState(bool connected) {
    m_isConnected = connected;
    if (connected) {
        m_statusLed->setStyleSheet("background: #22c55e; border-radius: 7px;");
        m_statusText->setText("Connected");
        m_connectBtn->setText("Ngắt kết nối");
        m_refreshBtn->setEnabled(true);
        m_ipEdit->setEnabled(false);
        m_controlPortEdit->setEnabled(false);
        m_dataPortEdit->setEnabled(false);
    } else {
        m_statusLed->setStyleSheet("background: #ef4444; border-radius: 7px;");
        m_statusText->setText("Disconnected");
        m_connectBtn->setText("Kết nối");
        m_refreshBtn->setEnabled(false);
        m_ipEdit->setEnabled(true);
        m_controlPortEdit->setEnabled(true);
        m_dataPortEdit->setEnabled(true);
    }
}

void MainWindow::setServerFileList(const QVector<ServerFileInfo>& files) {
    m_fileTable->setRowCount(0);
    m_serverFiles.clear();

    for (int i = 0; i < files.size(); ++i) {
        const auto& f = files[i];
        m_serverFiles.insert(f.name, f);

        m_fileTable->insertRow(i);
        m_fileTable->setItem(i, 0, new QTableWidgetItem(f.name));
        m_fileTable->setItem(i, 1, new QTableWidgetItem(formatSize(f.size)));
        m_fileTable->setItem(i, 2, new QTableWidgetItem(f.lastModified));
    }
}

void MainWindow::onConnectClicked() {
    if (m_isConnected) {
        emit disconnectRequested();
    } else {
        const QString ip = m_ipEdit->text().trimmed();
        const int ctrlPort = m_controlPortEdit->text().toInt();
        const int dataPort = m_dataPortEdit->text().toInt();
        if (ip.isEmpty() || ctrlPort <= 0 || dataPort <= 0) {
            QMessageBox::warning(this, "Lỗi cấu hình", "Vui lòng nhập đúng IP và Port hợp lệ.");
            return;
        }
        emit connectRequested(ip, ctrlPort, dataPort);
    }
}

void MainWindow::onChooseDirClicked() {
    QString dir = QFileDialog::getExistingDirectory(this, "Chọn thư mục lưu file", currentSaveDir());
    if (!dir.isEmpty()) {
        m_saveDirEdit->setText(dir);
    }
}

ConflictMode MainWindow::currentConflictMode() const {
    return static_cast<ConflictMode>(m_conflictCombo->currentData().toInt());
}

QString MainWindow::resolveSavePath(const QString& saveDir,
                                    const QString& fileName,
                                    ConflictMode mode) {
    QDir dir(saveDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QString fullPath = dir.filePath(fileName);
    if (!QFileInfo::exists(fullPath)) {
        return fullPath;
    }

    if (mode == ConflictMode::Skip) {
        return QString(); // Trả về rỗng để báo bỏ qua
    }

    if (mode == ConflictMode::Overwrite) {
        return fullPath;
    }

    // ConflictMode::Rename: thêm hậu tố (1), (2), ...
    QFileInfo info(fileName);
    const QString baseName = info.completeBaseName();
    const QString suffix = info.suffix();

    int counter = 1;
    QString newPath;
    do {
        QString newName = suffix.isEmpty()
            ? QString("%1 (%2)").arg(baseName).arg(counter)
            : QString("%1 (%2).%3").arg(baseName).arg(counter).arg(suffix);
        newPath = dir.filePath(newName);
        ++counter;
    } while (QFileInfo::exists(newPath));

    return newPath;
}

void MainWindow::onFilesDropped(const QStringList& fileNames) {
    const QString saveDir = currentSaveDir();
    const ConflictMode mode = currentConflictMode();

    for (const QString& name : fileNames) {
        const ServerFileInfo info = m_serverFiles.value(name, ServerFileInfo{name, 0, ""});
        const QString taskId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        const QString targetPath = resolveSavePath(saveDir, name, mode);

        auto* widget = m_dropZone->addDownloadItem(taskId, name, info.size);

        if (targetPath.isEmpty()) {
            // Chế độ Bỏ qua (Skip)
            widget->setStatus(TransferStatus::Completed, "Skipped (đã tồn tại)");
            continue;
        }

        widget->setStatus(TransferStatus::Queued);
        emit downloadRequested(taskId, name, targetPath, mode);
    }
}

void MainWindow::onWorkerProgress(const QString& taskId, qint64 received, qint64 total) {
    if (auto* item = m_dropZone->itemById(taskId)) {
        item->updateReceivedBytes(received, total);
    }
}

void MainWindow::onWorkerStatusChanged(const QString& taskId, TransferStatus status, const QString& message) {
    if (auto* item = m_dropZone->itemById(taskId)) {
        item->setStatus(status, message);
    }
}

QString MainWindow::formatSize(qint64 bytes) {
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    double kb = bytes / 1024.0;
    if (kb < 1024.0) return QString::number(kb, 'f', 1) + " KB";
    double mb = kb / 1024.0;
    if (mb < 1024.0) return QString::number(mb, 'f', 2) + " MB";
    return QString::number(mb / 1024.0, 'f', 2) + " GB";
}