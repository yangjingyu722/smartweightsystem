#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QMutex>
#include <QDateTime>

class Logger : public QObject
{
    Q_OBJECT

public:
    enum Level { Debug, Info, Warning, Error, Fatal };
    Q_ENUM(Level)

    static Logger* instance();
    static void release();

    void setLogFile(const QString &path);
    void setMinLevel(Level level);

    static void log(Level level, const QString &category, const QString &message);
    static void debug(const QString &category, const QString &msg) { log(Debug, category, msg); }
    static void info(const QString &category, const QString &msg) { log(Info, category, msg); }
    static void warning(const QString &category, const QString &msg) { log(Warning, category, msg); }
    static void error(const QString &category, const QString &msg) { log(Error, category, msg); }

signals:
    void logMessage(int level, const QString &category, const QString &message, const QString &timestamp);

private:
    explicit Logger(QObject *parent = nullptr);
    ~Logger();
    Logger(const Logger &) = delete;

    static Logger *s_instance;
    static QMutex s_instanceMutex;
    QFile m_file;
    QTextStream m_stream;
    QMutex m_mutex;
    Level m_minLevel = Debug;
};

#endif // LOGGER_H
