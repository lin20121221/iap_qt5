#include "progressdialog.h"
#include <QVBoxLayout>

ProgressDialog::ProgressDialog(QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::WindowTitleHint | Qt::CustomizeWindowHint)
{
    setWindowTitle("下载进度");
    setFixedSize(350, 120);
    setModal(true);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(8);

    m_labelOperation = new QLabel("正在传输数据...", this);
    m_labelOperation->setAlignment(Qt::AlignCenter);
    QFont f = m_labelOperation->font();
    f.setFamily("Verdana");
    f.setPointSize(11);
    m_labelOperation->setFont(f);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(false);
    m_progressBar->setFixedHeight(18);
    m_progressBar->setStyleSheet(
        "QProgressBar { border: 1px solid #AAAAAA; border-radius: 4px; background: #F0F0F0; }"
        "QProgressBar::chunk { background: #2E8B57; border-radius: 3px; }"
    );

    m_labelPercent = new QLabel("0%", this);
    m_labelPercent->setAlignment(Qt::AlignCenter);
    QFont f2 = m_labelPercent->font();
    f2.setFamily("Verdana");
    f2.setPointSize(10);
    m_labelPercent->setFont(f2);

    layout->addWidget(m_labelOperation);
    layout->addWidget(m_progressBar);
    layout->addWidget(m_labelPercent);
}

void ProgressDialog::setOperationInfo(const QString &text)
{
    m_labelOperation->setText(text);
}

void ProgressDialog::setProgress(int percent)
{
    if (percent < 0)   percent = 0;
    if (percent > 100) percent = 100;
    m_progressBar->setValue(percent);
    m_labelPercent->setText(QString("%1%").arg(percent));
}
