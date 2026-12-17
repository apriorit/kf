#pragma once

namespace kf
{
    //////////////////////////////////////////////////////////////////////////
    // RundownProtection - wrapper around EX_RUNDOWN_REF
    // https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/run-down-protection
    //
    // Usage:
    //   Accessor:  if (std::unique_lock lock{ m_rundown, std::try_to_lock }) { /* use the object */ }
    //   Owner:     m_rundown.waitForRelease(); /* now safe to destroy the object */
    //
    // There is intentionally no lock(): acquiring run-down protection never blocks and
    // can fail, so only try_lock() semantics are meaningful.

    class RundownProtection
    {
    public:
        _IRQL_requires_max_(DISPATCH_LEVEL)
        RundownProtection()
        {
            ExInitializeRundownProtection(&m_rundownRef);
        }

        RundownProtection(const RundownProtection&) = delete;
        RundownProtection& operator=(const RundownProtection&) = delete;

        operator PEX_RUNDOWN_REF()
        {
            return &m_rundownRef;
        }

        // Returns false if the run-down has already started.
        _IRQL_requires_max_(DISPATCH_LEVEL)
        [[nodiscard]] bool acquire(_In_ ULONG count = 1)
        {
            return !!ExAcquireRundownProtectionEx(&m_rundownRef, count);
        }

        _IRQL_requires_max_(DISPATCH_LEVEL)
        void release(_In_ ULONG count = 1)
        {
            ExReleaseRundownProtectionEx(&m_rundownRef, count);
        }

        // Blocks new acquisitions and waits until all outstanding ones are released.
        _IRQL_requires_max_(APC_LEVEL)
        void waitForRelease()
        {
            ExWaitForRundownProtectionRelease(&m_rundownRef);
        }

        // Marks the run-down as completed (optional, after waitForRelease).
        _IRQL_requires_max_(DISPATCH_LEVEL)
        void completed()
        {
            ExRundownCompleted(&m_rundownRef);
        }

        // Makes the object usable again after a completed run-down.
        _IRQL_requires_max_(DISPATCH_LEVEL)
        void reInitialize()
        {
            ExReInitializeRundownProtection(&m_rundownRef);
        }

        // For std::unique_lock with std::try_to_lock
        _IRQL_requires_max_(DISPATCH_LEVEL)
        [[nodiscard]] bool try_lock()
        {
            return acquire();
        }

        _IRQL_requires_max_(DISPATCH_LEVEL)
        void unlock()
        {
            release();
        }

    private:
        EX_RUNDOWN_REF m_rundownRef;
    };
}
