#include "customizeedit.h"

CustomizeEdit::CustomizeEdit(QWidget *parent):QLineEdit(parent),_max_len(0)
{
    connect(this,&QLineEdit::textChanged,this,&CustomizeEdit::limitTextLength);

}

void CustomizeEdit::setMaxLength(int maxlen)
{
    _max_len = maxlen;
}


void CustomizeEdit::limitTextLength(QString text)
{
    if(_max_len <= 0){
        return;
    }
    QByteArray byteArray = text.toUtf8();
    if (byteArray.size() > _max_len) {
        byteArray = byteArray.left(_max_len);
        this->setText(QString::fromUtf8(byteArray));
    }
}


void CustomizeEdit::focusOutEvent(QFocusEvent *event)
{
    QLineEdit::focusOutEvent(event);
    emit sig_focus_out();
}


