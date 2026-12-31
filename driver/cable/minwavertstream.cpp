/*++
WaveRT stream of a NuaSync cable.
Derived from the SimpleAudioSample stream class, Copyright (c) Microsoft Corporation, MS-PL.
See minwavertstream.h for the list of changes.
--*/
#include "definitions.h"
#include <limits.h>
#include <ks.h>
#include "endpoints.h"
#include "minwavert.h"
#include "minwavertstream.h"

#define MINWAVERTSTREAM_POOLTAG 'SRWM'
#define NUASYNC_MAX_BUFFER_FRAMES (NUASYNC_SAMPLE_RATE * 2)      // 2 s

#pragma warning (disable : 4127)

//=============================================================================
#pragma code_seg("PAGE")
CMiniportWaveRTStream::~CMiniportWaveRTStream(void)
{
    PAGED_CODE();

    // First make sure that no timer callback can touch the object any more.
    if (m_pTimer)
    {
        ExDeleteTimer(m_pTimer, TRUE, TRUE, NULL);
        m_pTimer = NULL;
    }

    while (m_NotificationList.Flink && !IsListEmpty(&m_NotificationList))
    {
        PLIST_ENTRY le = RemoveHeadList(&m_NotificationList);
        ExFreePoolWithTag(CONTAINING_RECORD(le, NotificationListEntry, ListEntry), MINWAVERTSTREAM_POOLTAG);
    }

    if (m_pCable)
    {
        if (m_bUnregisterStream)
        {
            m_pCable->StreamRunning(m_bCapture, FALSE);
        }
        m_pCable->Release();
        m_pCable = NULL;
    }

    if (m_pMiniport)
    {
        if (m_bUnregisterStream)
        {
            m_pMiniport->StreamClosed(m_ulPin, this);
            m_bUnregisterStream = FALSE;
        }
        m_pMiniport->Release();
        m_pMiniport = NULL;
    }
}

//=============================================================================
#pragma code_seg("PAGE")
NTSTATUS CMiniportWaveRTStream::Init
(
    _In_ PCMiniportWaveRT           Miniport_,
    _In_ PPORTWAVERTSTREAM          PortStream_,
    _In_ ULONG                      Pin_,
    _In_ BOOLEAN                    Capture_,
    _In_ PKSDATAFORMAT              DataFormat_,
    _In_ GUID                       SignalProcessingMode
)
{
    PAGED_CODE();

    m_pMiniport = NULL;
    m_pPortStream = PortStream_;
    m_pCable = NULL;
    m_pTimer = NULL;
    m_ulPin = Pin_;
    m_bCapture = Capture_;
    m_bUnregisterStream = FALSE;
    m_ulContentId = 0;
    m_SignalProcessingMode = SignalProcessingMode;
    KeInitializeSpinLock(&m_Lock);
    InitializeListHead(&m_NotificationList);
    m_KsState = KSSTATE_STOP;
    m_pDmaBuffer = NULL;
    m_ulBufferFrames = 0;
    m_ulNotificationsPerBuffer = 0;
    m_ulPacketFrames = 0;
    m_ullRunStartQpc = 0;
    m_ullRunStartFrames = 0;
    m_ullFrames = 0;
    m_ullPacketCounter = 0;
    m_ulLastOsReadPacket = ULONG_MAX;

    LARGE_INTEGER frequency;
    KeQueryPerformanceCounter(&frequency);
    m_ullQpcFrequency = (ULONGLONG)frequency.QuadPart;

    // IsFormatSupported() has already checked the format; the FIFO relies on it, so check again.
    PWAVEFORMATEX pWfEx = GetWaveFormatEx(DataFormat_);
    if (!pWfEx || pWfEx->nBlockAlign != NUASYNC_FRAME_BYTES || pWfEx->nSamplesPerSec != NUASYNC_SAMPLE_RATE)
    {
        return STATUS_NOT_SUPPORTED;
    }

    if (!Miniport_)
    {
        return STATUS_INVALID_PARAMETER;
    }
    m_pMiniport = Miniport_;
    m_pMiniport->AddRef();

    m_pCable = m_pMiniport->GetAdapterCommObj()->GetCable();     // returns a reference
    if (!m_pCable)
    {
        return STATUS_DEVICE_NOT_READY;
    }

    m_pTimer = ExAllocateTimer(TimerNotifyRT, this, EX_TIMER_HIGH_RESOLUTION);
    if (!m_pTimer)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS ntStatus = m_pMiniport->StreamCreated(m_ulPin, this);
    if (NT_SUCCESS(ntStatus))
    {
        m_bUnregisterStream = TRUE;
        if (!m_bCapture)
        {
            m_pCable->SetProtected(FALSE);
        }
    }
    return ntStatus;
}

