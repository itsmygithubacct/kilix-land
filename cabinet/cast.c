#include "cast.h"

int kf_clamp(int n, int low, int high)
{
    return n < low ? low : n > high ? high : n;
}

uint32_t kf_random(uint32_t *s)
{
    if (!*s) *s = 0x91beef33u;
    *s ^= *s << 13;
    *s ^= *s >> 17;
    *s ^= *s << 5;
    return *s;
}

const char *const kf_worlds[] = {
    "LEGEND OF KILIX", "CHUMRUNNER", "KILIX FANTASY", "PLEB BOUND"
};
const char *const kf_stages[] = {
    "HEARTHMARKET", "NULL MARKET", "EMBERLIGHT", "MAPLE LOOP"
};
const char *const kf_arts[] = {
    "RANGED BURST", "ARMORED DASH", "RISING STRIKE", "LEAPING KICK",
    "LOW SHOCKWAVE", "DOUBLE BURST", "RAPID STRIKES", "SLIDING KICK"
};

/* First four are Land's crew in dialogue order. Column five is a rival.
 * Numbers are life, speed (1/16 px/tick), damage %, reach delta, height. */
const kf_profile kf_cast[] = {
    {"kilix", "Kilix", "Firekitten", "Ember Trail",
     "Save me a seat by the beacon.",
     "Kilix lights the last beacon. All four worlds answer at once.",
     0xff782e, WAVE, 1000, 71, 100, 0, 187},
    {"badger", "Ember Badger", "Forge master", "Anvil Drop",
     "I left the careful hammer at home.",
     "The trophy becomes a brass bell. It rings at every shift change.",
     0xffb441, QUAKE, 1110, 54, 109, -4, 198},
    {"keeper", "Beacon Keeper", "Light tender", "Twin Lanterns",
     "Listen. The light is keeping time.",
     "Two small lanterns take the long road home, one for each finalist.",
     0x7cfff5, ECHO, 1010, 68, 96, 3, 196},
    {"hare", "Hare Courier", "Express post", "Air Mail",
     "I need a signature on this one.",
     "The letter addressed to tomorrow arrives a full minute early.",
     0xff9951, VAULT, 965, 85, 94, 4, 211},
    {"ram", "Blackfrost Ram", "Ridge terror", "Whiteout",
     "The ridge is mine.",
     "Blackfrost plants the cup in a snowdrift. It melts a new pass.",
     0x68cfff, DRIVE, 1120, 55, 108, 1, 210},
    {"rook", "Rook", "Crew lead", "Null Breaker",
     "One clean round. Then noodles.",
     "Rook buys out the noodle cart. The whole block eats for free.",
     0xff9c34, DRIVE, 1030, 63, 105, 4, 211},
    {"cipher", "Cipher", "Mesh runner", "Packet Storm",
     "I found a gap in the pattern.",
     "Cipher erases the entry fees. A hundred new names appear.",
     0x26e9ff, RUSH, 980, 81, 96, -1, 190},
    {"patch", "Patch", "Field engineer", "Overclock",
     "Give me six milliseconds.",
     "Patch makes a new hand for the old clock above Null Market.",
     0xdfef62, SPIRAL, 970, 62, 104, 1, 194},
    {"mara", "Mara Velle", "Broker", "Gold Dividend",
     "I bought both sides of this bet.",
     "Mara tears up a contract. Her newest client owes her nothing.",
     0xe99bff, COMET, 940, 72, 99, 5, 203},
    {"kestrel", "Kestrel Guard", "Lockdown", "Grid Crash",
     "This lane is closed.",
     "The guard lifts the visor. Underneath is a very tired grin.",
     0x49ecff, RUSH, 1150, 58, 103, 1, 209},
    {"arden", "Arden", "Road Warden", "Crown Ascend",
     "The road opens here.",
     "Arden charts a road between four towns that never shared a map.",
     0x3ce1ae, SPIRAL, 970, 68, 101, 2, 200},
    {"mira", "Mira", "Storm Reader", "Storm Script",
     "I can hear thunder on the page.",
     "Mira writes the final score in lightning above the guild hall.",
     0xb695ff, WAVE, 1010, 71, 98, 1, 195},
    {"sol", "Sol", "Namekeeper", "Rootglass",
     "The garden remembers every step.",
     "Sol plants the victor's wreath. By dawn a lantern vine blooms.",
     0xacff73, ECHO, 960, 67, 100, 4, 197},
    {"tamsin", "Tamsin", "Reedwright", "River Turn",
     "Ready for the spring tide?",
     "Tamsin builds a bridge out of the old tournament benches.",
     0xffca42, COMET, 970, 73, 98, 1, 198},
    {"golem", "Glass Golem", "Crystal giant", "Fault Line",
     "Even glass can bend the light.",
     "The giant splits the prize into twenty perfectly equal prisms.",
     0x60baff, QUAKE, 1120, 50, 110, 4, 219},
    {"pip", "Pip", "Baseball kid", "Curveball",
     "Last one home buys the snacks!",
     "Pip wins free snacks for a year. Mo checks the fine print.",
     0xffcb22, WAVE, 960, 77, 97, -3, 177},
    {"mo", "Mo", "Loyal pal", "Buddy Rush",
     "I packed exact change this time.",
     "Mo spends the winnings on a lifetime parking pass for the team.",
     0x73da98, DRIVE, 1010, 62, 103, -3, 179},
    {"dot", "Dot", "Oddball", "Orbit Hop",
     "My antennae say we win this.",
     "Dot gets a message back. The other planets want a rematch.",
     0xff7598, VAULT, 955, 84, 94, 0, 176},
    {"beryl", "Beryl", "Inventor", "Boiler Lift",
     "Hold still. I'm calibrating.",
     "Beryl turns the cup into a receiver. The moon calls to complain.",
     0x9ddffc, SPIRAL, 1080, 60, 105, 0, 183},
    {"moon", "Vice Principal", "of the Moon", "Detention",
     "You're all late for assembly.",
     "The Vice Principal declares tomorrow a holiday. Nobody argues.",
     0xffe167, ECHO, 1030, 65, 100, 1, 200}
};

_Static_assert(sizeof kf_cast / sizeof *kf_cast == KF_COUNT, "roster size");
