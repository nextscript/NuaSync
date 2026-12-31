#pragma once
#include "device_manager.h"

namespace ns {
struct VirtualCable { Endpoint render, capture; };
// Virtual cables that are installed on this PC: playback and recording side of the same software device,
// matched by name ("CABLE Input" / "CABLE Output", "In 2" / "Out 2", "Speaker" / "Microphone").
// Nothing is opened or played. Ambiguous devices (mixer buses) are left out; they can be chosen by hand.
QList<VirtualCable> virtualCables(const QList<Endpoint>& endpoints);
} // namespace ns
