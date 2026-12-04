#pragma once

#include <QWidget>
#include <QDateTime>
#include <QJsonObject>
#include <QPushButton>
#include <QSoundEffect>
#include <QTimer>

#include "Scrollbar.h"

QT_BEGIN_NAMESPACE
namespace Ui {
    class Touchpad;
}
QT_END_NAMESPACE

class Touchpad : public QWidget
{
    Q_OBJECT

public:
    explicit Touchpad(QWidget *parent = nullptr);
    ~Touchpad();
protected:
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    /*
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    */
    void textEdited();

public slots:
    void generateButtons(QJsonObject buttonInfo);
signals:
    void InputEvent(QJsonObject event);
private:
    QSoundEffect clickSound;

    QVector<QPushButton*> l_buttons;
    QString lastSavedString;
    
    QTimer singleClickTimer;
    bool dragging;
    int clickTimeMs = 200;
    QPoint lastMousePosition{0, 0};
    qint64 lastMousePressTime;
    qint64 lastMouseReleaseTime;
    
    Ui::Touchpad *ui;
};
