// NuaSync - reference counted, non-paged state shared by the render and capture stream of ONE
// device instance. Every device instance owns its own object, so cables can never mix.
#ifndef _NUASYNC_CABLE_H_
#define _NUASYNC_CABLE_H_

#include "../common/cable_ring.h"

#define NUASYNC_CABLE_TAG        'CnuN'
#define NUASYNC_SAMPLE_RATE      48000
#define NUASYNC_FRAME_BYTES      8          // 2 channels * 32 bit
#define NUASYNC_RING_FRAMES      16384
#define NUASYNC_TARGET_FRAMES    480        // 10 ms

class CCable
{
public:
    static CCable* Create();
    void AddRef()  { InterlockedIncrement(&m_Ref); }
    void Release();

    void StreamRunning(_In_ BOOLEAN Capture, _In_ BOOLEAN Running);
    void SetProtected(_In_ BOOLEAN Protected);
    void Write(_In_reads_bytes_(Frames * NUASYNC_FRAME_BYTES) const BYTE* Data, _In_ ULONG Frames);
    void Read(_Out_writes_bytes_(Frames * NUASYNC_FRAME_BYTES) BYTE* Data, _In_ ULONG Frames);

private:
    volatile LONG       m_Ref;
    KSPIN_LOCK          m_Lock;
    nuasync::CableRing  m_Ring;
    BYTE                m_Storage[NUASYNC_RING_FRAMES * NUASYNC_FRAME_BYTES];
};

#endif
