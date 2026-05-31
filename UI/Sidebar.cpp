#include "Sidebar.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPen>
#include <QPainter>

// ========== SidebarItem 实现 ==========
SidebarItem::SidebarItem(QPixmap icon, const QString text, const QString tip, 
                const QString id, QWidget *parent)
    : QPushButton(parent), 
      id(id), 
      icon(icon), 
      text(text), 
      tip(tip) {
    
    setToolTip(this->tip);
    setCheckable(true);
    
    refresh();
}

SidebarItem::~SidebarItem() {
}

bool SidebarItem::isExpanded() const {
    return expanded;
}
QString SidebarItem::getId() const {
    return id;
}

void SidebarItem::expand() {
    expanded = true;
    refresh();
}

void SidebarItem::collapse() {
    expanded = false;
    refresh();
}

void SidebarItem::setExpanded(bool expand) {
    if (this->expanded == expand) return;
    this->expanded = expand;
    if(expand) this->expand();
    else collapse();
}

void SidebarItem::paintEvent(QPaintEvent *event) {
    QPushButton::paintEvent(event);
    QPainter painter(this);
    QPen pen(indLineColor, 3, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(pen);
    painter.drawLine(width() - 2, 10, width() - 2, height() - 10);
}

void SidebarItem::refresh() {
    QLayout *oldLayout = layout();
    if (oldLayout) {
        delete oldLayout;
    }
    
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    layout->setSpacing(5);
    
    QLabel *iconLabel = new QLabel(this);
    iconLabel->setPixmap(icon.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    iconLabel->setFixedSize(32, 32);
    iconLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(iconLabel, 0, Qt::AlignCenter);
    
    if(expanded) {
        QLabel *textLabel = new QLabel(this);
        textLabel->setText(text);
        textLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(textLabel);
    }
    
    layout->addStretch();
    setFixedSize(expanded ? 100 : 50, expanded ? 80 : 50);
}

// ========== Sidebar 实现 ==========
Sidebar::Sidebar(QWidget *parent) : QWidget(parent) {
    scrollArea = new QScrollArea(this);
    containerWidget = new QWidget();
    containerLayout = new QHBoxLayout(containerWidget);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(5);
    
    scrollArea->setWidget(containerWidget);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(scrollArea);
    
    setFixedWidth(60);
}

Sidebar::~Sidebar() {
    for (auto item : items) {
        delete item;
    }
}

void Sidebar::addItem(SidebarItem *item) {
    items.push_back(item);
    containerLayout->addWidget(item);
    
    if(expanded)
        item->expand();
    else
        item->collapse();
    
    connect(this, &Sidebar::expandItems, item, &SidebarItem::expand);
    connect(this, &Sidebar::collapseItems, item, &SidebarItem::collapse);

    setFixedWidth(expanded ? 110 : 60);
}

void Sidebar::removeItem(const std::string &id) {
    for(auto it = items.begin(); it != items.end(); ++it) {
        if((*it)->getId() == id) {
            containerLayout->removeWidget(*it);
            delete *it;
            items.erase(it);
            break;
        }
    }
}

void Sidebar::refresh() {
    for(SidebarItem *item : items) {
        if(expanded)
            item->expand();
        else
            item->collapse();
    }
    setFixedWidth(expanded ? 110 : 60);
}

void Sidebar::expand() {
    expanded = true;
    refresh();
    emit expandItems();
}

void Sidebar::collapse() {
    expanded = false;
    refresh();
    emit collapseItems();
}

bool Sidebar::isExpanded() const {
    return expanded;
}
void Sidebar::setExpanded(bool expand) {
    if (this->expanded == expand) return;
    this->expanded = expand;
    if(expand) this->expand();
    else collapse();
}