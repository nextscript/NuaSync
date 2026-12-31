// NuaSync - portable core of one virtual cable: frame clock and render->capture FIFO.
// Included by the kernel driver AND by the user-mode unit tests, so it uses no OS API, no
// allocation, no exceptions and no floating point. Locking is the caller's responsibility.
#pragma once

namespace nuasync {

typedef unsigned char      u8;
typedef unsigned int       u32;
typedef unsigned long long u64;

inline void CopyBytes(u8* d, const u8* s, u32 n) { for (u32 i = 0; i < n; ++i) d[i] = s[i]; }
inline void ZeroBytes(volatile u8* d, u32 n)     { for (u32 i = 0; i < n; ++i) d[i] = 0; }

// Frames elapsed after `ticks` of a clock running at `freq`, without 64-bit overflow and
// without accumulating rounding errors (always computed from the origin).
inline u64 TicksToFrames(u64 ticks, u64 freq, u32 rate)
{
    if (freq == 0) return 0;
    return (ticks / freq) * rate + ((ticks % freq) * rate) / freq;
}

// Inverse: first tick at which `frames` have elapsed.
inline u64 FramesToTicks(u64 frames, u64 freq, u32 rate)
{
    if (rate == 0) return 0;
    return (frames / rate) * freq + ((frames % rate) * freq + rate - 1) / rate;
}

struct CableStats
{
    u64 FramesWritten;
    u64 FramesRead;
    u64 UnderrunFrames;   // silence delivered although a render stream was running
    u64 OverflowFrames;   // oldest frames dropped
};

// FIFO of interleaved frames. Policy:
//  * nothing is stored while no capture stream is running
//  * capture gets silence until TargetFrames are buffered (absorbs timer jitter)
//  * on overflow the oldest frames are dropped down to TargetFrames
class CableRing
{
public:
    // `storage` must hold capacityFrames * frameBytes bytes and outlive the ring.
    bool Init(u8* storage, u32 capacityFrames, u32 frameBytes, u32 targetFrames)
    {
        if (!storage || !capacityFrames || !frameBytes || !targetFrames) return false;
        if (targetFrames >= capacityFrames) return false;
        if (capacityFrames > 0xFFFFFFFFu / frameBytes) return false;
        m_Data = storage; m_Capacity = capacityFrames; m_FrameBytes = frameBytes; m_Target = targetFrames;
        m_Rendering = m_Capturing = m_Protected = false;
        CableStats zero = {}; m_Stats = zero;
        Reset();
        return true;
    }

    void Reset() { m_ReadPos = 0; m_Fill = 0; m_Primed = false; }

    void SetRendering(bool on) { m_Rendering = on; }
    void SetCapturing(bool on) { m_Capturing = on; Reset(); }
    // Copy-protected content must never reach the capture side.
    void SetProtected(bool on) { m_Protected = on; if (on) Reset(); }

    void Write(const u8* src, u32 frames)
    {
        m_Stats.FramesWritten += frames;
        if (!m_Capturing) return;
        if (frames > m_Capacity)
        {
            const u32 skip = frames - m_Capacity;
            m_Stats.OverflowFrames += skip;
            src += static_cast<u64>(skip) * m_FrameBytes;
            frames = m_Capacity;
        }
        if (frames > m_Capacity - m_Fill)
        {
            // Keep only as much old data as fits next to the target latency.
            const u32 keep = frames >= m_Target ? 0 : m_Target - frames;
            const u32 drop = m_Fill > keep ? m_Fill - keep : 0;
            m_ReadPos = (m_ReadPos + drop) % m_Capacity;
            m_Fill -= drop;
            m_Stats.OverflowFrames += drop;
        }
        u32 pos = (m_ReadPos + m_Fill) % m_Capacity;
        m_Fill += frames;
        while (frames)
        {
            const u32 run = frames < m_Capacity - pos ? frames : m_Capacity - pos;
            if (m_Protected) ZeroBytes(m_Data + pos * m_FrameBytes, run * m_FrameBytes);
            else             CopyBytes(m_Data + pos * m_FrameBytes, src, run * m_FrameBytes);
            src += static_cast<u64>(run) * m_FrameBytes;
            pos = (pos + run) % m_Capacity;
            frames -= run;
        }
    }

    // Always fills `frames` frames of dst.
    void Read(u8* dst, u32 frames)
    {
        m_Stats.FramesRead += frames;
        if (!m_Primed && m_Fill >= m_Target) m_Primed = true;
        u32 take = 0;
        if (m_Primed) take = frames < m_Fill ? frames : m_Fill;
        else if (!m_Rendering) take = frames < m_Fill ? frames : m_Fill;   // drain a short tail
        u32 left = take;
        while (left)
        {
            const u32 run = left < m_Capacity - m_ReadPos ? left : m_Capacity - m_ReadPos;
            CopyBytes(dst, m_Data + m_ReadPos * m_FrameBytes, run * m_FrameBytes);
            dst += static_cast<u64>(run) * m_FrameBytes;
            m_ReadPos = (m_ReadPos + run) % m_Capacity;
            left -= run;
        }
        m_Fill -= take;
        if (take < frames)
        {
            ZeroBytes(dst, (frames - take) * m_FrameBytes);
            if (m_Primed && m_Rendering) m_Stats.UnderrunFrames += frames - take;
            m_Primed = false;
        }
    }

    u32 Fill() const { return m_Fill; }
    const CableStats& Stats() const { return m_Stats; }

private:
    u8* m_Data;
    u32 m_Capacity, m_FrameBytes, m_Target;
    u32 m_ReadPos, m_Fill;
    bool m_Primed, m_Rendering, m_Capturing, m_Protected;
    CableStats m_Stats;
};

} // namespace nuasync
