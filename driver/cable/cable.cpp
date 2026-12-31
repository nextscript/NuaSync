#include "definitions.h"
#include "cable.h"

#pragma code_seg()

CCable* CCable::Create()
{
    CCable* c = static_cast<CCable*>(ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(CCable), NUASYNC_CABLE_TAG));
    if (!c) return NULL;                                // memory is zero-initialised by ExAllocatePool2
    c->m_Ref = 1;
    KeInitializeSpinLock(&c->m_Lock);
    if (!c->m_Ring.Init(c->m_Storage, NUASYNC_RING_FRAMES, NUASYNC_FRAME_BYTES, NUASYNC_TARGET_FRAMES))
    {
        ExFreePoolWithTag(c, NUASYNC_CABLE_TAG);
        return NULL;
    }
    return c;
}

void CCable::Release()
{
    if (InterlockedDecrement(&m_Ref) == 0) ExFreePoolWithTag(this, NUASYNC_CABLE_TAG);
}

void CCable::StreamRunning(BOOLEAN Capture, BOOLEAN Running)
{
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    if (Capture) m_Ring.SetCapturing(Running != FALSE);
    else         m_Ring.SetRendering(Running != FALSE);
    KeReleaseSpinLock(&m_Lock, irql);
}

void CCable::SetProtected(BOOLEAN Protected)
{
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    m_Ring.SetProtected(Protected != FALSE);
    KeReleaseSpinLock(&m_Lock, irql);
}

void CCable::Write(const BYTE* Data, ULONG Frames)
{
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    m_Ring.Write(Data, Frames);
    KeReleaseSpinLock(&m_Lock, irql);
}

void CCable::Read(BYTE* Data, ULONG Frames)
{
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    m_Ring.Read(Data, Frames);
    KeReleaseSpinLock(&m_Lock, irql);
}
