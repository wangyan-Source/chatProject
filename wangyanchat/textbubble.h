#ifndef TEXTBUBBLE_H
#define TEXTBUBBLE_H

#include "bubbleframe.h"
#include <QTextEdit>

class TextBubble : public BubbleFrame
{
    Q_OBJECT // 必须有这个宏，否则MOC不会处理

public:
    explicit TextBubble(ChatRole role, const QString &text, QWidget *parent = nullptr);
    void setPlainText(const QString &text);

protected:
    void resizeEvent(QResizeEvent *event) override; // 必须加override
    bool eventFilter(QObject *o, QEvent *e) override; // 必须加override

private:
    QTextEdit *m_pTextEdit;
    void updateBubbleWidth();
    void adjustTextHeight();
    void initStyleSheet();
};

#endif // TEXTBUBBLE_H
