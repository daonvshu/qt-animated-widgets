#include "styledocumentsession.h"

#include "../utils/styledocumentcodec.h"

#include <QFileInfo>

#include <utility>

StyleDocumentSession::StyleDocumentSession(QObject* parent)
    : QObject(parent)
{
}

const StyleDocument& StyleDocumentSession::document() const {
    return m_document;
}

void StyleDocumentSession::updateContent(const StyleDocument& content) {
    StyleDocument updated = m_document;
    updated.items = content.items;
    updated.resources = content.resources;
    updated.previewBackground = content.previewBackground;
    updated.projectTheme = content.projectTheme;
    updated.themeDraft = content.themeDraft;
    if (StyleDocumentCodec::toJson(updated) == StyleDocumentCodec::toJson(m_document))
        return;

    m_document = std::move(updated);
    markModified();
}

void StyleDocumentSession::newDocument() {
    m_document = StyleDocument();
    emit metadataChanged();
}

bool StyleDocumentSession::open(const QString& filePath, QString& errorMessage,
                                const animatedwidgets::ThemeCodecContext* context) {
    StyleDocument loaded;
    if (!StyleDocumentCodec::readFile(filePath, loaded, errorMessage, context))
        return false;

    m_document = loaded;
    emit metadataChanged();
    return true;
}

bool StyleDocumentSession::saveTo(const QString& filePath, QString& errorMessage) {
    StyleDocument saved = m_document;
    saved.name = QFileInfo(filePath).completeBaseName().trimmed();
    if (saved.name.isEmpty())
        saved.name = QStringLiteral("Untitled");
    if (!StyleDocumentCodec::writeFile(filePath, saved, errorMessage))
        return false;

    m_document.name = saved.name;
    m_document.filePath = filePath;
    m_document.modified = false;
    emit metadataChanged();
    return true;
}

bool StyleDocumentSession::save(QString& errorMessage) {
    if (m_document.filePath.isEmpty()) {
        errorMessage = QStringLiteral("The document has no file yet.");
        return false;
    }
    return saveTo(m_document.filePath, errorMessage);
}

void StyleDocumentSession::markModified() {
    m_document.modified = true;
    emit metadataChanged();
}
