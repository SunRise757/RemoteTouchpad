#include <QApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QFontDatabase>
#include <QLabel>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    int fontId = QFontDatabase::addApplicationFont(":res/NotoColorEmoji_W.ttf");
    
    if (fontId < 0) {
        qWarning() << "Could not load Noto Color Emoji";
    } else {
        QString family = QFontDatabase::applicationFontFamilies(fontId).at(0);
        a.setFont(QFont(family));
        /*
        QLabel *test = new QLabel(QStringLiteral("😀 🚀 ❤️"));
        test->setFont(QFont(family));
        */
        

        qDebug() << "Loaded font families:" << family;
    }



    a.setStyle(QStyleFactory::create("Dark"));
    QPalette dark;
    dark.setColor(QPalette::Window, QColor(53, 53, 53));
    dark.setColor(QPalette::WindowText, Qt::white);
    dark.setColor(QPalette::Base, QColor(35, 35, 35));
    dark.setColor(QPalette::AlternateBase, QColor(53, 53, 53));
    dark.setColor(QPalette::Text, Qt::white);
    dark.setColor(QPalette::PlaceholderText, Qt::lightGray);
    dark.setColor(QPalette::Button, QColor(53, 53, 53));
    dark.setColor(QPalette::ButtonText, Qt::white);
    dark.setColor(QPalette::BrightText, Qt::red);
    dark.setColor(QPalette::Highlight, QColor(42, 130, 218));
    dark.setColor(QPalette::HighlightedText, Qt::black);

    a.setPalette(dark);

    MainWindow w;
    w.show();

    return a.exec();
}
