#include "animatedwidgets/theme/internal/nativestylesheetcontroller.h"

namespace animatedwidgets {

bool NativeStyleSheetController::isTakingOver() const {
    return m_takingOver;
}

const QString& NativeStyleSheetController::baseline() const {
    return m_originalBaseline;
}

const QString& NativeStyleSheetController::managedSegment() const {
    return m_managedSegment;
}

NativeStyleSheetPolicy NativeStyleSheetController::activePolicy() const {
    return m_activePolicy;
}

QString NativeStyleSheetController::combineBaselineAndManaged(const QString& baseline, const QString& managed) {
    if (managed.isEmpty())
        return baseline;
    if (baseline.isEmpty())
        return managed;
    if (baseline.endsWith(QLatin1Char('\n')))
        return baseline + managed;
    return baseline + QLatin1Char('\n') + managed;
}

void NativeStyleSheetController::resetState() {
    m_takingOver = false;
    m_originalBaseline.clear();
    m_lastWrittenFull.clear();
    m_managedSegment.clear();
    m_activePolicy = NativeStyleSheetPolicy::Preserve;
}

bool NativeStyleSheetController::apply(NativeStyleSheetPolicy policy, const QString& managedSegment,
                                       const QString& actualCurrent, const Writer& writer,
                                       QString* conflictOut) {
    if (m_takingOver && actualCurrent != m_lastWrittenFull) {
        // External code modified the stylesheet; stop takeover and preserve the live business value.
        resetState();
        if (conflictOut) {
            *conflictOut = QStringLiteral(
                "External styleSheet() modification detected; preserving current value and ending managed takeover");
        }
        return false;
    }

    if (policy == NativeStyleSheetPolicy::Preserve) {
        if (!m_takingOver)
            return true;

        const QString restored = m_originalBaseline;
        resetState();
        if (writer && actualCurrent != restored)
            writer(restored);
        return true;
    }

    if (!m_takingOver) {
        m_originalBaseline = actualCurrent;
        m_takingOver = true;
    }

    const QString nextFull = policy == NativeStyleSheetPolicy::Replace
        ? managedSegment
        : combineBaselineAndManaged(m_originalBaseline, managedSegment);

    m_managedSegment = managedSegment;
    m_lastWrittenFull = nextFull;
    m_activePolicy = policy;

    if (writer && actualCurrent != nextFull)
        writer(nextFull);
    return true;
}

bool NativeStyleSheetController::release(const QString& actualCurrent, const Writer& writer,
                                         QString* conflictOut) {
    return apply(NativeStyleSheetPolicy::Preserve, QString(), actualCurrent, writer, conflictOut);
}

} // namespace animatedwidgets