//=============================================================================
#pragma code_seg("PAGE")
STDMETHODIMP_(NTSTATUS) CMiniportWaveRTStream::NonDelegatingQueryInterface(_In_ REFIID Interface, _COM_Outptr_ PVOID* Object)
{
    PAGED_CODE();
    ASSERT(Object);

    if (IsEqualGUIDAligned(Interface, IID_IUnknown))
    {
        *Object = PVOID(PUNKNOWN(PMINIPORTWAVERTSTREAM(this)));
    }
    else if (IsEqualGUIDAligned(Interface, IID_IMiniportWaveRTStream))
    {
        *Object = PVOID(PMINIPORTWAVERTSTREAM(this));
    }
    else if (IsEqualGUIDAligned(Interface, IID_IMiniportWaveRTStreamNotification))
    {
        *Object = PVOID(PMINIPORTWAVERTSTREAMNOTIFICATION(this));
    }
    else if (IsEqualGUIDAligned(Interface, IID_IMiniportWaveRTInputStream) && m_bCapture)
    {
        *Object = PVOID(PMINIPORTWAVERTINPUTSTREAM(this));
    }
    else if (IsEqualGUIDAligned(Interface, IID_IMiniportWaveRTOutputStream) && !m_bCapture)
    {
        *Object = PVOID(PMINIPORTWAVERTOUTPUTSTREAM(this));
    }
    else if (IsEqualGUIDAligned(Interface, IID_IDrmAudioStream))
    {
        *Object = (PVOID)(IDrmAudioStream*)this;
    }
    else
    {
        *Object = NULL;
        return STATUS_INVALID_PARAMETER;
    }

    PUNKNOWN(*Object)->AddRef();
    return STATUS_SUCCESS;
}

