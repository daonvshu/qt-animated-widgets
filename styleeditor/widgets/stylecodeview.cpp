#include "stylecodeview.h"

#include "../themes/stylethemescope.h"
#include "animatedwidgets/scrollbars/scrollbar.h"

#include <QApplication>
#include <QPalette>
#include <QVBoxLayout>

#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
#include <Qsci/qscilexercpp.h>
#include <Qsci/qscilexercss.h>
#include <Qsci/qsciscintilla.h>
#else
#include <QPlainTextEdit>
#endif

StyleCodeView::StyleCodeView(Language language, QWidget* parent)
    : QWidget(parent)
#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
    , m_editor(new QsciScintilla(this))
#else
    , m_editor(new QPlainTextEdit(this))
#endif
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_editor);

    const QFont font = QApplication::font();
    m_editor->setAccessibleName(language == Language::Cpp ? tr("Generated C++") : tr("Generated Qt style sheet"));
    m_editor->setFrameShape(QFrame::NoFrame);
    m_editor->setReadOnly(true);
    setFocusProxy(m_editor);

#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
    QsciLexer* lexer = language == Language::Cpp
        ? static_cast<QsciLexer*>(new QsciLexerCPP(m_editor))
        : static_cast<QsciLexer*>(new QsciLexerCSS(m_editor));
    lexer->setDefaultFont(font);
    lexer->setFont(font);
    m_editor->setLexer(lexer);
    m_editor->setUtf8(true);
    m_editor->setMarginsFont(font);
    m_editor->setMarginLineNumbers(0, true);
    m_editor->setMarginWidth(0, QStringLiteral("0000"));
    m_editor->setScrollWidthTracking(true);
    m_editor->replaceVerticalScrollBar(new animatedwidgets::ScrollBar(Qt::Vertical, m_editor));
    m_editor->replaceHorizontalScrollBar(new animatedwidgets::ScrollBar(Qt::Horizontal, m_editor));
#else
    m_editor->setFont(font);
    m_editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    animatedwidgets::ScrollBar::installOn(*m_editor);
#endif
}

QString StyleCodeView::text() const {
#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
    return m_editor->text();
#else
    return m_editor->toPlainText();
#endif
}

void StyleCodeView::setText(const QString& text) {
    if (this->text() == text)
        return;
#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
    m_editor->setText(text);
#else
    m_editor->setPlainText(text);
#endif
}

void StyleCodeView::setThemeColors(const StyleThemeScope& theme) {
#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
    const bool dark = theme.canvas().lightness() < 128;
    const QColor keyword(dark ? "#aab3ff" : "#3349ad");
    const QColor property(dark ? "#87cef2" : "#155c82");
    const QColor literal(dark ? "#9ddda7" : "#27623b");
    const QColor comment = dark ? theme.mutedText() : QColor(QStringLiteral("#5c687b"));

    auto* lexer = m_editor->lexer();
    lexer->setDefaultPaper(theme.canvas());
    lexer->setDefaultColor(theme.text());
    lexer->setPaper(theme.canvas());
    lexer->setColor(theme.text());
    if (qobject_cast<QsciLexerCPP*>(lexer)) {
        lexer->setColor(keyword, QsciLexerCPP::Keyword);
        lexer->setColor(property, QsciLexerCPP::PreProcessor);
        for (int style : {QsciLexerCPP::Number, QsciLexerCPP::DoubleQuotedString, QsciLexerCPP::SingleQuotedString, QsciLexerCPP::RawString})
            lexer->setColor(literal, style);
        for (int style : {QsciLexerCPP::Comment, QsciLexerCPP::CommentLine, QsciLexerCPP::CommentDoc, QsciLexerCPP::CommentLineDoc})
            lexer->setColor(comment, style);
    } else {
        for (int style : {QsciLexerCSS::Tag, QsciLexerCSS::ClassSelector, QsciLexerCSS::IDSelector, QsciLexerCSS::PseudoClass,
                          QsciLexerCSS::UnknownPseudoClass, QsciLexerCSS::PseudoElement})
            lexer->setColor(keyword, style);
        for (int style : {QsciLexerCSS::CSS1Property, QsciLexerCSS::CSS2Property, QsciLexerCSS::CSS3Property, QsciLexerCSS::UnknownProperty})
            lexer->setColor(property, style);
        for (int style : {QsciLexerCSS::Value, QsciLexerCSS::DoubleQuotedString, QsciLexerCSS::SingleQuotedString})
            lexer->setColor(literal, style);
        lexer->setColor(comment, QsciLexerCSS::Comment);
    }

    m_editor->setMarginsBackgroundColor(theme.canvas());
    m_editor->setMarginsForegroundColor(comment);
    m_editor->setCaretForegroundColor(theme.text());
    m_editor->setSelectionBackgroundColor(theme.selection());
#else
    QPalette palette = m_editor->palette();
    palette.setColor(QPalette::Base, theme.canvas());
    palette.setColor(QPalette::Text, theme.text());
    palette.setColor(QPalette::Highlight, theme.selection());
    palette.setColor(QPalette::HighlightedText, theme.text());
    m_editor->setPalette(palette);
#endif
}
