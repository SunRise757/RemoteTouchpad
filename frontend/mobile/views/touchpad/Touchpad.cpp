#include "Touchpad.h"
#include "ui_Touchpad.h"
#include "components/Scrollbar.h"
#include <QVector>
#include <QJsonArray>

#include <QMouseEvent>

Touchpad::Touchpad(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Touchpad)
{
    ui->setupUi(this);

    connect(ui->buttonLeftClick, &QPushButton::clicked,
        this, [this](){
            //emit ButtonClicked("buttonLeftClick");
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", "buttonLeftClick"}
            });
    });
    connect(ui->buttonRightClick, &QPushButton::clicked,
        this, [this](){
            //emit ButtonClicked("buttonRightClick");
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", "buttonRightClick"}
            });
    });
    connect(ui->buttonMiddleClick, &QPushButton::clicked,
        this, [this](){
            //emit ButtonClicked("buttonMiddleClick");
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", "buttonMiddleClick"}
            });
    });
    connect(ui->scrollbar, &Scrollbar::Scrolled,
        this, [this](float delta){
            emit InputEvent(QJsonObject{
                {"type", "scroll"},
                {"dy", delta}
            });
    });
    connect(ui->openKeyboard, &QPushButton::clicked,
        this, [this](){
            ui->lineEdit->setFocus(Qt::OtherFocusReason);
        });

    connect(ui->lineEdit, &QLineEdit::editingFinished,
        this, &Touchpad::textEdited);

}

Touchpad::~Touchpad(){
    delete ui;
}

void Touchpad::mousePressEvent(QMouseEvent *event) {
    if(event->buttons().testFlag(Qt::LeftButton)) {
        lastMousePosition = {0, 0};
        lastMousePressTime = QDateTime::currentMSecsSinceEpoch();
    }
    QWidget::mousePressEvent(event);
}

void Touchpad::mouseReleaseEvent(QMouseEvent *event) {
    lastMousePosition = {0, 0};

    int clickTimeMs = 500;
    if (QDateTime::currentMSecsSinceEpoch() - lastMousePressTime < clickTimeMs)
        emit InputEvent(QJsonObject{
            {"type", "button"},
            {"name", "buttonLeftClick"}
        });

    QWidget::mouseReleaseEvent(event);
}

void Touchpad::mouseMoveEvent(QMouseEvent *event) {

    event->accept();

    if(!event->buttons().testFlag(Qt::LeftButton)){
        lastMousePosition = {0, 0};
        return;
    }

    if (lastMousePosition.isNull()){
        lastMousePosition = event->pos();
        return;
    }

    QPoint delta = event->pos() - lastMousePosition;
    if(delta.isNull()){
        return;
    }

    emit InputEvent(QJsonObject{
        {"type", "mouse"},
        {"dx", delta.x()},
        {"dy", delta.y()}
    });
    lastMousePosition = event->pos();
}

void Touchpad::textEdited(){
    QString text = ui->lineEdit->text();

    if(ui->lineEdit->text().isNull()){
        emit InputEvent(QJsonObject{
            {"type", "key"},
            {"key", "enter"},
            {"event", "press"}
        });
        return;
    }

    emit InputEvent(QJsonObject{
        {"type", "string"},
        {"string", text}
    });
    ui->lineEdit->setText("");

    return;

    if(text.startsWith(lastSavedString))
        text = text.last(text.length() - lastSavedString.length());

        lastSavedString = text;

        emit InputEvent(QJsonObject{
            {"type", "string"},
            {"string", text}
        });
}

void Touchpad::generateButtons(QJsonObject buttonInfo) {
    if (buttonInfo.contains("bottom")) {
        //int i = ui->buttonsLayoutBottom->children().size() - 1;
        //if (i < 0) i = 0;
        auto bottom = buttonInfo["bottom"].toArray();
        for (auto button : bottom) {
            l_buttons.append(new QPushButton(button.toString()));
            l_buttons.last()->setText(button.toString());
            l_buttons.last()->setObjectName(button.toString());
            Qt::Alignment a = Qt::Alignment()
               | Qt::AlignRight
               | Qt::AlignVCenter;
      
            ui->buttonsLayoutBottom->insertWidget(
                ui->buttonsLayoutBottom->count() - 1, 
                l_buttons.last(), 0, a);
        }
    }
    if (buttonInfo.contains("left")) {
        auto left = buttonInfo["left"].toArray();
        for (auto button : left) {
            l_buttons.append(new QPushButton(button.toString()));
            l_buttons.last()->setText(button.toString());
            l_buttons.last()->setObjectName(button.toString());
            ui->buttonsLayoutLeft->addWidget(l_buttons.last());
        }
    }

    if (buttonInfo.contains("right")) {
        auto right = buttonInfo["right"].toArray();
        for (auto button : right) {
            l_buttons.append(new QPushButton(button.toString()));
            l_buttons.last()->setText(button.toString());
            l_buttons.last()->setObjectName(button.toString());
            ui->buttonsLayoutRight->addWidget(l_buttons.last());
        }
    }

    if (buttonInfo.contains("top")) {
        auto top = buttonInfo["top"].toArray();
        for (auto button : top) {
            l_buttons.append(new QPushButton(button.toString()));
            l_buttons.last()->setText(button.toString());
            l_buttons.last()->setObjectName(button.toString());
            ui->buttonsLayoutTop->addWidget(l_buttons.last());
        }
    }

    for(auto button : l_buttons) {
        button->setMaximumSize(60, 30);
        button->setFocusPolicy(Qt::NoFocus);

        connect(button, &QPushButton::pressed, this, [this, button]() {
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", button->objectName()},
                {"event", "press"}
        });
        });

        connect(button, &QPushButton::released, this, [this, button]() {
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", button->objectName()},
                {"event", "release"}
        });
        });
    }
}
