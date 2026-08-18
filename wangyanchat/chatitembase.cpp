#include "chatitembase.h"

ChatItemBase::ChatItemBase(ChatRole role, QWidget *parent)
    : QWidget(parent), _role(role)
{
    _p_name_label = new QLabel();
    _p_name_label->setObjectName("chat_user_name");
    QFont font("Microsoft YaHei");
    font.setPointSize(9);
    _p_name_label->setFont(font);
    _p_name_label->setFixedHeight(20);

    _p_icon_label = new QLabel();
    _p_icon_label->setScaledContents(true);
    _p_icon_label->setFixedSize(42, 42);

     _p_bubble       = new QWidget();

    QGridLayout *pGLayout = new QGridLayout();
    pGLayout->setVerticalSpacing(3);
    pGLayout->setHorizontalSpacing(3);
    pGLayout->setContentsMargins(3, 3, 3, 3);

     QSpacerItem *pSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

    if(_role == ChatRole::Self)
    {
        _p_name_label->setContentsMargins(0,0,8,0);
        _p_name_label->setAlignment(Qt::AlignRight);
        pGLayout->addWidget(_p_name_label, 0,1, 1,1);
        pGLayout->addWidget(_p_icon_label, 0, 2, 2,1, Qt::AlignTop);
        pGLayout->addItem(pSpacer, 1, 0, 1, 1);
        pGLayout->addWidget(_p_bubble, 1,1, 1,1);
        //pGLayout->setColumnStretch(0, 2);
        //pGLayout->setColumnStretch(1, 3);
    }else{
        _p_name_label->setContentsMargins(8,0,0,0);
        _p_name_label->setAlignment(Qt::AlignLeft);
        pGLayout->addWidget(_p_icon_label, 0, 0, 2,1, Qt::AlignTop);
        pGLayout->addWidget(_p_name_label, 0,1, 1,1);
        pGLayout->addWidget(_p_bubble, 1,1, 1,1);
        pGLayout->addItem(pSpacer, 2, 2, 1, 1);
        //pGLayout->setColumnStretch(1, 3);
        //pGLayout->setColumnStretch(2, 2);
    }
    this->setLayout(pGLayout);
}

void ChatItemBase::setUserName(const QString &name)
{
    _p_name_label->setText(name);
}
void ChatItemBase::setUserIcon(const QPixmap &icon)
{
    _p_icon_label->setPixmap(icon);
}

void ChatItemBase::setWidget(QWidget *w)
{
    QGridLayout *pGLayout = (qobject_cast<QGridLayout *>)(this->layout());
    pGLayout->replaceWidget(_p_bubble, w);
    delete _p_bubble;
    _p_bubble = w;
}
