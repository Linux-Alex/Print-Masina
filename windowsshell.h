#ifndef WINDOWSSHELL_H
#define WINDOWSSHELL_H

#include <QObject>
#include <QStringList>
#include <qt_windows.h>

class WindowsShell : public QObject
{
    Q_OBJECT

public:
    explicit WindowsShell(QObject *parent = nullptr);
    ~WindowsShell() override;
    bool isAvailable() const { return registration != 0; }

    static QString classId();

signals:
    void filesSelected(const QStringList &files);

private:
    DWORD registration = 0;
    bool initialized = false;
};

#endif
