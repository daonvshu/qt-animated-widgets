#pragma once

#include "../document/styleeditoritem.h"
#include "../document/styleresourceentry.h"

#include <QObject>
#include <QPointer>
#include <QSize>
#include <QSizePolicy>
#include <memory>

class StylePluginRegistry;
class StylePreviewCanvas;
class StylePreviewChannel;
class QWindow;

class StylePreviewWorker : public QObject {
    Q_OBJECT

public:
    explicit StylePreviewWorker(QObject* parent = nullptr);
    StylePreviewWorker(const QString& serverName, const QString& token);
    ~StylePreviewWorker() override;

    StylePreviewCanvas* previewCanvas() const;
    QWidget* previewWidget() const;
    QJsonObject processPreviewRequest(const QJsonObject& message);

private:
    void receive(const QJsonObject& message);
    void attachWindow(const QJsonObject& message);
    void resizeCanvas(const QJsonObject& message);
    void updatePreview(const QJsonObject& message);
    void clearPreview();
    bool createPreview(const QJsonObject& data);
    bool updateResources(const QJsonObject& data);
    static QJsonObject makeErrorReply(const QJsonObject& request, const QString& error);
    void sendError(const QJsonObject& request, const QString& error);

    std::unique_ptr<QWindow> m_hostWindow;
    std::unique_ptr<StylePreviewCanvas> m_canvas;
    std::unique_ptr<StylePluginRegistry> m_plugins;
    StylePreviewChannel* m_channel = nullptr;
    QPointer<QWidget> m_preview;
    QSizePolicy m_defaultSizePolicy;
    QSize m_defaultMinimumSize;
    QSize m_defaultMaximumSize;
    StyleEditorItem m_item;
    StyleResourceSettings m_resources;
    QList<StyleResourceEntry> m_resourceEntries;
    QJsonObject m_resourceData;
};
