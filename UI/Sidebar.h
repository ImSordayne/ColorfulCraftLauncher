#pragma once
#include <QScrollArea>
#include <QPixmap>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <vector>
class SidebarItem : public QPushButton {
    Q_OBJECT
    Q_PROPERTY(QColor indLineColor
        MEMBER indLineColor)
    
private:
    QColor indLineColor;
    QPixmap icon;
    QString text, tip;
    QString id;
    bool expanded = false;
    
protected:
    void paintEvent(QPaintEvent *event) override;
    
public:
    SidebarItem(QPixmap icon, const QString text, const QString tip, 
                const QString id, QWidget *parent = nullptr);
    ~SidebarItem();
    
    void setExpanded(bool expand);
    void refresh();
    
    bool isExpanded() const;
    QString getId() const;
    
public slots:
    void expand();
    void collapse();
};

class Sidebar : public QWidget {
    Q_OBJECT
    
private:
    std::vector<SidebarItem*> items;
    bool expanded = false;
    QScrollArea *scrollArea;
    QWidget *containerWidget;
    QHBoxLayout *containerLayout;
    
public slots:
    void expand();
    void collapse();
    
signals:
    void expandItems();
    void collapseItems();
    
public:
    Sidebar(QWidget *parent = nullptr);
    ~Sidebar();
    
    void addItem(SidebarItem *item);
    void removeItem(const std::string &id);
    void refresh();
    
    bool isExpanded() const;
    void setExpanded(bool expand);
};