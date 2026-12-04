#include "Touchpad.h"
#include "ui_Touchpad.h"
#include "components/Scrollbar.h"
#include <QVector>
#include <QJsonArray>
#include <QFile>
#include <QIcon>
#include <QFontDatabase>

#include <QMouseEvent>

Touchpad::Touchpad(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Touchpad)
{
    ui->setupUi(this);

    int fontId = QFontDatabase::addApplicationFont(":res/NotoColorEmoji_W.ttf");
    if (fontId < 0) {
        qWarning() << "Could not load Noto Color Emoji";
    } else {
        QString family = QFontDatabase::applicationFontFamilies(fontId).at(0);
    
        ui->lineEdit->setFont(QFont(family));

        qDebug() << "Loaded font families:" << family;
    }

    QVector<QPushButton*> buttons = QVector<QPushButton*>{
        ui->buttonLeftClick, ui->buttonRightClick,ui->buttonMiddleClick
    };
    for(QPushButton* button: buttons) {
        connect(button, &QPushButton::pressed,
        this, [this, button](){
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", button->objectName()},
                {"event", "press"}
            });
        });
        connect(button, &QPushButton::released,
        this, [this, button](){
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", button->objectName()},
                {"event", "release"}
            });
        });
    }

    connect(ui->scrollbar, &Scrollbar::Scrolled,
        this, [this](float delta, bool silent){
            emit InputEvent(QJsonObject{
                {"type", "scroll"},
                {"dy", delta},
                {"silent", silent}
            });
    });
    connect(ui->openKeyboard, &QPushButton::clicked,
        this, [this](){
            ui->lineEdit->setFocus(Qt::OtherFocusReason);
        });

    connect(ui->lineEdit, &QLineEdit::editingFinished,
        this, &Touchpad::textEdited);
    
    clickSound.setSource(QUrl("qrc:res/button_click.wav"));
    clickSound.setVolume(0.5f);
    connect(this, &Touchpad::InputEvent,
        this, [this](QJsonObject event){
            if(event.contains("silent") && event["silent"] == true)
                return;
            if(event.contains("type") && event["type"] == "button")
                if (event["event"] == "press"){
                    qDebug("playing sound");
                    
                    this->clickSound.play();
                }
        });
}

Touchpad::~Touchpad(){
    delete ui;
}

void Touchpad::mousePressEvent(QMouseEvent *event) {
    if(!event->buttons().testFlag(Qt::LeftButton)) return;
    
    singleClickTimer.stop();
    //double tap should send press event and enter drag mode
    if (QDateTime::currentMSecsSinceEpoch() - lastMousePressTime < clickTimeMs){
        emit InputEvent(QJsonObject{
            {"type", "button"},
            {"name", "buttonLeftClick"},
            {"event", "press"},
            {"silent", true}
        });
        dragging = true;
    }


    lastMousePosition = {0, 0};
    lastMousePressTime = QDateTime::currentMSecsSinceEpoch();
    QWidget::mousePressEvent(event);
 
}

void Touchpad::mouseReleaseEvent(QMouseEvent *event) {
    lastMousePosition = {0, 0};

    //if we are in drag mode, only one press down event was sent
    if (dragging) {
        //if double tapping
        if (QDateTime::currentMSecsSinceEpoch() - lastMousePressTime < clickTimeMs) {
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", "buttonLeftClick"},
                {"event", "release"},
                {"silent", true}
            });
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", "buttonLeftClick"},
                {"event", "press"},
                {"silent", true}
            });
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", "buttonLeftClick"},
                {"event", "release"},
                {"silent", true}
            });
        } else {
        //if actually dragging
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", "buttonLeftClick"},
                {"event", "release"},
                {"silent", true}
            });
        }
    }
    else {
        //release on short tap = press + release 200ms later
        if (QDateTime::currentMSecsSinceEpoch() - lastMousePressTime < clickTimeMs) {    
            //|| lastMouseReleaseTime - lastMousePressTime < clickTimeMs)
            emit InputEvent(QJsonObject{
                {"type", "button"},
                {"name", "buttonLeftClick"},
                {"event", "press"},
                {"silent", true}
            });
            connect(&singleClickTimer, &QTimer::timeout,
            this, [this](){
                emit InputEvent(QJsonObject{
                    {"type", "button"},
                    {"name", "buttonLeftClick"},
                    {"event", "release"},
                    {"silent", true}
                });
            });
            singleClickTimer.start(clickTimeMs);
        }
    }
    
    dragging = false;
    lastMousePosition = {0, 0};
    lastMouseReleaseTime = QDateTime::currentMSecsSinceEpoch();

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
    auto locationMap = QMap<QString, QBoxLayout*>{
        {"left", ui->buttonsLayoutLeft},
        {"right", ui->buttonsLayoutRight},
        {"top", ui->buttonsLayoutTop},
        {"bottom", ui->buttonsLayoutBottom}
    };

    for (QString key : buttonInfo.keys()) {
        auto buttonArray = buttonInfo[key].toArray();
        for (auto button : buttonArray) {
            l_buttons.append(new QPushButton(button.toString()));
            l_buttons.last()->setObjectName(button.toString());
            
            QString path = ":/res/" + button.toString() + ".svg";
            if(QFile::exists(path)) {
                l_buttons.last()->setIcon(QIcon(path));
                l_buttons.last()->setText("");
            } else {
                l_buttons.last()->setText(button.toString());
            }

            if (!locationMap.contains(key)){
                continue;
            }

            if (locationMap[key] == ui->buttonsLayoutBottom) {
                Qt::Alignment a = Qt::Alignment()
                    | Qt::AlignRight
                    | Qt::AlignVCenter;
      
                ui->buttonsLayoutBottom->insertWidget(
                ui->buttonsLayoutBottom->count() - 1, 
                l_buttons.last(), 0, a);
            } else
                locationMap[key]->addWidget(l_buttons.last());
        }
    }
    
    
    for(auto button : l_buttons) {
        button->setMaximumSize(60, 30);
        button->setFocusPolicy(Qt::NoFocus);
        button->setIconSize(QSize(20, 20));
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
