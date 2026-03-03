#pragma once
#include <QDialog>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>

class ProgressDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ProgressDialog(QWidget *parent = nullptr);

public slots:
    void setOperationInfo(const QString &text);
    void setProgress(int percent);          // 0..100

private:
    QLabel       *m_labelOperation;
    QProgressBar *m_progressBar;
    QLabel       *m_labelPercent;

    void closeEvent(QCloseEvent *) override {} // 禁止手动关闭
};
