#include "devices/virtual_cables.h"
#include <gtest/gtest.h>
using namespace ns;

static Endpoint ep(const char* name, bool capture, const char* inst) { Endpoint e; e.id = QString(name) + (capture ? "/c" : "/r"); e.name = name; e.capture = capture; e.instanceId = inst; return e; }

TEST(VirtualCables, ListsPairsOfInstalledCablesOnly) {
    const auto r = virtualCables({
        ep("VBMatrix In 10 (VB-Audio Matrix VAIO)", false, "ROOT\\MEDIA\\0002"), ep("VBMatrix Out 10 (VB-Audio Matrix VAIO)", true, "ROOT\\MEDIA\\0002"),
        ep("VBMatrix In 2 (VB-Audio Matrix VAIO)", false, "ROOT\\MEDIA\\0002"), ep("VBMatrix Out 2 (VB-Audio Matrix VAIO)", true, "ROOT\\MEDIA\\0002"),
        ep("Speaker (e2eSoft VAudio)", false, "ROOT\\MEDIA\\0000"), ep("Microphone (e2eSoft VAudio)", true, "ROOT\\MEDIA\\0000"), ep("Line in (e2eSoft VAudio)", true, "ROOT\\MEDIA\\0000"),
        ep("CABLE Input (VB-Audio Virtual Cable)", false, "ROOT\\MEDIA\\0003"), ep("CABLE Output (VB-Audio Virtual Cable)", true, "ROOT\\MEDIA\\0003"),
        ep("Voicemeeter Input (VB-Audio Voicemeeter VAIO)", false, "ROOT\\MEDIA\\0001"), ep("Voicemeeter Out B1 (VB-Audio Voicemeeter VAIO)", true, "ROOT\\MEDIA\\0001"),
        ep("Speakers (NVIDIA Broadcast)", false, "ROOT\\UNNAMED_DEVICE\\0000"), ep("Mikrofon (NVIDIA Broadcast)", true, "ROOT\\UNNAMED_DEVICE\\0000"),
        ep("Line (RODE AI-1)", false, "USB\\VID_19F7\\7"), ep("Line (RODE AI-1)", true, "USB\\VID_19F7\\7")});
    ASSERT_EQ(r.size(), 4);
    EXPECT_TRUE(r[0].render.name.startsWith("CABLE Input")); EXPECT_TRUE(r[0].capture.name.startsWith("CABLE Output"));
    EXPECT_TRUE(r[1].render.name.startsWith("Speaker")); EXPECT_TRUE(r[1].capture.name.startsWith("Microphone"));
    EXPECT_TRUE(r[2].render.name.startsWith("VBMatrix In 2")); EXPECT_TRUE(r[2].capture.name.startsWith("VBMatrix Out 2"));
    EXPECT_TRUE(r[3].capture.name.startsWith("VBMatrix Out 10"));
}
