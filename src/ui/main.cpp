// Placeholder window of the port to Qt Widgets (2.0.0); the main window of the Rust app replaces it.
#include <QApplication>
#include <QMainWindow>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationVersion(QStringLiteral(NMR5_VERSION));
    QMainWindow window;
    window.setWindowTitle(QStringLiteral("NMR5 RTU BitByte " NMR5_VERSION " - C++"));
    window.show();
    return QApplication::exec();
}
