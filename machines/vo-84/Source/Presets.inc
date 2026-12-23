// Nya presets läggs alltid sist: numret sparas i projekt. En preset ändrar rösten, aldrig dina repliker.
enum Src { clean, cinema, vhs, tv, phone, radio, mega, intercom, dream };
enum Vox { cast, narrator, actress, stranger, villain, computer, android };
#define SRC(x) { "source", (float) x }
#define VOX(x) { "voice", (float) x }
const std::vector<Preset> presets {
    { "Start - The Cast", { { "vol", 0.69f } } },
    { "Cinema - Trailer Man", { VOX (villain), SRC (cinema), { "pitch", -1 }, { "depth", 0.75f }, { "speed", 0.95f }, { "reverb", 0.3f }, { "size", 0.65f }, { "echo", 0.12f } } },
    { "Cinema - Coming Soon", { VOX (narrator), SRC (cinema), { "pitch", -3 }, { "depth", 0.9f }, { "double", 0.25f }, { "reverb", 0.35f }, { "size", 0.8f }, { "echo", 0.2f }, { "echoTime", 7 }, { "vol", 0.79f } } },
    { "Cinema - Leading Lady", { VOX (actress), SRC (cinema), { "depth", 0.35f }, { "reverb", 0.25f }, { "wobble", 0.1f }, { "vol", 0.64f } } },
    { "Tape - Rental Copy", { SRC (vhs), { "wobble", 0.45f }, { "hiss", 0.4f }, { "grit", 0.2f }, { "vol", 0.67f } } },
    { "Tape - Eaten By The Player", { SRC (vhs), { "wobble", 1 }, { "hiss", 0.6f }, { "grit", 0.35f }, { "speed", 0.85f }, { "pitch", -2 }, { "vol", 0.53f } } },
    { "Tape - Third Generation", { SRC (vhs), { "wobble", 0.3f }, { "hiss", 0.75f }, { "grit", 0.5f }, { "cutoff", 2600 }, { "vol", 0.47f } } },
    { "Wire - Late Call", { SRC (phone), VOX (stranger), { "hiss", 0.35f }, { "grit", 0.3f }, { "vol", 0.80f } } },
    { "Wire - Police Radio", { SRC (radio), VOX (narrator), { "grit", 0.6f }, { "hiss", 0.5f }, { "speed", 1.12f }, { "vol", 0.72f } } },
    { "Wire - Elevator Speaker", { SRC (intercom), VOX (actress), { "grit", 0.4f }, { "reverb", 0.2f }, { "size", 0.2f }, { "vol", 0.64f } } },
    { "Wire - Crowd Control", { SRC (mega), VOX (narrator), { "grit", 0.65f }, { "echo", 0.3f }, { "echoTime", 4 }, { "reverb", 0.3f }, { "size", 0.7f }, { "vol", 0.70f } } },
    { "Wire - TV In The Next Room", { SRC (tv), { "hiss", 0.25f }, { "cutoff", 1500 }, { "reverb", 0.3f }, { "size", 0.25f }, { "vol", 1.00f } } },
    { "Machine - Mainframe", { VOX (computer), { "robot", 0.35f }, { "drama", 0.3f }, { "reverb", 0.2f }, { "vol", 0.87f } } },
    { "Machine - Self Aware", { VOX (android), { "robot", 0.6f }, { "double", 0.3f }, { "echo", 0.2f }, { "reverb", 0.35f }, { "size", 0.7f }, { "vol", 0.94f } } },
    { "Machine - Factory Reset", { VOX (computer), SRC (intercom), { "robot", 0.8f }, { "grit", 0.55f }, { "stutter", 3 }, { "repeats", 4 }, { "vol", 0.64f } } },
    { "Evil - The Basement", { VOX (villain), { "pitch", -6 }, { "double", 0.6f }, { "depth", 0.6f }, { "speed", 0.85f }, { "reverb", 0.45f }, { "size", 0.85f }, { "vol", 0.81f } } },
    { "Evil - Played Backwards", { VOX (stranger), { "reverse", 1 }, { "pitch", -3 }, { "reverb", 0.55f }, { "size", 0.9f }, { "wobble", 0.3f } } },
    { "Evil - Through The Wall", { VOX (villain), { "cutoff", 700 }, { "depth", 0.8f }, { "double", 0.4f }, { "reverb", 0.5f }, { "size", 0.6f }, { "vol", 0.81f } } },
    { "Club - Stutter Announcer", { VOX (narrator), SRC (cinema), { "stutter", 3 }, { "repeats", 3 }, { "grit", 0.35f }, { "depth", 0.5f }, { "echo", 0.3f }, { "echoFb", 0.5f }, { "vol", 0.53f } } },
    { "Club - One Word At A Time", { { "chop", 1 }, { "grit", 0.3f }, { "echo", 0.35f }, { "echoFb", 0.55f }, { "reverb", 0.2f }, { "vol", 0.79f } } },
    { "Club - Warehouse PA", { SRC (mega), VOX (villain), { "grit", 0.5f }, { "reverb", 0.5f }, { "size", 0.9f }, { "echo", 0.25f }, { "vol", 0.70f } } },
    { "Club - Acid Preacher", { VOX (stranger), { "grit", 0.7f }, { "cutoff", 1400 }, { "reso", 0.6f }, { "echo", 0.3f }, { "echoTime", 3 }, { "echoFb", 0.6f }, { "vol", 0.50f } } },
    { "Dream - Memory Of Her", { VOX (actress), SRC (dream), { "speed", 0.75f }, { "pitch", -2 }, { "reverb", 0.7f }, { "size", 1 }, { "echo", 0.3f }, { "wobble", 0.35f } } },
    { "Dream - Slow Confession", { VOX (stranger), SRC (dream), { "speed", 0.6f }, { "double", 0.3f }, { "reverb", 0.6f }, { "size", 0.9f }, { "vol", 0.81f } } },
    { "Dream - Chipmunk Oracle", { VOX (android), { "pitch", 9 }, { "speed", 0.8f }, { "echo", 0.35f }, { "reverb", 0.5f }, { "size", 0.8f }, { "vol", 0.65f } } },
};
#undef SRC
#undef VOX
