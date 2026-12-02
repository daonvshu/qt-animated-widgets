#pragma once

#include <QWidget>

class StyleThemeScope;

#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
class QsciScintilla;
#else
class QPlainTextEdit;
#endif

class StyleCodeView : public QWidget {
    Q_OBJECT

public:
    enum class Language { Cpp, Css };

    StyleCodeView(Language language, QWidget* parent);

    QString text() const;
    void setText(const QString& text);
    void setThemeColors(const StyleThemeScope& theme);

private:
#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
    QsciScintilla* m_editor;
#else
    QPlainTextEdit* m_editor;
#endif
};
