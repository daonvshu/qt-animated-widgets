#include "stylesheetpopup.h"

#include "../themes/stylethemescope.h"
#include "animatedwidgets/scrollbars/scrollbar.h"

#include <QApplication>
#include <QMouseEvent>
#include <QWindow>

#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
#include <Qsci/qscilexercss.h>
#include <Qsci/qsciscintilla.h>
#else
#include <QTextEdit>
#endif

StyleSheetPopup::StyleSheetPopup(const QString& styleName, const QString& styleSheet, QWidget* parent)
    : StylePopupDialog(parent)
{
    ui.setupUi(this);
    setWindowTitle(tr("Widget style sheet"));
    ui.styleNameLabel->setText(styleName);
    ui.titleLabel->installEventFilter(this);
    createEditor(styleSheet);
}

bool StyleSheetPopup::eventFilter(QObject* watched, QEvent* event) {
    if (watched != ui.titleLabel)
        return StylePopupDialog::eventFilter(watched, event);

    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick: {
        const auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() != Qt::LeftButton)
            break;

        stopShowAnimation();
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
        if (QWindow* handle = windowHandle(); handle && handle->startSystemMove())
            return true;
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        m_dragOffset = mouse->globalPosition().toPoint() - frameGeometry().topLeft();
#else
        m_dragOffset = mouse->globalPos() - frameGeometry().topLeft();
#endif
        m_dragging = true;
        return true;
    }
    case QEvent::MouseMove: {
        const auto* mouse = static_cast<QMouseEvent*>(event);
        if (!m_dragging || !(mouse->buttons() & Qt::LeftButton))
            break;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        move(mouse->globalPosition().toPoint() - m_dragOffset);
#else
        move(mouse->globalPos() - m_dragOffset);
#endif
        return true;
    }
    case QEvent::MouseButtonRelease:
        if (m_dragging && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
            m_dragging = false;
            return true;
        }
        break;
    case QEvent::UngrabMouse:
    case QEvent::Hide:
        m_dragging = false;
        break;
    default:
        break;
    }
    return StylePopupDialog::eventFilter(watched, event);
}

void StyleSheetPopup::createEditor(const QString& styleSheet) {
    const QFont font = QApplication::font();
#ifdef ANIMATEDWIDGETS_STYLEEDITOR_HAS_QSCINTILLA
    auto* editor = new QsciScintilla(ui.editorFrame);
    editor->replaceVerticalScrollBar(new animatedwidgets::ScrollBar(Qt::Vertical, editor));
    editor->replaceHorizontalScrollBar(new animatedwidgets::ScrollBar(Qt::Horizontal, editor));

    auto* lexer = new QsciLexerCSS(editor);
    const auto* theme = parentWidget() ? parentWidget()->findChild<StyleThemeScope*>() : nullptr;
    const QColor paper = theme ? theme->canvas() : palette().color(QPalette::Base);
    const QColor text = theme ? theme->text() : palette().color(QPalette::Text);
    const QColor muted = theme ? theme->mutedText() : text;
    const bool dark = paper.lightness() < 128;

    lexer->setDefaultFont(font);
    lexer->setFont(font);
    lexer->setDefaultPaper(paper);
    lexer->setPaper(paper);
    lexer->setColor(text);
    for (int style : {QsciLexerCSS::Tag, QsciLexerCSS::ClassSelector, QsciLexerCSS::IDSelector,
                      QsciLexerCSS::PseudoClass, QsciLexerCSS::UnknownPseudoClass, QsciLexerCSS::PseudoElement})
        lexer->setColor(QColor(dark ? "#aab3ff" : "#3349ad"), style);
    for (int style : {QsciLexerCSS::CSS1Property, QsciLexerCSS::CSS2Property, QsciLexerCSS::CSS3Property, QsciLexerCSS::UnknownProperty})
        lexer->setColor(QColor(dark ? "#87cef2" : "#155c82"), style);
    for (int style : {QsciLexerCSS::Value, QsciLexerCSS::DoubleQuotedString, QsciLexerCSS::SingleQuotedString})
        lexer->setColor(QColor(dark ? "#9ddda7" : "#27623b"), style);
    lexer->setColor(muted, QsciLexerCSS::Comment);

    editor->setLexer(lexer);
    editor->setUtf8(true);
    editor->setAutoIndent(true);
    editor->setIndentationsUseTabs(false);
    editor->setTabWidth(4);
    editor->setTabIndents(true);
    editor->setMarginsFont(font);
    editor->setMarginLineNumbers(0, true);
    editor->setMarginWidth(0, QStringLiteral("00000"));
    editor->setMarginsBackgroundColor(paper);
    editor->setMarginsForegroundColor(muted);
    editor->setCaretForegroundColor(text);
    if (theme)
        editor->setSelectionBackgroundColor(theme->selection());
    editor->setText(styleSheet);
    connect(editor, &QsciScintilla::textChanged, this, [this, editor] {
        emit styleSheetEdited(editor->text());
    });
#else
    auto* editor = new QTextEdit(ui.editorFrame);
    animatedwidgets::ScrollBar::installOn(*editor);
    editor->setFont(font);
    editor->setAcceptRichText(false);
    editor->setPlainText(styleSheet);
    connect(editor, &QTextEdit::textChanged, this, [this, editor] {
        emit styleSheetEdited(editor->toPlainText());
    });
#endif
    editor->setObjectName(QStringLiteral("styleSheetEdit"));
    editor->setFrameShape(QFrame::NoFrame);
    editor->setAccessibleName(tr("Qt style sheet"));
    ui.editorLayout->addWidget(editor);
    setFocusProxy(editor);

    connect(this, &StylePopupDialog::closeRequested, editor, [editor] { editor->setReadOnly(true); });
}

void StyleSheetPopup::blockInputOnClose() {
    // Keep the editor palette active while the window fades out.
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void StyleSheetPopup::on_closeButton_clicked() {
    finish(0);
}
