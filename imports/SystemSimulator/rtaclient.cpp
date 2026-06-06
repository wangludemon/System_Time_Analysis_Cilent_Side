#include "rtaclient.h"

#include <QDebug>
#include <QJsonParseError>
#include <QNetworkRequest>
#include <QUrl>


RtaClient::RtaClient(QObject *parent)
    : QObject{parent}
{
    m_manager = new QNetworkAccessManager(this);

    connect(
        m_manager,
        &QNetworkAccessManager::finished,
        this,
        &RtaClient::onReplyFinished
        );

    // 根据默认 IP 和端口初始化后端地址。
    m_baseUrl = QString("http://%1:%2/api")
                    .arg(m_serverIp)
                    .arg(m_serverPort);

    qDebug()
        << "RtaClient initialized, baseUrl ="
        << m_baseUrl;
}


// =========================================================
// 后端服务器配置
// =========================================================

void RtaClient::setServerIp(const QString &ip)
{
    const QString normalizedIp = ip.trimmed();

    if (m_serverIp == normalizedIp)
        return;

    m_serverIp = normalizedIp;

    m_baseUrl = QString("http://%1:%2/api")
                    .arg(m_serverIp)
                    .arg(m_serverPort);

    qDebug()
        << "RtaClient server IP updated:"
        << m_serverIp
        << ", baseUrl ="
        << m_baseUrl;

    emit serverConfigChanged();
}


void RtaClient::setServerPort(int port)
{
    if (port <= 0 || port > 65535) {
        qWarning()
        << "Invalid server port:"
        << port;
        return;
    }

    if (m_serverPort == port)
        return;

    m_serverPort = port;

    m_baseUrl = QString("http://%1:%2/api")
                    .arg(m_serverIp)
                    .arg(m_serverPort);

    qDebug()
        << "RtaClient server port updated:"
        << m_serverPort
        << ", baseUrl ="
        << m_baseUrl;

    emit serverConfigChanged();
}


// =========================================================
// 随机生成系统
// =========================================================

void RtaClient::generateSystem()
{
    /*
     * LLVMTA 正在运行时，不允许随机系统覆盖当前系统。
     */
    if (m_llvmtaRunning) {
        emit requestFinished(
            false,
            QStringLiteral(
                "LLVMTA analysis is running. "
                "Please wait until it finishes."
                )
            );
        return;
    }

    QJsonObject json;

    json["coreCount"] = m_coreCount;
    json["taskNum"] = m_taskNum;
    json["utilization"] = m_utilization;

    json["periodMin"] = m_periodMin;
    json["periodMax"] = m_periodMax;

    json["resourceNum"] = m_resourceNum;
    json["rsf"] = m_rsf;
    json["maxAccess"] = m_maxAccess;

    json["cslMin"] = m_cslMin;
    json["cslMax"] = m_cslMax;

    json["allocation"] = m_allocation;
    json["priority"] = m_priority;

    QNetworkRequest request{
        QUrl(m_baseUrl + "/rta/generateSystem")
    };

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        QStringLiteral("application/json")
        );

    qDebug()
        << "Generating system to:"
        << request.url().toString();

    qDebug()
        << "Generating system parameters:"
        << json;

    m_manager->post(
        request,
        QJsonDocument(json).toJson(
            QJsonDocument::Compact
            )
        );
}


/**
 * 处理随机系统生成接口的返回结果。
 *
 * 当前 m_manager 仅用于 generateSystem，
 * LLVMTA 和响应时间分析使用独立 reply 回调。
 */
