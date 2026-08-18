#include "chatview.h"
#include <QScrollBar>
#include <QEvent>
#include <QStyleOption>
#include <QPainter>

ChatView::ChatView(QWidget *parent)  : QWidget(parent)
    , _is_appended(false)
{
    QVBoxLayout *pMainLayout = new QVBoxLayout();
    this->setLayout(pMainLayout);
    pMainLayout->setContentsMargins(0, 0, 0, 0);
    _p_scroll_area = new QScrollArea();
    _p_scroll_area->setObjectName("chat_area");
    pMainLayout->addWidget(_p_scroll_area);
    QWidget *w = new QWidget(this);
    w->setObjectName("chat_bg");
    w->setAutoFillBackground(true);

    QVBoxLayout *pVLayout_1 = new QVBoxLayout();
    pVLayout_1->addWidget(new QWidget(), 100000);
    w->setLayout(pVLayout_1);
    _p_scroll_area->setWidget(w);
    _p_scroll_area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QScrollBar *pVScrollBar = _p_scroll_area->verticalScrollBar();
    connect(pVScrollBar, &QScrollBar::rangeChanged,this, &ChatView::onVScrollBarMoved);

    //把垂直ScrollBar放到上边 而不是原来的并排
    QHBoxLayout *pHLayout_2 = new QHBoxLayout();
    pHLayout_2->addWidget(pVScrollBar, 0, Qt::AlignRight);
    pHLayout_2->setContentsMargins(0, 0, 0, 0);
    _p_scroll_area->setLayout(pHLayout_2);
    pVScrollBar->setHidden(true);
    _p_scroll_area->setWidgetResizable(true);
    _p_scroll_area->installEventFilter(this);
    initStyleSheet();
}

void ChatView::appendChatItem(QWidget *item)
{
    QVBoxLayout *vl = qobject_cast<QVBoxLayout *>(_p_scroll_area->widget()->layout());
    vl->insertWidget(vl->count()-1, item);
    _is_appended = true;
}

void ChatView::clearItems()
{
    QVBoxLayout *vl = qobject_cast<QVBoxLayout *>(_p_scroll_area->widget()->layout());
    if(!vl){
        return;
    }
    //最后一个子项是弹簧(stretch)，保留；其余全部移除
    while (vl->count() > 1) {
        QLayoutItem *item = vl->takeAt(0);
        if(item){
            if(item->widget()){
                item->widget()->deleteLater();
            }
            delete item;
        }
    }
}

bool ChatView::eventFilter(QObject *o, QEvent *e)
{
    if(e->type() == QEvent::Enter && o == _p_scroll_area)
    {
        _p_scroll_area->verticalScrollBar()->setHidden(_p_scroll_area->verticalScrollBar()->maximum() == 0);
    }
    else if(e->type() == QEvent::Leave && o == _p_scroll_area)
    {
        _p_scroll_area->verticalScrollBar()->setHidden(true);
    }
    return QWidget::eventFilter(o, e);
}

void ChatView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

void ChatView::onVScrollBarMoved(int min, int max)
{
    if(_is_appended) //添加item可能调用多次
    {
        QScrollBar *pVScrollBar = _p_scroll_area->verticalScrollBar();
        pVScrollBar->setSliderPosition(pVScrollBar->maximum());
        //500毫秒内可能调用多次
        QTimer::singleShot(500, [this]()
                           {
                               _is_appended = false;
                           });
    }
}

void ChatView::initStyleSheet()
{

}
