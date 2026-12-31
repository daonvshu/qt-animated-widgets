#pragma once

#include "styledocument.h"

#include <QObject>

namespace animatedwidgets {
class ThemeCodecContext;
}

class StyleDocumentSession : public QObject {
    Q_OBJECT

public:
    explicit StyleDocumentSession(QObject* parent = nullptr);

    const StyleDocument& document() const;
    void updateContent(const StyleDocument& content);

    void newDocument();
    bool open(const QString& filePath, QString& errorMessage,
              const animatedwidgets::ThemeCodecContext* context = nullptr);
    // Writes the current content to filePath and stores that path in the document.
    bool saveTo(const QString& filePath, QString& errorMessage);
    // Writes the current content to the document file; fails when it has no file.
    bool save(QString& errorMessage);

signals:
    void metadataChanged();

private:
    void markModified();

    StyleDocument m_document;
};
