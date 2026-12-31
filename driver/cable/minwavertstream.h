/*++
WaveRT stream of a NuaSync cable.
Derived from the SimpleAudioSample stream class, Copyright (c) Microsoft Corporation, MS-PL.
Changes: tone generator, file dump, WDF and ETW removed; 64-bit frame clock; every timer tick
moves the due frames between the WaveRT buffer and the cable FIFO; locking of all shared state.
--*/
#ifndef _NUASYNCCABLE_MINWAVERTSTREAM_H_
#define _NUASYNCCABLE_MINWAVERTSTREAM_H_

#include "cable.h"

typedef struct _NotificationListEntry
{
    LIST_ENTRY  ListEntry;
    PKEVENT     NotificationEvent;
} NotificationListEntry;

EXT_CALLBACK   TimerNotifyRT;

class CMiniportWaveRT;
typedef CMiniportWaveRT *PCMiniportWaveRT;

class CMiniportWaveRTStream :
    public IDrmAudioStream,
    public IMiniportWaveRTStreamNotification,
    public IMiniportWaveRTInputStream,
    public IMiniportWaveRTOutputStream,
    public CUnknown
{
public:
    DECLARE_STD_UNKNOWN();
    DEFINE_STD_CONSTRUCTOR(CMiniportWaveRTStream);
    ~CMiniportWaveRTStream();

    IMP_IMiniportWaveRTStream;
    IMP_IMiniportWaveRTStreamNotification;
    IMP_IMiniportWaveRTInputStream;
    IMP_IMiniportWaveRTOutputStream;
    IMP_IMiniportWaveRT;
    IMP_IDrmAudioStream;

    NTSTATUS Init
    (
        _In_  PCMiniportWaveRT    Miniport,
        _In_  PPORTWAVERTSTREAM   Stream,
        _In_  ULONG               Channel,
        _In_  BOOLEAN             Capture,
        _In_  PKSDATAFORMAT       DataFormat,
        _In_  GUID                SignalProcessingMode
    );

    GUID GetSignalProcessingMode() { return m_SignalProcessingMode; }

    friend class        CMiniportWaveRT;
    friend EXT_CALLBACK TimerNotifyRT;

protected:
    CMiniportWaveRT*    m_pMiniport;
    PPORTWAVERTSTREAM   m_pPortStream;
    CCable*             m_pCable;
    PEX_TIMER           m_pTimer;
    ULONG               m_ulPin;
    BOOLEAN             m_bCapture;
    BOOLEAN             m_bUnregisterStream;
    ULONG               m_ulContentId;
    GUID                m_SignalProcessingMode;

    // Everything below is protected by m_Lock.
    KSPIN_LOCK          m_Lock;
    LIST_ENTRY          m_NotificationList;
    KSSTATE             m_KsState;
    BYTE*               m_pDmaBuffer;
    ULONG               m_ulBufferFrames;
    ULONG               m_ulNotificationsPerBuffer;
    ULONG               m_ulPacketFrames;
    ULONGLONG           m_ullQpcFrequency;
    ULONGLONG           m_ullRunStartQpc;      // QPC at the last transition to RUN
    ULONGLONG           m_ullRunStartFrames;   // m_ullFrames at that moment
    ULONGLONG           m_ullFrames;           // monotonic frame counter since STOP
    ULONGLONG           m_ullPacketCounter;    // completed packets since STOP
    ULONG               m_ulLastOsReadPacket;

private:
    NTSTATUS AllocateBuffer(_In_ ULONG Size, _In_ ULONG Notifications, _Out_ PMDL* Mdl, _Out_ ULONG* ActualSize,
                            _Out_ ULONG* Offset, _Out_ MEMORY_CACHING_TYPE* CacheType);
    VOID FreeBuffer(_In_opt_ PMDL Mdl);
    VOID UpdatePositionLocked(_In_ ULONGLONG Qpc);
};
typedef CMiniportWaveRTStream *PCMiniportWaveRTStream;

#endif
