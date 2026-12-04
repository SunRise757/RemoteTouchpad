#pragma once

#include <QWidget>
#include <QSoundEffect>

QT_BEGIN_NAMESPACE
namespace Ui {
    class Scrollbar;
}
QT_END_NAMESPACE

class Scrollbar: public QWidget
{
    Q_OBJECT

public:
    explicit Scrollbar(QWidget *parent = nullptr);
    ~Scrollbar();
protected:
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

signals:
    void Scrolled(float delta, float silent = true);

private:
    QSoundEffect clickSound;
    QPoint lastMousePosition;
    Ui::Scrollbar *ui;
};
