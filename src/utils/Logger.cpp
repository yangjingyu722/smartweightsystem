#include "Logger.h"
#include <QDebug>
#include <QDir>

Logger* Logger::s_instance = nullptr;

Logger::Logger(QObject *parent) : QObject(parent) {}
Logger::~Logger() { if (m_file.isOpen()) m_file.close(); }

Logger* Logger::instance()
{
    if (!s_instance) s_instance = new Logger();
    return s_instance;
}

void Logger::release()
{
    delete s_instance;
    s_instance = nullptr;
}

void Logger::setLogFile(const QString &path)
{
    QMutexLocker locker(&m_mutex);
    QDir dir = QFileInfo(path).absoluteDir();
    if (!dir.exists()) dir.mkpath(".");

    m_file.setFileName(path);
    m_file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
    m_stream.setDevice(&m_file);
}

void Logger::setMinLevel(Level level)
{
    m_minLevel = level;
}

void Logger::log(Level level, const QString &category, const QString &message)
{
    Logger *inst = instance();
    if (level < inst->m_minLevel) return;

    static const char* levelStr[] = {"DEBUG", "INFO", "WARN", "ERROR", "FATAL"};
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    QString formatted = QString("[%1] [%2] %3: %4")
                            .arg(timestamp, levelStr[level], category, message);

    QMutexLocker locker(&inst->m_mutex);

    // 输出到控制台
    if (level >= Warning)
        qWarning().noquote() << formatted;
    else
        qDebug().noquote() << formatted;

    // 写入日志文件
    if (inst->m_file.isOpen()) {
        inst->m_stream << formatted << "\n";
        inst->m_stream.flush();
    }

    emit inst->logMessage(level, category, message, timestamp);
}
