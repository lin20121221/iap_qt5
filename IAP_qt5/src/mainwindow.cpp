#include "mainwindow.h"
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QSerialPortInfo>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QFileInfo>
#include <QTimer>
#include <QDebug>

// ─────────────────────────────────────────────────────────────────────────────
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    HexParser::buildCrcTable(m_crcTable);

    setWindowTitle("IAP_Programmer_V1.7");
    // setFixedSize(450, 200);
    setMinimumSize(450, 200);  // 设置最小大小，允许拉伸
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAcceptDrops(true);

    setupUi();
    applyStyles();

    // 串口扫描定时器（1 秒）
    m_portTimer = new QTimer(this);
    connect(m_portTimer, &QTimer::timeout, this, &MainWindow::onPortScanTimer);
    m_portTimer->start(1000);
    onPortScanTimer(); // 立刻扫描一次
}

MainWindow::~MainWindow()
{
    m_portTimer->stop();
    if (m_workerThread) {
        m_workerThread->quit();
        m_workerThread->wait(2000);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  UI 构建
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::setupUi()
{
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    m_centralWidget->setObjectName("centralWidget");

    // 主布局：垂直布局
    QVBoxLayout *mainLayout = new QVBoxLayout(m_centralWidget);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(15, 15, 15, 15);

    // ===== 第一行：UART Port 和 Baud Rate =====
    QHBoxLayout *row1Layout = new QHBoxLayout();
    row1Layout->setSpacing(10);

    m_lblUartPort = new QLabel("UART Port", m_centralWidget);
    m_lblUartPort->setObjectName("label");
    m_lblUartPort->setFixedWidth(60);
    m_lblUartPort->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    m_lblUartPort->setAlignment(Qt::AlignVCenter);

    m_comboPort = new QComboBox(m_centralWidget);
    m_comboPort->setObjectName("combo");
    m_comboPort->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_lblBaud = new QLabel("Baud Rate", m_centralWidget);
    m_lblBaud->setObjectName("label");
    m_lblBaud->setFixedWidth(55);
    m_lblBaud->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    m_lblBaud->setAlignment(Qt::AlignVCenter);

    m_comboBaud = new QComboBox(m_centralWidget);
    m_comboBaud->setObjectName("combo");
    m_comboBaud->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QStringList bauds = {"110","300","600","1200","2400","4800","9600",
                         "14400","19200","38400","57600","115200","128000",
                         "230400","256000","460800","921600","1228800","1382400"};
    m_comboBaud->addItems(bauds);
    m_comboBaud->setCurrentText("115200");

    row1Layout->addWidget(m_lblUartPort);
    row1Layout->addWidget(m_comboPort, 1);
    row1Layout->addWidget(m_lblBaud);
    row1Layout->addWidget(m_comboBaud, 1);

    mainLayout->addLayout(row1Layout, 1);

    // ===== 第二行：Data Start Address 和 Download 按钮 =====
    QHBoxLayout *row2Layout = new QHBoxLayout();
    row2Layout->setSpacing(10);

    // 标签设置垂直居中和固定宽度
    m_lblStartAddr = new QLabel("Data Start Address (HEX)", m_centralWidget);
    m_lblStartAddr->setObjectName("label");
    m_lblStartAddr->setFixedWidth(140);
    m_lblStartAddr->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_lblStartAddr->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);

    m_editStartAddr = new QLineEdit(m_centralWidget);
    m_editStartAddr->setObjectName("entry");
    m_editStartAddr->setText("08010000");
    m_editStartAddr->setAlignment(Qt::AlignCenter);
    m_editStartAddr->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_editStartAddr->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[0-9A-Fa-f]{1,8}"), this));

    m_btnDownload = new QPushButton("Download", m_centralWidget);
    m_btnDownload->setObjectName("btnDownload");
    m_btnDownload->setFixedSize(119, 56);
    m_btnDownload->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(m_btnDownload, &QPushButton::clicked, this, &MainWindow::onDownload);

    row2Layout->addWidget(m_lblStartAddr);
    row2Layout->addWidget(m_editStartAddr, 1);
    row2Layout->addWidget(m_btnDownload);

    mainLayout->addLayout(row2Layout, 1);

    // ===== 第三行：Data Length 和 Data CRC =====
    QHBoxLayout *row3Layout = new QHBoxLayout();
    row3Layout->setSpacing(10);

    m_lblDataLen = new QLabel("Data Length", m_centralWidget);
    m_lblDataLen->setObjectName("label");
    m_lblDataLen->setFixedWidth(65);
    m_lblDataLen->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_lblDataLen->setAlignment(Qt::AlignVCenter);

    m_editDataLen = new QLineEdit(m_centralWidget);
    m_editDataLen->setObjectName("entry");
    m_editDataLen->setText("0 Bytes");
    m_editDataLen->setAlignment(Qt::AlignCenter);
    m_editDataLen->setReadOnly(true);
    m_editDataLen->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_lblDataCrc = new QLabel("Data CRC", m_centralWidget);
    m_lblDataCrc->setObjectName("label");
    m_lblDataCrc->setFixedWidth(60);
    m_lblDataCrc->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_lblDataCrc->setAlignment(Qt::AlignVCenter);

    m_editDataCrc = new QLineEdit(m_centralWidget);
    m_editDataCrc->setObjectName("entry");
    m_editDataCrc->setText("0x00000000");
    m_editDataCrc->setAlignment(Qt::AlignCenter);
    m_editDataCrc->setReadOnly(true);
    m_editDataCrc->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    row3Layout->addWidget(m_lblDataLen);
    row3Layout->addWidget(m_editDataLen, 2);
    row3Layout->addWidget(m_lblDataCrc);
    row3Layout->addWidget(m_editDataCrc, 1);

    mainLayout->addLayout(row3Layout, 1);

    // ===== 第四行：文件路径和浏览按钮 =====
    QHBoxLayout *row4Layout = new QHBoxLayout();
    row4Layout->setSpacing(5);

    m_editFilePath = new QLineEdit(m_centralWidget);
    m_editFilePath->setObjectName("entry");
    m_editFilePath->setPlaceholderText("Drag and drop file here or click '...' to browse");
    m_editFilePath->setReadOnly(true);
    m_editFilePath->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_btnBrowse = new QPushButton("...", m_centralWidget);
    m_btnBrowse->setObjectName("btnBrowse");
    m_btnBrowse->setFixedSize(28, 20);
    m_btnBrowse->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(m_btnBrowse, &QPushButton::clicked, this, &MainWindow::onOpenFile);

    row4Layout->addWidget(m_editFilePath, 1);
    row4Layout->addWidget(m_btnBrowse);

    mainLayout->addLayout(row4Layout, 1);
}

void MainWindow::applyStyles()
{
    m_centralWidget->setStyleSheet(
        "QWidget#centralWidget {"
        "  background-color: #778899;"
        "}"
        "QLabel#label {"
        "  color: #000000;"
        "  font-family: Verdana;"
        "  font-size: 10px;"
        "  background: transparent;"
        "}"
        "QComboBox#combo {"
        "  background-color: #F0F0F0;"
        "  color: #000000;"
        "  font-family: Verdana;"
        "  font-size: 10px;"
        "  border: 1px solid #CCCCCC;"
        "  border-radius: 3px;"
        "  padding: 1px 4px;"
        "  min-height: 20px;"    // 最小高度
        "  max-height: 100px;"    // 允许拉伸的最大高度
        "}"
        "QComboBox#combo::drop-down { border: none; }"
        "QComboBox#combo QAbstractItemView {"
        "  background-color: #F0F0F0;"
        "  color: #000000;"
        "  selection-background-color: #D0D0D0;"
        "}"
        "QLineEdit#entry {"
        "  background-color: #F0F0F0;"
        "  color: #000000;"
        "  font-family: Verdana;"
        "  font-size: 10px;"
        "  border: 1px solid #CCCCCC;"
        "  border-radius: 4px;"
        "  padding: 1px 4px;"
        "  min-height: 20px;"    // 最小高度
         "  max-height: 48px;"    // 允许拉伸的最大高度
        "}"
        "QPushButton#btnDownload {"
        "  background-color: #BBC4CC;"
        "  color: #004040;"
        "  font-family: Verdana;"
        "  font-size: 14px;"
        "  font-weight: bold;"
        "  border: 1px solid #CCCCCC;"
        "  border-radius: 5px;"
        "  min-width: 119px;"
        "  min-height: 56px;"
        "  max-width: 119px;"
        "  max-height: 56px;"
        "}"
        "QPushButton#btnDownload:hover  { background-color: #E0F0FF; }"
        "QPushButton#btnDownload:pressed { background-color: #D0D0D0; }"
        "QPushButton#btnBrowse {"
        "  background-color: #BBC4CC;"
        "  color: #000000;"
        "  font-family: Verdana;"
        "  font-size: 10px;"
        "  border: 1px solid #CCCCCC;"
        "  border-radius: 4px;"
        "  min-width: 28px;"
        "  min-height: 20px;"
        "  max-width: 28px;"
        "  max-height: 20px;"
        "}"
        "QPushButton#btnBrowse:hover  { background-color: #E0F0FF; }"
        "QPushButton#btnBrowse:pressed { background-color: #D0D0D0; }"
    );

    QFont defaultFont;
    m_editFilePath->setFont(defaultFont);
}

// ─────────────────────────────────────────────────────────────────────────────
//  拖放
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    if (urls.isEmpty()) return;
    QString path = urls.first().toLocalFile();
    if (!path.isEmpty() && QFileInfo(path).isFile()) {
        m_editFilePath->setText(path);
        if(processFile(path))
            m_editFilePath->setText("");
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  文件操作
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onOpenFile()
{
    QString path = QFileDialog::getOpenFileName(
        this, "Open File", QString(),
        "Supported Files (*.bin *.hex);;BIN Files (*.bin);;HEX Files (*.hex);;All Files (*.*)"
    );
    if (!path.isEmpty()) {
        m_editFilePath->setText(path);
        processFile(path);
    }
}

int MainWindow::processFile(const QString &path)
{
    QFileInfo fi(path);
    m_fileExt = "." + fi.suffix().toUpper(); // ".BIN" or ".HEX"

    if (m_fileExt != ".BIN" && m_fileExt != ".HEX") {
        QMessageBox::critical(this, "Error", "The download file format error");
        return -1;
    }

    m_fileBlocks.clear();
    quint32 totalBytes = 0, crc = 0, minAddr = 0xFFFFFFFF;
    QString errMsg;

    bool ok = false;
    if (m_fileExt == ".HEX") {
        ok = HexParser::parseHex(path, m_fileBlocks, totalBytes, crc, minAddr, m_crcTable, errMsg);
        if (ok && !m_fileBlocks.isEmpty() && minAddr != 0xFFFFFFFF) {
            m_editStartAddr->setText(QString("%1").arg(minAddr, 8, 16, QChar('0')).toUpper());
        }
    } else {
        ok = HexParser::parseBin(path, m_fileBlocks, totalBytes, crc, m_crcTable, errMsg);
    }

    if (!ok) {
        QMessageBox::critical(this, "Error", QString("Failed to process file: %1").arg(errMsg));
        return -1;
    }

    m_editDataLen->setText(QString("%1 Bytes").arg(totalBytes));
    m_editDataCrc->setText(QString("0x%1").arg(crc, 8, 16, QChar('0')).toUpper());

    qDebug() << "Loaded" << m_fileBlocks.size() << "blocks,"
             << totalBytes << "bytes, CRC:" << QString("0x%1").arg(crc, 8, 16, QChar('0'));
    return 0;
}

// ─────────────────────────────────────────────────────────────────────────────
//  串口扫描
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onPortScanTimer()
{
    QStringList ports;
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        if (!info.description().isEmpty())
            ports << QString("%1 (%2)").arg(info.description()).arg(info.portName());
        else
            ports << info.portName();
    }

    // 若列表没有变化，不刷新（避免下拉框闪烁）
    if (QSet<QString>::fromList(ports) ==
        QSet<QString>::fromList(m_currentPorts))
        return;

    m_currentPorts = ports;
    QString current = m_comboPort->currentText();
    m_comboPort->clear();
    m_comboPort->addItems(ports);

    // 尝试保留上次选择
    int idx = m_comboPort->findText(current);
    if (idx >= 0)
        m_comboPort->setCurrentIndex(idx);
    else if (!ports.isEmpty())
        m_comboPort->setCurrentIndex(0);
}

// ─────────────────────────────────────────────────────────────────────────────
//  下载
// ─────────────────────────────────────────────────────────────────────────────
QString MainWindow::extractComPort(const QString &text)
{
    // Windows: COM1 ~ COM256
    QRegularExpression rxWin("(COM\\d+)", QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch m = rxWin.match(text);
    if (m.hasMatch()) return m.captured(1);

    // macOS: /dev/cu.xxx  或  /dev/tty.xxx
    QRegularExpression rxMac("(/dev/(?:cu|tty)\\.\\S+)");
    m = rxMac.match(text);
    if (m.hasMatch()) return m.captured(1);

    // Linux: /dev/ttyUSB0  /dev/ttyACM0  /dev/ttyS0
    QRegularExpression rxLinux("(/dev/tty\\S+)");
    m = rxLinux.match(text);
    if (m.hasMatch()) return m.captured(1);

    return text; // 直接用原始文本（fallback）
}

void MainWindow::onDownload()
{
    if (m_editFilePath->text().isEmpty()) {
        QMessageBox::critical(this, "Error", "Can't open the download file");
        return;
    }
    if (m_fileBlocks.isEmpty()) {
        QMessageBox::critical(this, "Error", "Please select a valid file first");
        return;
    }

    QString portText = m_comboPort->currentText();
    QString portName = extractComPort(portText);
    if (portName.isEmpty()) {
        QMessageBox::critical(this, "Error", "Invalid COM port selected");
        return;
    }

    int baudRate = m_comboBaud->currentText().toInt();
    bool ok;
    quint32 baseAddr = m_editStartAddr->text().toUInt(&ok, 16);
    if (!ok) baseAddr = 0x08010000;

    // 禁用下载按钮，防止重复点击
    m_btnDownload->setEnabled(false);

    // 显示进度对话框
    m_progressDlg = new ProgressDialog(this);
    m_progressDlg->show();

    // 启动工作线程
    m_workerThread = new QThread(this);
    m_iapCore      = new IAPCore();
    m_iapCore->setParams(portName, baudRate, m_fileBlocks, m_fileExt, baseAddr);
    m_iapCore->moveToThread(m_workerThread);

    connect(m_workerThread, &QThread::started,    m_iapCore, &IAPCore::startDownload);
    connect(m_iapCore, &IAPCore::progressChanged, this, &MainWindow::onProgressChanged);
    connect(m_iapCore, &IAPCore::operationInfo,   this, &MainWindow::onOperationInfo);
    connect(m_iapCore, &IAPCore::downloadFinished,this, &MainWindow::onDownloadFinished);

    m_workerThread->start();
}

void MainWindow::onProgressChanged(int percent)
{
    if (m_progressDlg)
        m_progressDlg->setProgress(percent);
}

void MainWindow::onOperationInfo(const QString &text)
{
    if (m_progressDlg)
        m_progressDlg->setOperationInfo(text);
}

void MainWindow::onDownloadFinished(bool success, const QString &message)
{
    // 关闭进度对话框
    if (m_progressDlg) {
        m_progressDlg->close();
        m_progressDlg->deleteLater();
        m_progressDlg = nullptr;
    }

    // 清理线程
    m_workerThread->quit();
    m_workerThread->wait();
    m_iapCore->deleteLater();
    m_workerThread->deleteLater();
    m_iapCore      = nullptr;
    m_workerThread = nullptr;

    m_btnDownload->setEnabled(true);

    if (success)
        QMessageBox::information(this, "Success", message);
    else
        QMessageBox::critical(this, "Error", message);
}

void MainWindow::onHexKeypress()
{
    // 由 QRegExpValidator 已处理，此槽保留供扩展使用
}