void RtaClient::onReplyFinished(
    QNetworkReply *reply
    )
{
    const int httpCode =
        reply->attribute(
                 QNetworkRequest::HttpStatusCodeAttribute
                 ).toInt();

    const QByteArray responseBytes =
        reply->readAll();

    if (reply->error()
        != QNetworkReply::NoError) {

        QString message =
            QStringLiteral("HTTP %1: %2")
                .arg(httpCode)
                .arg(reply->errorString());

        if (!responseBytes.isEmpty()) {
            message += QStringLiteral("\n")
            + QString::fromUtf8(
                responseBytes
                );
        }

        emit requestFinished(
            false,
            message
            );

        reply->deleteLater();
        return;
    }

    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(
            responseBytes,
            &parseError
            );

    if (parseError.error
            != QJsonParseError::NoError
        || !document.isObject()) {

        emit requestFinished(
            false,
            QStringLiteral(
                "Invalid JSON response: "
                ) + parseError.errorString()
            );

        reply->deleteLater();
        return;
    }

    const QJsonObject root =
        document.object();

    if (root.contains("tasks")
        && root.value("tasks").isArray()) {

        m_tasks =
            root.value("tasks").toArray();

    } else {
        m_tasks = QJsonArray();
    }

    if (root.contains("resources")
        && root.value("resources").isArray()) {

        m_resources =
            root.value("resources").toArray();

    } else {
        m_resources = QJsonArray();
    }

    /*
     * 当前系统发生变化后，
     * 清空上一次响应时间分析结果。
     */
    m_analysisResults.clear();
    m_analysisSchedulable = false;
    m_analysisMethod.clear();
    m_analysisSystemMode.clear();
    m_analysisReason.clear();

    emit dataChanged();
    emit analysisResultsChanged();
    emit analysisSchedulableChanged();
    emit analysisMetaChanged();

    qDebug()
        << "System generated successfully."
        << "Tasks:"
        << m_tasks.size()
        << "Resources:"
        << m_resources.size();

    emit requestFinished(
        true,
        QStringLiteral("System generated successfully.")
        );

    reply->deleteLater();
}


// =========================================================
// LLVMTA 分析
// =========================================================

void RtaClient::importLlvmtaSystem()
{
    if (m_llvmtaRunning) {
        emit llvmtaFinished(
            false,
            QStringLiteral(
                "LLVMTA analysis is already running."
                )
            );
        return;
    }

    const QString testcasePath =
        m_llvmtaTestcasePath.trimmed();

    if (testcasePath.isEmpty()) {
        emit llvmtaFinished(
            false,
            QStringLiteral(
                "Please select or enter a testcase directory."
                )
            );
        return;
    }

    if (m_llvmtaFrequencyGHz <= 0.0) {
        emit llvmtaFinished(
            false,
            QStringLiteral(
                "Processor frequency must be greater than zero."
                )
            );
        return;
    }

    /*
     * LLVMTA 请求不包含 coreCount。
     *
     * 核心数量由后端读取 testcase 目录中的
     * CoreInfo.json 自动确定。
     */
    QJsonObject body;

    body["testcasePath"] =
        testcasePath;

    body["frequencyGHz"] =
        m_llvmtaFrequencyGHz;

    QNetworkRequest request{
        QUrl(m_baseUrl + "/rta/llvmta/import")
    };

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        QStringLiteral("application/json")
        );

    qDebug()
        << "LLVMTA request to:"
        << request.url().toString();

    qDebug()
        << "LLVMTA request body:"
        << body;

    m_llvmtaRunning = true;
    emit llvmtaRunningChanged();

    QNetworkReply *reply =
        m_mgr.post(
            request,
            QJsonDocument(body).toJson(
                QJsonDocument::Compact
                )
            );

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]()
        {
            const int httpCode =
                reply->attribute(
                         QNetworkRequest::
                         HttpStatusCodeAttribute
                         ).toInt();

            const QByteArray responseBytes =
                reply->readAll();

            /*
             * 无论成功还是失败，
             * 都必须恢复 LLVMTA 运行状态。
             */
            m_llvmtaRunning = false;
            emit llvmtaRunningChanged();

            if (reply->error()
                != QNetworkReply::NoError) {

                QString message =
                    QStringLiteral("HTTP %1: %2")
                        .arg(httpCode)
                        .arg(
                            reply->errorString()
                            );

                if (!responseBytes.isEmpty()) {
                    message +=
                        QStringLiteral("\n")
                        + QString::fromUtf8(
                            responseBytes
                            );
                }

                qWarning()
                    << "LLVMTA request failed:"
                    << message;

                /*
                 * 失败时不清空原来的任务系统。
                 */
                emit llvmtaFinished(
                    false,
                    message
                    );

                reply->deleteLater();
                return;
            }

            QJsonParseError parseError;

            const QJsonDocument document =
                QJsonDocument::fromJson(
                    responseBytes,
                    &parseError
                    );

            if (parseError.error
                    != QJsonParseError::NoError
                || !document.isObject()) {

                const QString message =
                    QStringLiteral(
                        "Invalid LLVMTA JSON response: "
                        )
                    + parseError.errorString();

                qWarning()
                    << message;

                emit llvmtaFinished(
                    false,
                    message
                    );

                reply->deleteLater();
                return;
            }

            const QJsonObject root =
                document.object();

            if (!root.contains("tasks")
                || !root.value("tasks").isArray()) {

                emit llvmtaFinished(
                    false,
                    QStringLiteral(
                        "LLVMTA response does not "
                        "contain a valid tasks array."
                        )
                    );

                reply->deleteLater();
                return;
            }

            /*
             * LLVMTA 成功后，用导入结果覆盖当前系统。
             */
            m_tasks =
                root.value("tasks").toArray();

            if (root.contains("resources")
                && root.value("resources").isArray()) {

                m_resources =
                    root.value("resources").toArray();

            } else {
                m_resources = QJsonArray();
            }

            /*
             * 当前系统发生变化，
             * 清空旧的响应时间分析结果。
             */
            m_analysisResults.clear();
            m_analysisSchedulable = false;
            m_analysisMethod.clear();
            m_analysisSystemMode.clear();
            m_analysisReason.clear();

            emit dataChanged();
            emit analysisResultsChanged();
            emit analysisSchedulableChanged();
            emit analysisMetaChanged();

            qDebug()
                << "LLVMTA system imported."
                << "Tasks:"
                << m_tasks.size()
                << "Resources:"
                << m_resources.size();

            emit llvmtaFinished(
                true,
                QStringLiteral(
                    "LLVMTA analysis completed successfully."
                    )
                );

            reply->deleteLater();
        }
        );
}


