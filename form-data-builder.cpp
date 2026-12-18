#include <QCoreApplication>
#include <QFile>
#include <QFormDataBuilder>
#include <QHttpMultiPart>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTextStream>

#include <memory>

using namespace Qt::StringLiterals;

// 受け取った HTTP リクエストを 1 つ、そのまま標準出力に出すサーバー。
class RequestPrinter : public QTcpServer
{
public:
    RequestPrinter()
    {
        connect(this, &QTcpServer::newConnection, this, [this] {
            QTcpSocket *socket = nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                m_request += socket->readAll();
                const qsizetype headerEnd = m_request.indexOf("\r\n\r\n");
                if (headerEnd < 0)
                    return;
                static const QByteArray lengthKey = "content-length: ";
                const qsizetype lengthPos = m_request.toLower().indexOf(lengthKey);
                const qsizetype bodyLength = lengthPos < 0
                        ? 0
                        : m_request.mid(lengthPos + lengthKey.size()).trimmed().split('\r').first().toLongLong();
                if (m_request.size() < headerEnd + 4 + bodyLength)
                    return;
                print(headerEnd);
                m_request.clear();
                socket->write("HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                socket->disconnectFromHost();
            });
        });
    }

private:
    void print(qsizetype headerEnd) const
    {
        QTextStream out(stdout);
        const QList<QByteArray> headerLines = m_request.left(headerEnd).split('\n');
        out << headerLines.first().trimmed() << '\n';
        for (const QByteArray &line : headerLines) {
            if (line.toLower().startsWith("content-type:"))
                out << line.trimmed() << '\n';
        }
        out << '\n' << m_request.mid(headerEnd + 4) << '\n';
    }

    QByteArray m_request;
};

static void waitFor(QNetworkReply *reply)
{
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    if (reply->error() != QNetworkReply::NoError)
        qWarning() << "error:" << reply->errorString();
    reply->deleteLater();
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    RequestPrinter server;
    if (!server.listen(QHostAddress::LocalHost))
        return 1;
    const QUrl url(u"http://127.0.0.1:%1/upload"_s.arg(server.serverPort()));

    QTemporaryDir dir;
    const QString memoPath = dir.filePath(u"メモ.txt"_s);
    {
        QFile memo(memoPath);
        if (!memo.open(QIODevice::WriteOnly))
            return 1;
        memo.write("ツリーの飾りを買う");
    }

    QNetworkAccessManager manager;
    QTextStream out(stdout);

    out << "=== QFormDataBuilder ===\n" << Qt::flush;
    {
        QFile memo(memoPath);
        if (!memo.open(QIODevice::ReadOnly))
            return 1;

        QFormDataBuilder builder;
        builder.part("title").setBody("Qt Advent Calendar");
        builder.part("memo").setBody(memo.readAll(), u"メモ.txt"_s);
        std::unique_ptr<QHttpMultiPart> multiPart = builder.buildMultiPart();

        QNetworkReply *reply = manager.post(QNetworkRequest(url), multiPart.get());
        multiPart.release()->setParent(reply); // multiPart は送信が終わるまで要るので、reply と一緒に壊す
        waitFor(reply);
    }

    out << "=== QHttpMultiPart だけで書いた場合 ===\n" << Qt::flush;
    {
        QFile memo(memoPath);
        if (!memo.open(QIODevice::ReadOnly))
            return 1;

        QHttpMultiPart multiPart(QHttpMultiPart::FormDataType);

        QHttpPart titlePart;
        titlePart.setHeader(QNetworkRequest::ContentDispositionHeader,
                            u"form-data; name=\"title\""_s);
        titlePart.setBody("Qt Advent Calendar");
        multiPart.append(titlePart);

        QHttpPart memoPart;
        memoPart.setHeader(QNetworkRequest::ContentTypeHeader, u"text/plain"_s);
        memoPart.setHeader(QNetworkRequest::ContentDispositionHeader,
                           u"form-data; name=\"memo\"; filename=\"メモ.txt\""_s);
        memoPart.setBody(memo.readAll());
        multiPart.append(memoPart);

        waitFor(manager.post(QNetworkRequest(url), &multiPart));
    }

    out << "=== ファイル名の書き方を変える (StrictRfc7578) ===\n" << Qt::flush;
    {
        QFormDataBuilder builder;
        builder.part("memo").setBody("ツリーの飾りを買う", u"メモ.txt"_s, "text/plain");
        std::unique_ptr<QHttpMultiPart> multiPart =
                builder.buildMultiPart(QFormDataBuilder::Option::StrictRfc7578);

        waitFor(manager.post(QNetworkRequest(url), multiPart.get()));
    }
    return 0;
}
