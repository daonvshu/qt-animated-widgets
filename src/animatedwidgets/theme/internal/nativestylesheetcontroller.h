#pragma once

#include "animatedwidgets/theme/nativestylesheetpolicy.h"

#include <QString>

#include <functional>

namespace animatedwidgets {

// Tracks baseline, last-written full stylesheet, and managed segment to implement R4 policy transitions
// and detect external stylesheet modifications without overwriting business styles.
class NativeStyleSheetController {
public:
    using Writer = std::function<void(const QString&)>;

    bool isTakingOver() const;
    const QString& baseline() const;
    const QString& managedSegment() const;
    NativeStyleSheetPolicy activePolicy() const;

    bool apply(NativeStyleSheetPolicy policy, const QString& managedSegment,
               const QString& actualCurrent, const Writer& writer,
               QString* conflictOut = nullptr);
    bool release(const QString& actualCurrent, const Writer& writer,
                 QString* conflictOut = nullptr);

private:
    static QString combineBaselineAndManaged(const QString& baseline, const QString& managed);
    void resetState();

    bool m_takingOver = false;
    QString m_originalBaseline;
    QString m_lastWrittenFull;
    QString m_managedSegment;
    NativeStyleSheetPolicy m_activePolicy = NativeStyleSheetPolicy::Preserve;
};

} // namespace animatedwidgets
