#include "mat.h"

const char *const venues[]={"Forge Festival","Grid Dome","Sky Spire","Moon Bowl"};
const char *const venue_ids[]={"foundry","grid","spire","orbit"};
const char *const styles[]={"Powerhouse","High flyer","Technician","Speedster"};
const char *const rules[]={"One fall","Best of three","Iron match"};
const char *const throw_names[]={"Body slam","Suplex","Power bomb","Irish whip","Knee smash","Finisher"};
const char *const move_names[]={"","Chop","Forearm","Big boot","Lock up","Clothesline",
                               "Dropkick","Top rope splash","Elbow drop","Finisher"};
const unsigned team_colors[]={0xff543b,0x31ddff};
const unsigned stage_colors[]={0xff7c36,0xfd52ce,0x4effc1,0xffc633};

/* The roster, base attributes and palette belong to both arcade games.
 * These lines, title stories and finisher families belong to the ring. */
const kw_profile wrestlers[]={
    {"Comet clutch","Keep your eyes on the tail.",
     "Kilix hangs the belt on the beacon. Now the night shift has a sun.",FLYER},
    {"Furnace press","I made that bell. Hear it sing.",
     "Badger melts down the spare plates and casts a medal for every fan.",POWER},
    {"Lantern arc","Watch the light. Then watch your feet.",
     "The Keeper walks the ridge with a gold belt and a very long shadow.",TECH},
    {"Special delivery","A package for you. Sign on the mat.",
     "The victory letter gets home three days after its author.",EXPRESS},
    {"Glacier crash","Try moving a mountain.",
     "Blackfrost opens a gym on the ice. The first lesson is balance.",POWER},

    {"Skyline driver","That belt buys a lot of noodles.",
     "Rook trades the prize money for a noodle cart. The belt stays.",POWER},
    {"Ghost circuit","Saw that move in the warmup.",
     "Cipher posts a free replay. The league still cannot trace the upload.",EXPRESS},
    {"Clockwork lift","Good news. The ropes will hold.",
     "Patch gets the arena clock working. Exactly three seconds slow.",TECH},
    {"House advantage","Even the ref owes me a favor.",
     "Mara buys the stadium and gives every seat in the front row away.",FLYER},
    {"Grid breaker","You are in my lane.",
     "The Guard unclips the visor. A second mask gets a standing ovation.",POWER},

    {"Crownbreaker","The best road leads through the ropes.",
     "Arden straps the belt to a cart and takes the ring on the road.",TECH},
    {"Thunderhead","Count the seconds before the thunder.",
     "Mira writes the score above the Spire. The clouds ask for a rematch.",FLYER},
    {"Vine twist","The roots go deeper than you think.",
     "Sol plants the victory wreath. Four new ropes grow overnight.",TECH},
    {"Spring tide","Time to turn the tide.",
     "Tamsin turns the old ring into a raft. The cheering follows it home.",EXPRESS},
    {"Crystal crush","A thousand facets. One champion.",
     "The Golem lifts the belt. Twenty colored champions dance in the sky.",POWER},

    {"Grand slam","I called the corner seat for my mom.",
     "Pip wears the belt to school. It counts as a hall pass until lunch.",EXPRESS},
    {"Buddy bomb","I brought a spare pair of glasses.",
     "Mo fits the whole team in the victory photo. Even the camera grins.",POWER},
    {"Flying saucer","The mothership wants good seats.",
     "Dot beams the match into space. The reply is three very loud claps.",FLYER},
    {"Boiler bridge","I tightened every last spring.",
     "Beryl installs a radio in the buckle. The moon calls to complain.",TECH},
    {"Lunar eclipse","Class is in session.",
     "The principal declares recess until the moon completes a lap.",FLYER}
};
_Static_assert(sizeof wrestlers / sizeof *wrestlers==KF_COUNT,"ring roster");