// =========================================================
// 响应时间分析
// =========================================================

void RtaClient::analyze(
    const QString &method,
    const QString &systemMode
    )
{
    /*
     * LLVMTA 尚未完成时，不允许分析旧系统。
     */
    if (m_llvmtaRunning) {
        emit analysisFinished(
            false,
            QStringLiteral(
                "LLVMTA analysis is still running."
                )
            );
        return;
    }

    // if (m_tasks.isEmpty()) {
    //     emit analysisFinished(
    //         false,
    //         QStringLiteral(
    //             "No task system is available."
    //             )
    //         );
    //     return;
    // }

    QNetworkRequest request{
        QUrl(m_baseUrl + "/rta/analyze")
    };

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        QStringLiteral("application/json")
        );

    QJsonObject body;

    body["method"] = method;
    body["systemMode"] = systemMode;

    qDebug()
        << "Analyze request to:"
        << request.url().toString();

    qDebug()
        << "Analyze body:"
        << body;

    QNetworkReply *reply =
        m_mgr.post(
            request,
            QJsonDocument(body).toJson(
                QJsonDocument::Compact
                )
            );

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]()
        {
            const int httpCode =
                reply->attribute(
                         QNetworkRequest::
                         HttpStatusCodeAttribute
                         ).toInt();

            const QByteArray responseBytes =
                reply->readAll();

            if (reply->error()
                != QNetworkReply::NoError) {

                QString message =
                    QStringLiteral("HTTP %1: %2")
                        .arg(httpCode)
                        .arg(
                            reply->errorString()
                            );

                if (!responseBytes.isEmpty()) {
                    message +=
                        QStringLiteral("\n")
                        + QString::fromUtf8(
                            responseBytes
                            );
                }

                emit analysisFinished(
                    false,
                    message
                    );

                reply->deleteLater();
                return;
            }

            QJsonParseError parseError;

            const QJsonDocument document =
                QJsonDocument::fromJson(
                    responseBytes,
                    &parseError
                    );

            if (parseError.error
                    != QJsonParseError::NoError
                || !document.isObject()) {

                emit analysisFinished(
                    false,
                    QStringLiteral(
                        "Invalid JSON response: "
                        )
                        + parseError.errorString()
                    );

                reply->deleteLater();
                return;
            }

            const QJsonObject root =
                document.object();

            // 分析方法和模式。
            m_analysisMethod =
                root.value("method").toString();

            m_analysisSystemMode =
                root.value(
                        "systemMode"
                        ).toString();

            m_analysisReason =
                root.value("reason").toString();

            emit analysisMetaChanged();

            // 系统是否可调度。
            m_analysisSchedulable =
                root.value(
                        "schedulable"
                        ).toBool(false);

            emit analysisSchedulableChanged();

            // 每个任务的响应时间分析结果。
            m_analysisResults.clear();

            const QJsonArray resultArray =
                root.value("results").toArray();

            for (const QJsonValue &value :
                 resultArray) {

                if (value.isObject()) {
                    m_analysisResults.append(
                        value.toObject()
                            .toVariantMap()
                        );
                }
            }

            emit analysisResultsChanged();

            emit analysisFinished(
                true,
                QStringLiteral(
                    "Response-time analysis completed."
                    )
                );

            reply->deleteLater();
        }
        );
}
