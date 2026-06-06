#ifndef RTACLIENT_H
#define RTACLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QQmlEngine>
#include <QVariantList>

    class RtaClient : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // =========================================================
    // 当前系统信息：供 QML 任务表和资源表使用
    // =========================================================
    Q_PROPERTY(
        QJsonArray tasks
            READ tasks
                NOTIFY dataChanged
        )

    Q_PROPERTY(
        QJsonArray resources
            READ resources
                NOTIFY dataChanged
        )

    // =========================================================
    // 随机系统生成参数
    //
    // 注意：
    // 这里的 coreCount 只用于随机生成系统。
    // LLVMTA 分析不使用该参数，核心数量由 CoreInfo.json 决定。
    // =========================================================
    Q_PROPERTY(
        int coreCount
            READ coreCount
                WRITE setCoreCount
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        int taskNum
            READ taskNum
                WRITE setTaskNum
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        double utilization
            READ utilization
                WRITE setUtilization
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        int periodMin
            READ periodMin
                WRITE setPeriodMin
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        int periodMax
            READ periodMax
                WRITE setPeriodMax
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        int resourceNum
            READ resourceNum
                WRITE setResourceNum
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        double rsf
            READ rsf
                WRITE setRsf
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        int maxAccess
            READ maxAccess
                WRITE setMaxAccess
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        int cslMin
            READ cslMin
                WRITE setCslMin
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        int cslMax
            READ cslMax
                WRITE setCslMax
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        QString allocation
            READ allocation
                WRITE setAllocation
                    NOTIFY paramsChanged
        )

    Q_PROPERTY(
        QString priority
            READ priority
                WRITE setPriority
                    NOTIFY paramsChanged
        )

    // =========================================================
    // LLVMTA 输入参数
    // =========================================================

    /**
     * 后端可访问的 testcase 目录。
     *
     * 例如：
     * /home/user/llvmta/testcases/Benchmarks/test
     *
     * 目录中必须包含：
     * CoreInfo.json
     * LoopAnnotations.csv
     * LLoopAnnotations.csv
     * C 源代码
     */
    Q_PROPERTY(
        QString llvmtaTestcasePath
            READ llvmtaTestcasePath
                WRITE setLlvmtaTestcasePath
                    NOTIFY llvmtaParamsChanged
        )

    /**
     * 处理器频率，单位 GHz。
     *
     * 后端根据该参数把 WCET cycles 转换成时间。
     */
    Q_PROPERTY(
        double llvmtaFrequencyGHz
            READ llvmtaFrequencyGHz
                WRITE setLlvmtaFrequencyGHz
                    NOTIFY llvmtaParamsChanged
        )

    /**
     * LLVMTA 是否正在运行。
     *
     * QML 用它禁用按钮和显示 BusyIndicator。
     */
    Q_PROPERTY(
        bool llvmtaRunning
            READ llvmtaRunning
                NOTIFY llvmtaRunningChanged
        )

    // =========================================================
    // 响应时间分析结果
    // =========================================================
    Q_PROPERTY(
        QVariantList analysisResults
            READ analysisResults
                NOTIFY analysisResultsChanged
        )

    Q_PROPERTY(
        bool analysisSchedulable
            READ analysisSchedulable
                NOTIFY analysisSchedulableChanged
        )

    Q_PROPERTY(
        QString analysisMethod
            READ analysisMethod
                NOTIFY analysisMetaChanged
        )

    Q_PROPERTY(
        QString analysisReason
            READ analysisReason
                NOTIFY analysisMetaChanged
        )

    Q_PROPERTY(
        QString analysisSystemMode
            READ analysisSystemMode
                NOTIFY analysisMetaChanged
        )

    // =========================================================
    // 后端服务器配置
    // =========================================================
    Q_PROPERTY(
        QString serverIp
            READ serverIp
                WRITE setServerIp
                    NOTIFY serverConfigChanged
        )

    Q_PROPERTY(
        int serverPort
            READ serverPort
                WRITE setServerPort
                    NOTIFY serverConfigChanged
        )

    Q_PROPERTY(
        QString baseUrl
            READ baseUrl
                NOTIFY serverConfigChanged
        )