//=============================================================================
// Buffer management. The state change that publishes or withdraws the buffer happens under the
// spin lock, therefore these functions must not be pageable.
//=============================================================================
#pragma code_seg()
NTSTATUS CMiniportWaveRTStream::AllocateBuffer
(
    _In_ ULONG Size, _In_ ULONG Notifications, _Out_ PMDL* Mdl, _Out_ ULONG* ActualSize,
    _Out_ ULONG* Offset, _Out_ MEMORY_CACHING_TYPE* CacheType
)
{
    *Mdl = NULL; *ActualSize = 0; *Offset = 0; *CacheType = MmCached;

    // Whole frames, and whole frames per packet.
    const ULONG packets = Notifications ? Notifications : 1;
    if (packets > NUASYNC_MAX_BUFFER_FRAMES) return STATUS_INVALID_PARAMETER;
    ULONG frames = Size / NUASYNC_FRAME_BYTES;
    frames -= frames % packets;
    if (frames == 0 || frames > NUASYNC_MAX_BUFFER_FRAMES) return STATUS_INVALID_PARAMETER;
    const ULONG bytes = frames * NUASYNC_FRAME_BYTES;

    PHYSICAL_ADDRESS highAddress;
    highAddress.HighPart = 0;
    highAddress.LowPart = MAXULONG;
    PMDL mdl = m_pPortStream->AllocatePagesForMdl(highAddress, bytes);
    if (!mdl) return STATUS_INSUFFICIENT_RESOURCES;
    if (MmGetMdlByteCount(mdl) < bytes)                  // the call may return fewer pages
    {
        m_pPortStream->FreePagesFromMdl(mdl);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    BYTE* buffer = (BYTE*)m_pPortStream->MapAllocatedPages(mdl, MmCached);
    if (!buffer)
    {
        m_pPortStream->FreePagesFromMdl(mdl);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(buffer, bytes);

    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    m_pDmaBuffer = buffer;
    m_ulBufferFrames = frames;
    m_ulNotificationsPerBuffer = Notifications;
    m_ulPacketFrames = Notifications ? frames / Notifications : 0;
    KeReleaseSpinLock(&m_Lock, irql);

    *Mdl = mdl;
    *ActualSize = bytes;
    return STATUS_SUCCESS;
}

#pragma code_seg()
VOID CMiniportWaveRTStream::FreeBuffer(_In_opt_ PMDL Mdl)
{
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    BYTE* buffer = m_pDmaBuffer;
    m_pDmaBuffer = NULL;
    m_ulBufferFrames = 0;
    m_ulNotificationsPerBuffer = 0;
    m_ulPacketFrames = 0;
    KeReleaseSpinLock(&m_Lock, irql);

    if (Mdl)
    {
        if (buffer) m_pPortStream->UnmapAllocatedPages(buffer, Mdl);
        m_pPortStream->FreePagesFromMdl(Mdl);
    }
}

#pragma code_seg("PAGE")
NTSTATUS CMiniportWaveRTStream::AllocateBufferWithNotification
(
    _In_ ULONG NotificationCount_, _In_ ULONG RequestedSize_, _Out_ PMDL* AudioBufferMdl_,
    _Out_ ULONG* ActualSize_, _Out_ ULONG* OffsetFromFirstPage_, _Out_ MEMORY_CACHING_TYPE* CacheType_
)
{
    PAGED_CODE();
    if (NotificationCount_ == 0) return STATUS_INVALID_PARAMETER;
    return AllocateBuffer(RequestedSize_, NotificationCount_, AudioBufferMdl_, ActualSize_, OffsetFromFirstPage_, CacheType_);
}

#pragma code_seg("PAGE")
VOID CMiniportWaveRTStream::FreeBufferWithNotification(_In_ PMDL Mdl_, _In_ ULONG Size_)
{
    PAGED_CODE();
    UNREFERENCED_PARAMETER(Size_);
    FreeBuffer(Mdl_);
}

#pragma code_seg("PAGE")
NTSTATUS CMiniportWaveRTStream::AllocateAudioBuffer
(
    _In_ ULONG RequestedSize_, _Out_ PMDL* AudioBufferMdl_, _Out_ ULONG* ActualSize_,
    _Out_ ULONG* OffsetFromFirstPage_, _Out_ MEMORY_CACHING_TYPE* CacheType_
)
{
    PAGED_CODE();
    return AllocateBuffer(RequestedSize_, 0, AudioBufferMdl_, ActualSize_, OffsetFromFirstPage_, CacheType_);
}

#pragma code_seg("PAGE")
VOID CMiniportWaveRTStream::FreeAudioBuffer(_In_opt_ PMDL Mdl_, _In_ ULONG Size_)
{
    PAGED_CODE();
    UNREFERENCED_PARAMETER(Size_);
    FreeBuffer(Mdl_);
}

//=============================================================================
#pragma code_seg()
NTSTATUS CMiniportWaveRTStream::RegisterNotificationEvent(_In_ PKEVENT NotificationEvent_)
{
    NotificationListEntry* entry = (NotificationListEntry*)ExAllocatePool2(
        POOL_FLAG_NON_PAGED, sizeof(NotificationListEntry), MINWAVERTSTREAM_POOLTAG);
    if (!entry) return STATUS_INSUFFICIENT_RESOURCES;
    entry->NotificationEvent = NotificationEvent_;

    BOOLEAN duplicate = FALSE;
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    for (PLIST_ENTRY le = m_NotificationList.Flink; le != &m_NotificationList; le = le->Flink)
    {
        if (CONTAINING_RECORD(le, NotificationListEntry, ListEntry)->NotificationEvent == NotificationEvent_)
        {
            duplicate = TRUE;
            break;
        }
    }
    if (!duplicate) InsertTailList(&m_NotificationList, &entry->ListEntry);
    KeReleaseSpinLock(&m_Lock, irql);

    if (duplicate)
    {
        ExFreePoolWithTag(entry, MINWAVERTSTREAM_POOLTAG);
        return STATUS_UNSUCCESSFUL;
    }
    return STATUS_SUCCESS;
}

#pragma code_seg()
NTSTATUS CMiniportWaveRTStream::UnregisterNotificationEvent(_In_ PKEVENT NotificationEvent_)
{
    NotificationListEntry* found = NULL;
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    for (PLIST_ENTRY le = m_NotificationList.Flink; le != &m_NotificationList; le = le->Flink)
    {
        NotificationListEntry* entry = CONTAINING_RECORD(le, NotificationListEntry, ListEntry);
        if (entry->NotificationEvent == NotificationEvent_)
        {
            RemoveEntryList(le);
            found = entry;
            break;
        }
    }
    KeReleaseSpinLock(&m_Lock, irql);

    if (!found) return STATUS_NOT_FOUND;
    ExFreePoolWithTag(found, MINWAVERTSTREAM_POOLTAG);
    return STATUS_SUCCESS;
}

//=============================================================================
#pragma code_seg("PAGE")
NTSTATUS CMiniportWaveRTStream::GetClockRegister(_Out_ PKSRTAUDIO_HWREGISTER Register_)
{
    PAGED_CODE();
    UNREFERENCED_PARAMETER(Register_);
    return STATUS_NOT_IMPLEMENTED;
}

#pragma code_seg("PAGE")
NTSTATUS CMiniportWaveRTStream::GetPositionRegister(_Out_ PKSRTAUDIO_HWREGISTER Register_)
{
    PAGED_CODE();
    UNREFERENCED_PARAMETER(Register_);
    return STATUS_NOT_IMPLEMENTED;
}

#pragma code_seg("PAGE")
VOID CMiniportWaveRTStream::GetHWLatency(_Out_ PKSRTAUDIO_HWLATENCY Latency_)
{
    PAGED_CODE();
    Latency_->ChipsetDelay = 0;
    Latency_->CodecDelay = 0;
    Latency_->FifoSize = 0;
}

#pragma code_seg("PAGE")
NTSTATUS CMiniportWaveRTStream::SetFormat(_In_ KSDATAFORMAT* DataFormat_)
{
    PAGED_CODE();
    UNREFERENCED_PARAMETER(DataFormat_);
    return STATUS_NOT_SUPPORTED;
}

//=============================================================================
// Streaming path
//=============================================================================
#pragma code_seg()
VOID CMiniportWaveRTStream::UpdatePositionLocked(_In_ ULONGLONG Qpc)
{
    if (m_KsState != KSSTATE_RUN || !m_pDmaBuffer || !m_ulBufferFrames || Qpc < m_ullRunStartQpc) return;

    const ULONGLONG target = m_ullRunStartFrames +
        nuasync::TicksToFrames(Qpc - m_ullRunStartQpc, m_ullQpcFrequency, NUASYNC_SAMPLE_RATE);
    if (target <= m_ullFrames) return;

    ULONGLONG due = target - m_ullFrames;
    // After a long stall only one buffer length contains distinct data.
    if (due > m_ulBufferFrames)
    {
        m_ullFrames += due - m_ulBufferFrames;
        due = m_ulBufferFrames;
    }

    ULONG frames = (ULONG)due;
    ULONG offset = (ULONG)(m_ullFrames % m_ulBufferFrames);
    m_ullFrames += frames;
    while (frames)
    {
        const ULONG run = min(frames, m_ulBufferFrames - offset);
        BYTE* p = m_pDmaBuffer + offset * NUASYNC_FRAME_BYTES;
        if (m_bCapture) m_pCable->Read(p, run);
        else            m_pCable->Write(p, run);
        offset = (offset + run) % m_ulBufferFrames;
        frames -= run;
    }
}

#pragma code_seg()
void TimerNotifyRT(_In_ PEX_TIMER Timer, _In_opt_ PVOID DeferredContext)
{
    UNREFERENCED_PARAMETER(Timer);
    CMiniportWaveRTStream* s = (CMiniportWaveRTStream*)DeferredContext;
    if (!s) return;

    KIRQL irql;
    KeAcquireSpinLock(&s->m_Lock, &irql);
    if (s->m_KsState == KSSTATE_RUN)
    {
        s->UpdatePositionLocked((ULONGLONG)KeQueryPerformanceCounter(NULL).QuadPart);
        if (s->m_ulPacketFrames)
        {
            const ULONGLONG completed = s->m_ullFrames / s->m_ulPacketFrames;
            if (completed > s->m_ullPacketCounter)
            {
                s->m_ullPacketCounter = completed;
                for (PLIST_ENTRY le = s->m_NotificationList.Flink; le != &s->m_NotificationList; le = le->Flink)
                {
                    KeSetEvent(CONTAINING_RECORD(le, NotificationListEntry, ListEntry)->NotificationEvent, 0, FALSE);
                }
            }
        }
    }
    KeReleaseSpinLock(&s->m_Lock, irql);
}

#pragma code_seg()
NTSTATUS CMiniportWaveRTStream::SetState(_In_ KSSTATE State_)
{
    BOOLEAN startTimer = FALSE;
    BOOLEAN stopTimer = FALSE;
    KIRQL irql;

    KeAcquireSpinLock(&m_Lock, &irql);
    const ULONGLONG now = (ULONGLONG)KeQueryPerformanceCounter(NULL).QuadPart;
    const KSSTATE old = m_KsState;

    if (State_ == KSSTATE_RUN && old != KSSTATE_RUN)
    {
        m_ullRunStartQpc = now;
        m_ullRunStartFrames = m_ullFrames;
        m_pCable->StreamRunning(m_bCapture, TRUE);
        startTimer = TRUE;
    }
    else if (State_ != KSSTATE_RUN && old == KSSTATE_RUN)
    {
        UpdatePositionLocked(now);
        m_pCable->StreamRunning(m_bCapture, FALSE);
        stopTimer = TRUE;
    }

    if (State_ == KSSTATE_STOP)
    {
        m_ullFrames = 0;
        m_ullRunStartFrames = 0;
        m_ullPacketCounter = 0;
        m_ulLastOsReadPacket = ULONG_MAX;
    }
    m_KsState = State_;
    KeReleaseSpinLock(&m_Lock, irql);

    if (startTimer)
    {
        // Every tick transfers the due frames; this keeps the FIFO latency small.
        ExSetTimer(m_pTimer, -1 * HNSTIME_PER_MILLISECOND, HNSTIME_PER_MILLISECOND, NULL);
    }
    else if (stopTimer)
    {
        ExCancelTimer(m_pTimer, NULL);      // a late callback sees state != RUN and does nothing
    }
    return STATUS_SUCCESS;
}

#pragma code_seg()
NTSTATUS CMiniportWaveRTStream::GetPosition(_Out_ KSAUDIO_POSITION* Position_)
{
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    UpdatePositionLocked((ULONGLONG)KeQueryPerformanceCounter(NULL).QuadPart);
    const ULONGLONG offset = m_ulBufferFrames ? (m_ullFrames % m_ulBufferFrames) * NUASYNC_FRAME_BYTES : 0;
    KeReleaseSpinLock(&m_Lock, irql);
    Position_->PlayOffset = offset;
    Position_->WriteOffset = offset;
    return STATUS_SUCCESS;
}

#pragma code_seg()
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS CMiniportWaveRTStream::GetReadPacket
(
    _Out_ ULONG* PacketNumber, _Out_ DWORD* Flags, _Out_ ULONG64* PerformanceCounterValue, _Out_ BOOL* MoreData
)
{
    NTSTATUS status = STATUS_SUCCESS;
    *PacketNumber = 0; *Flags = 0; *PerformanceCounterValue = 0; *MoreData = FALSE;

    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    if (!m_ulNotificationsPerBuffer)            status = STATUS_NOT_SUPPORTED;
    else if (m_KsState < KSSTATE_PAUSE)         status = STATUS_INVALID_DEVICE_STATE;
    else
    {
        const ULONG available = (ULONG)(m_ullPacketCounter - 1);      // ULONG_MAX: none completed yet
        if (available == m_ulLastOsReadPacket)  status = STATUS_DEVICE_NOT_READY;
        else
        {
            // Start time of the completed packet, on the same clock that drives the position.
            const ULONGLONG packetStart = (m_ullPacketCounter - 1) * m_ulPacketFrames;
            ULONGLONG qpc;
            if (packetStart >= m_ullRunStartFrames)
            {
                qpc = m_ullRunStartQpc + nuasync::FramesToTicks(packetStart - m_ullRunStartFrames, m_ullQpcFrequency, NUASYNC_SAMPLE_RATE);
            }
            else
            {
                qpc = m_ullRunStartQpc - nuasync::FramesToTicks(m_ullRunStartFrames - packetStart, m_ullQpcFrequency, NUASYNC_SAMPLE_RATE);
            }
            *PacketNumber = available;
            *PerformanceCounterValue = qpc;
            m_ulLastOsReadPacket = available;
        }
    }
    KeReleaseSpinLock(&m_Lock, irql);
    return status;
}

#pragma code_seg()
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS CMiniportWaveRTStream::SetWritePacket(_In_ ULONG PacketNumber, _In_ DWORD Flags, _In_ ULONG EosPacketLength)
{
    UNREFERENCED_PARAMETER(EosPacketLength);
    if (Flags & KSSTREAM_HEADER_OPTIONSF_ENDOFSTREAM) return STATUS_INVALID_PARAMETER;   // no offload pin

    NTSTATUS status = STATUS_SUCCESS;
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    if (!m_ulNotificationsPerBuffer) status = STATUS_NOT_SUPPORTED;
    else
    {
        // While running, the current packet is already being transferred.
        const ULONG expected = (ULONG)m_ullPacketCounter + (m_KsState == KSSTATE_RUN ? 1 : 0);
        const LONG delta = (LONG)(PacketNumber - expected);
        if (delta < 0)      status = STATUS_DATA_LATE_ERROR;
        else if (delta > 0) status = STATUS_DATA_OVERRUN;
    }
    KeReleaseSpinLock(&m_Lock, irql);
    return status;
}

#pragma code_seg()
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS CMiniportWaveRTStream::GetOutputStreamPresentationPosition(_Out_ KSAUDIO_PRESENTATION_POSITION* pPresentationPosition)
{
    NTSTATUS status = STATUS_SUCCESS;
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    const LARGE_INTEGER now = KeQueryPerformanceCounter(NULL);
    if (!m_ulNotificationsPerBuffer) status = STATUS_NOT_SUPPORTED;
    UpdatePositionLocked((ULONGLONG)now.QuadPart);
    pPresentationPosition->u64PositionInBlocks = m_ullFrames;
    pPresentationPosition->u64QPCPosition = (UINT64)now.QuadPart;
    KeReleaseSpinLock(&m_Lock, irql);
    return status;
}

#pragma code_seg()
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS CMiniportWaveRTStream::GetPacketCount(_Out_ ULONG* pPacketCount)
{
    NTSTATUS status = STATUS_SUCCESS;
    KIRQL irql;
    KeAcquireSpinLock(&m_Lock, &irql);
    if (!m_ulNotificationsPerBuffer) status = STATUS_NOT_SUPPORTED;
    *pPacketCount = (ULONG)m_ullPacketCounter;
    KeReleaseSpinLock(&m_Lock, irql);
    return status;
}

//=============================================================================
#pragma code_seg("PAGE")
STDMETHODIMP_(NTSTATUS) CMiniportWaveRTStream::SetContentId(_In_ ULONG contentId, _In_ PCDRMRIGHTS drmRights)
{
    PAGED_CODE();
    const ULONG oldContentId = m_ulContentId;
    m_ulContentId = contentId;
    NTSTATUS ntStatus = m_pMiniport->UpdateDrmRights();
    if (!NT_SUCCESS(ntStatus))
    {
        m_ulContentId = oldContentId;
        return ntStatus;
    }
    // Protected content is replaced by silence; it must not be recordable through the cable.
    if (!m_bCapture)
    {
        m_pCable->SetProtected((drmRights->CopyProtect || drmRights->DigitalOutputDisable) ? TRUE : FALSE);
    }
    return ntStatus;
}
#pragma code_seg()
