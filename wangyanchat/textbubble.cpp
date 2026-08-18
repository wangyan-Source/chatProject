#include "textbubble.h"
#include <QTextBlock>
#include <QTextDocument>
#include <QFontMetricsF>
#include <QFont>
#include <QTextLayout>
#include <QResizeEvent>
#include <QDebug>

TextBubble::TextBubble(ChatRole role, const QString &text, QWidget *parent)
    : BubbleFrame(role, parent)
{
    m_pTextEdit = new QTextEdit();
    m_pTextEdit->setReadOnly(true);
    m_pTextEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_pTextEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_pTextEdit->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    m_pTextEdit->installEventFilter(this);

    QFont font("Microsoft YaHei");
    font.setPointSize(12);
    m_pTextEdit->setFont(font);

    setWidget(m_pTextEdit);
    initStyleSheet();
    setPlainText(text);
}

void TextBubble::updateBubbleWidth()
{
    if (!parentWidget()) return;

    int parentWidth = parentWidget()->width();
    int maxBubbleWidth = parentWidth * 0.7; // 气泡最大宽度=父容器70%
    int minBubbleWidth = 50;

    // 🔥 精确计算所有边距总和（包含QTextEdit默认的2px视口边距）
    int bubbleLeftMargin = layout()->contentsMargins().left();
    int bubbleRightMargin = layout()->contentsMargins().right();
    int docMargin = m_pTextEdit->document()->documentMargin();
    int viewportMargin = 2; // QTextEdit默认的视口边距，无法修改但可以补偿

    // 文本实际可用宽度 = 气泡最大宽度 - 所有边距
    int maxTextWidth = maxBubbleWidth
                       - bubbleLeftMargin
                       - bubbleRightMargin
                       - docMargin * 2
                       - viewportMargin * 2;

    QTextDocument *doc = m_pTextEdit->document();
    // 先计算文本不换行时的理想宽度
    doc->setTextWidth(-1); // 取消宽度限制
    doc->adjustSize();
    qreal idealTextWidth = doc->idealWidth();

    int finalBubbleWidth;
    if (idealTextWidth <= maxTextWidth) {
        // 短文本：精确适配文本长度
        finalBubbleWidth = (int)(idealTextWidth
                                  + bubbleLeftMargin
                                  + bubbleRightMargin
                                  + docMargin * 2
                                  + viewportMargin * 2);
    } else {
        // 长文本：强制在精确的70%位置换行
        finalBubbleWidth = maxBubbleWidth;
        doc->setTextWidth(maxTextWidth);
    }

    finalBubbleWidth = qBound(minBubbleWidth, finalBubbleWidth, maxBubbleWidth);

    setMinimumWidth(finalBubbleWidth);
    setMaximumWidth(finalBubbleWidth);
}

void TextBubble::setPlainText(const QString &text)
{
    m_pTextEdit->setPlainText(text);
    updateBubbleWidth();
}

void TextBubble::resizeEvent(QResizeEvent *event)
{
    BubbleFrame::resizeEvent(event);
    if (event->oldSize().width() != event->size().width()) {
        updateBubbleWidth();
    }
}

bool TextBubble::eventFilter(QObject *o, QEvent *e)
{
    if (m_pTextEdit == o && e->type() == QEvent::Paint) {
        adjustTextHeight();
    }
    return BubbleFrame::eventFilter(o, e);
}

void TextBubble::adjustTextHeight()
{
    qreal docMargin = m_pTextEdit->document()->documentMargin();
    int viewportMargin = 2;
    QTextDocument *doc = m_pTextEdit->document();

    doc->setTextWidth(m_pTextEdit->width() - docMargin * 2 - viewportMargin * 2);
    doc->adjustSize();

    qreal textHeight = doc->size().height();
    int vMargin = layout()->contentsMargins().top();
    setFixedHeight(textHeight + docMargin * 2 + vMargin * 2);
}

void TextBubble::initStyleSheet()
{
    m_pTextEdit->setStyleSheet("QTextEdit{background:transparent;border:none}");
}
