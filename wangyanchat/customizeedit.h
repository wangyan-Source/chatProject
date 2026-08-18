#ifndef CUSTOMIZEEDIT_H
#define CUSTOMIZEEDIT_H
#include <QLineEdit>
#include <QDebug>
#include <QString>
#include "global.h"

class CustomizeEdit : public QLineEdit
{
    Q_OBJECT
public:
    CustomizeEdit(QWidget* parent = nullptr);
    void setMaxLength(int maxlen);

protected:
    void focusOutEvent(QFocusEvent *event)override;

private:
    void limitTextLength(QString text);

    int _max_len;

signals:
    void sig_focus_out();
};

#endif // CUSTOMIZEEDIT_H