public:
    explicit RtaClient(QObject *parent = nullptr);

    // =========================================================
    // 当前系统信息 Getter
    // =========================================================
    QJsonArray tasks() const
    {
        return m_tasks;
    }

    QJsonArray resources() const
    {
        return m_resources;
    }

    // =========================================================
    // 随机系统参数 Getter
    // =========================================================
    int coreCount() const
    {
        return m_coreCount;
    }

    int taskNum() const
    {
        return m_taskNum;
    }

    double utilization() const
    {
        return m_utilization;
    }

    int periodMin() const
    {
        return m_periodMin;
    }

    int periodMax() const
    {
        return m_periodMax;
    }

    int resourceNum() const
    {
        return m_resourceNum;
    }

    double rsf() const
    {
        return m_rsf;
    }

    int maxAccess() const
    {
        return m_maxAccess;
    }

    int cslMin() const
    {
        return m_cslMin;
    }

    int cslMax() const
    {
        return m_cslMax;
    }

    QString allocation() const
    {
        return m_allocation;
    }

    QString priority() const
    {
        return m_priority;
    }

    // =========================================================
    // LLVMTA Getter
    // =========================================================
    QString llvmtaTestcasePath() const
    {
        return m_llvmtaTestcasePath;
    }

    double llvmtaFrequencyGHz() const
    {
        return m_llvmtaFrequencyGHz;
    }

    bool llvmtaRunning() const
    {
        return m_llvmtaRunning;
    }

    // =========================================================
    // 响应时间分析 Getter
    // =========================================================
    QString analysisReason() const
    {
        return m_analysisReason;
    }

    QVariantList analysisResults() const
    {
        return m_analysisResults;
    }

    bool analysisSchedulable() const
    {
        return m_analysisSchedulable;
    }

    QString analysisMethod() const
    {
        return m_analysisMethod;
    }

    QString analysisSystemMode() const
    {
        return m_analysisSystemMode;
    }

    // =========================================================
    // 后端服务器配置 Getter
    // =========================================================
    QString serverIp() const
    {
        return m_serverIp;
    }

    int serverPort() const
    {
        return m_serverPort;
    }

    QString baseUrl() const
    {
        return m_baseUrl;
    }

    // =========================================================
    // 随机系统参数 Setter
    // =========================================================
    void setCoreCount(int value)
    {
        if (m_coreCount == value)
            return;

        m_coreCount = value;
        emit paramsChanged();
    }

    void setTaskNum(int value)
    {
        if (m_taskNum == value)
            return;

        m_taskNum = value;
        emit paramsChanged();
    }

    void setUtilization(double value)
    {
        if (qFuzzyCompare(m_utilization, value))
            return;

        m_utilization = value;
        emit paramsChanged();
    }

    void setPeriodMin(int value)
    {
        if (m_periodMin == value)
            return;

        m_periodMin = value;
        emit paramsChanged();
    }

    void setPeriodMax(int value)
    {
        if (m_periodMax == value)
            return;

        m_periodMax = value;
        emit paramsChanged();
    }

    void setResourceNum(int value)
    {
        if (m_resourceNum == value)
            return;

        m_resourceNum = value;
        emit paramsChanged();
    }

    void setRsf(double value)
    {
        if (qFuzzyCompare(m_rsf, value))
            return;

        m_rsf = value;
        emit paramsChanged();
    }

    void setMaxAccess(int value)
    {
        if (m_maxAccess == value)
            return;

        m_maxAccess = value;
        emit paramsChanged();
    }

    void setCslMin(int value)
    {
        if (m_cslMin == value)
            return;

        m_cslMin = value;
        emit paramsChanged();
    }

    void setCslMax(int value)
    {
        if (m_cslMax == value)
            return;

        m_cslMax = value;
        emit paramsChanged();
    }

    void setAllocation(const QString &value)
    {
        if (m_allocation == value)
            return;

        m_allocation = value;
        emit paramsChanged();
    }

    void setPriority(const QString &value)
    {
        if (m_priority == value)
            return;

        m_priority = value;
        emit paramsChanged();
    }

    // =========================================================
    // LLVMTA Setter
    // =========================================================
    void setLlvmtaTestcasePath(const QString &path)
    {
        const QString normalizedPath = path.trimmed();

        if (m_llvmtaTestcasePath == normalizedPath)
            return;

        m_llvmtaTestcasePath = normalizedPath;
        emit llvmtaParamsChanged();
    }

    void setLlvmtaFrequencyGHz(double frequencyGHz)
    {
        if (qFuzzyCompare(
                m_llvmtaFrequencyGHz,
                frequencyGHz
                )) {
            return;
        }

        m_llvmtaFrequencyGHz = frequencyGHz;
        emit llvmtaParamsChanged();
    }

    // =========================================================
    // 后端服务器配置 Setter
    // =========================================================
    void setServerIp(const QString &ip);
    void setServerPort(int port);

    // =========================================================
    // QML 可调用函数
    // =========================================================

    /**
     * 按现有参数随机生成系统。
     */
    Q_INVOKABLE void generateSystem();

    /**
     * 调用 LLVMTA。
     *
     * 请求体只包含：
     * testcasePath
     * frequencyGHz
     *
     * 不包含 coreCount。
     */
    Q_INVOKABLE void importLlvmtaSystem();

    /**
     * 对当前系统执行响应时间分析。
     */
    Q_INVOKABLE void analyze(
        const QString &method,
        const QString &systemMode
        );

