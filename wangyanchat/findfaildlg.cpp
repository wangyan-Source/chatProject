#include "findfaildlg.h"
#include "ui_findfaildlg.h"

FindFailDlg::FindFailDlg(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::FindFailDlg)
{
    ui->setupUi(this);
    // 隐藏对话框标题栏
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
    this->setModal(true);
    ui->close_btn->SetState("normal","hover","press");
    connect(ui->close_btn, &QPushButton::clicked, [this](){
        this->hide();
        this->deleteLater();
    });
}

FindFailDlg::~FindFailDlg()
{
    delete ui;
}
