// Nya presets läggs alltid sist: numret sparas i projekt.
#define DR { "driveOn", 1.0f }
#define FI { "filterOn", 1.0f }
#define CH { "modOn", 1.0f }
#define EC { "echoOn", 1.0f }
#define RE { "revOn", 1.0f }
#define CO { "compOn", 1.0f }
const std::vector<Preset> presets {
    { "Start - Clean", {} },
    { "Drums - Warehouse Bus", { DR, CO, { "drive", 0.35f }, { "squeeze", 0.45f }, { "attack", 25 }, { "release", 120 }, { "compMix", 0.8f }, { "output", -2 } } },
    { "Drums - Parallel Smash", { CO, DR, { "driveType", 1 }, { "drive", 0.3f }, { "squeeze", 0.9f }, { "attack", 2 }, { "release", 90 }, { "compMix", 0.4f } } },
    { "Drums - Broken Sampler", { DR, FI, { "crush", 0.55f }, { "drive", 0.25f }, { "cutoff", 7000 }, { "reso", 0.15f } } },
    { "Drums - Concrete Room", { RE, CO, { "revSize", 0.22f }, { "revDark", 0.35f }, { "revMix", 0.22f }, { "squeeze", 0.35f }, { "output", -2 } } },
    { "Bass - Warm Iron", { DR, CO, { "drive", 0.3f }, { "driveTone", 0.42f }, { "squeeze", 0.35f }, { "attack", 18 }, { "output", -2 } } },
    { "Bass - Angry Neighbour", { DR, FI, { "driveType", 2 }, { "drive", 0.55f }, { "driveMix", 0.6f }, { "cutoff", 2600 }, { "reso", 0.25f }, { "output", 3 } } },
    { "Pads - Slow Tide", { CH, FI, RE, { "modRate", 0.15f }, { "modDepth", 0.7f }, { "cutoff", 1800 }, { "move", 0.5f }, { "moveRate", 6 }, { "revSize", 0.75f }, { "revMix", 0.4f } } },
    { "Pads - Breathing Fog", { CO, RE, CH, { "pump", 0.75f }, { "squeeze", 0.2f }, { "revSize", 0.85f }, { "revDark", 0.6f }, { "revMix", 0.45f } } },
    { "Pads - Frozen Air", { RE, CH, { "revSize", 1 }, { "revDark", 0.3f }, { "revMix", 0.7f }, { "modMix", 0.35f }, { "modRate", 0.2f } } },
    { "Synth - Hypnotic Echo", { EC, FI, { "echoTime", 4 }, { "echoFb", 0.62f }, { "echoTone", 0.5f }, { "echoMix", 0.35f }, { "cutoff", 5000 }, { "move", 0.3f }, { "moveRate", 5 } } },
    { "Synth - Seasick Tape", { EC, DR, { "echoWow", 0.9f }, { "echoTime", 5 }, { "echoFb", 0.5f }, { "echoMix", 0.35f }, { "drive", 0.3f }, { "output", -2 } } },
    { "Synth - Wide Machine", { CH, EC, { "modMix", 0.6f }, { "modDepth", 0.4f }, { "echoTime", 3 }, { "echoFb", 0.3f }, { "echoMix", 0.18f }, { "width", 1.3f } } },
    { "Synth - Acid Bath", { DR, FI, EC, { "driveType", 1 }, { "drive", 0.55f }, { "cutoff", 1200 }, { "reso", 0.65f }, { "move", 0.45f }, { "moveRate", 4 }, { "echoMix", 0.2f } } },
    { "Movement - Bar Sweep", { FI, { "cutoff", 1500 }, { "reso", 0.45f }, { "move", 0.8f }, { "moveRate", 3 } } },
    { "Movement - Sixteen Bar Opening", { FI, { "cutoff", 1600 }, { "reso", 0.3f }, { "move", 1 }, { "moveRate", 7 } } },
    { "Movement - Jet Hangar", { CH, RE, { "modType", 1 }, { "modRate", 0.08f }, { "modDepth", 0.95f }, { "modFb", 0.75f }, { "revMix", 0.25f } } },
    { "Movement - Six Stage", { CH, { "modType", 2 }, { "modRate", 0.25f }, { "modDepth", 0.8f }, { "modFb", 0.6f } } },
    { "Pump - On The Floor", { CO, { "pump", 0.85f }, { "squeeze", 0.15f }, { "output", 2 } } },
    { "Pump - Double Time", { CO, { "pump", 0.6f }, { "pumpRate", 1 }, { "squeeze", 0.25f } } },
    { "Space - Ghost Station", { EC, RE, FI, { "filterType", 1 }, { "cutoff", 1100 }, { "echoTime", 7 }, { "echoFb", 0.7f }, { "echoMix", 0.45f }, { "revSize", 0.9f }, { "revMix", 0.5f }, { "output", 4 } } },
    { "Space - Behind The Wall", { FI, RE, { "cutoff", 420 }, { "reso", 0.15f }, { "revSize", 0.55f }, { "revDark", 0.8f }, { "revMix", 0.4f } } },
    { "Space - Polite Hall", { RE, { "revSize", 0.65f }, { "revDuck", 0.7f }, { "revMix", 0.4f } } },
    { "Voice - Old Telephone", { DR, FI, { "filterType", 1 }, { "cutoff", 1500 }, { "reso", 0.35f }, { "driveType", 1 }, { "drive", 0.5f }, { "crush", 0.2f }, { "output", 9 } } },
    { "Voice - Cinema Echo", { EC, RE, CO, { "echoTime", 5 }, { "echoFb", 0.3f }, { "echoMix", 0.22f }, { "revSize", 0.6f }, { "revMix", 0.25f }, { "squeeze", 0.5f }, { "output", -3 } } },
    { "Destroy - Meltdown", { DR, FI, EC, CO, { "driveType", 2 }, { "drive", 0.8f }, { "crush", 0.5f }, { "cutoff", 3000 }, { "reso", 0.5f }, { "move", 0.4f }, { "moveRate", 1 }, { "echoFb", 0.75f }, { "squeeze", 0.8f }, { "output", 6 } } },
};
#undef DR
#undef FI
#undef CH
#undef EC
#undef RE
#undef CO