signals:
    // 当前系统任务或资源发生变化。
    void dataChanged();

    // 随机系统参数发生变化。
    void paramsChanged();

    // 随机生成系统请求结束。
    void requestFinished(
        bool success,
        QString message
        );

    // LLVMTA 参数发生变化。
    void llvmtaParamsChanged();

    // LLVMTA 运行状态发生变化。
    void llvmtaRunningChanged();

    // LLVMTA 请求完成。
    void llvmtaFinished(
        bool success,
        const QString &message
        );

    // 响应时间分析完成。
    void analysisFinished(
        bool success,
        const QString &message
        );

    void analysisResultsChanged();
    void analysisSchedulableChanged();
    void analysisMetaChanged();

    // 后端服务器配置变化。
    void serverConfigChanged();

private slots:
    /**
     * 处理 generateSystem 使用的网络请求。
     *
     * LLVMTA 和 analyze 请求会在各自函数中
     * 连接对应 reply 的 finished 信号。
     */
    void onReplyFinished(QNetworkReply *reply);

private:
    // =========================================================
    // 网络
    // =========================================================
    QNetworkAccessManager *m_manager;

    /**
     * 原有响应时间分析使用的网络管理器。
     * 当前暂时保留，下一步修改 cpp 时再统一。
     */
    QNetworkAccessManager m_mgr;

    // =========================================================
    // 当前系统数据
    // =========================================================
    QJsonArray m_tasks;
    QJsonArray m_resources;

    // =========================================================
    // 随机系统默认参数
    // =========================================================
    int m_coreCount = 4;
    int m_taskNum = 16;
    double m_utilization = 2.0;

    int m_periodMin = 1;
    int m_periodMax = 1000;

    int m_resourceNum = 4;
    double m_rsf = 0.3;
    int m_maxAccess = 5;

    int m_cslMin = 1;
    int m_cslMax = 50;

    QString m_allocation = "WF";
    QString m_priority = "DMPO";

    // =========================================================
    // LLVMTA 参数和状态
    // =========================================================

    /**
     * 第一版可以直接输入 WSL/Linux 路径。
     */
    QString m_llvmtaTestcasePath =
        "/home/user/llvmta/testcases/Benchmarks/test";

    double m_llvmtaFrequencyGHz = 1.6;

    bool m_llvmtaRunning = false;

    // =========================================================
    // 响应时间分析结果
    // =========================================================
    QVariantList m_analysisResults;

    bool m_analysisSchedulable = false;

    QString m_analysisMethod;
    QString m_analysisSystemMode;
    QString m_analysisReason;

    // =========================================================
    // 后端服务器配置
    // =========================================================
    QString m_serverIp = "127.0.0.1";
    int m_serverPort = 8080;

    QString m_baseUrl =
        "http://127.0.0.1:8080/api";
};

#endif // RTACLIENT_H

