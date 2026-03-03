#pragma once
#include <QMainWindow>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QThread>
#include <QTimer>
#include <QSerialPortInfo>
#include <QVector>
#include <QSet>
#include "hexparser.h"
#include "iapcore.h"
#include "progressdialog.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onOpenFile();
    void onDownload();
    void onPortScanTimer();
    void onHexKeypress();      // 地址输入过滤

    // 来自 IAPCore 的信号
    void onProgressChanged(int percent);
    void onOperationInfo(const QString &text);
    void onDownloadFinished(bool success, const QString &message);

private:
    void setupUi();
    void applyStyles();
    int processFile(const QString &path);
    void updatePortList(const QStringList &ports);
    QString extractComPort(const QString &text);

    // --- UI 控件 ---
    QWidget     *m_centralWidget;
    QLabel      *m_lblUartPort;
    QComboBox   *m_comboPort;
    QLabel      *m_lblBaud;
    QComboBox   *m_comboBaud;
    QLabel      *m_lblStartAddr;
    QLineEdit   *m_editStartAddr;
    QLabel      *m_lblDataLen;
    QLineEdit   *m_editDataLen;
    QLabel      *m_lblDataCrc;
    QLineEdit   *m_editDataCrc;
    QLineEdit   *m_editFilePath;
    QPushButton *m_btnBrowse;
    QPushButton *m_btnDownload;

    // --- 数据 ---
    quint32             m_crcTable[256];
    QVector<FileBlock>  m_fileBlocks;
    QString             m_fileExt;
    QStringList         m_currentPorts;

    // --- 线程 ---
    QThread     *m_workerThread = nullptr;
    IAPCore     *m_iapCore      = nullptr;
    ProgressDialog *m_progressDlg = nullptr;

    // --- 串口扫描定时器 ---
    QTimer      *m_portTimer;
 };
