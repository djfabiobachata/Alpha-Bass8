#include "Genres.h"
#include <cstring>

namespace ab8
{
// name, group, templates, baseNote,
// wRoot, wFifth, wOctave, wThird, wSeventh, wScale, approach, anticipation, slide, gate, swing, bpm, preset, progression
const std::vector<GenreSpec>& genres()
{
    static const std::vector<GenreSpec> g {
        // ---------------------------------------------------------------- Bachata (Alpha Bass8 exclusive)
        { "Bachata Tradicional", "Bachata",
          { "X---..x-X---x---", "X---..x-X---x---", "X---..x-X---x---", "X---..x-X---x-x-" },
          31, 1.0f, 0.85f, 0.45f, 0.30f, 0.05f, 0.25f, 0.55f, 0.0f, 0.0f, 0.90f, 0.0f, 128, "Bachata Electric", 16,
          { "R.....R.F...R...", "R.....R.F...F...", "R.....R.f...O...", "R.....R.F...R.A." },
          "X---..x-x-x-x-x-", "R.....O.W.W.W.A." },
        { "Bachata Moderna", "Bachata",
          { "X---..x-X---x---", "X---..x-X---x-x-", "X---..x-X-x-x---", "X---..xxX---x-x-", "X---..x-X-x-x-x-" },
          31, 1.0f, 0.70f, 0.35f, 0.45f, 0.15f, 0.45f, 0.60f, 0.15f, 0.15f, 0.90f, 0.0f, 124, "Bachata Moderna", 18,
          { "R.....R.F...O...", "R.....R.F...O.A.", "R.....R.F.U.O...", "R.....ROF...O.W.", "R.....R.F.O.W.A." },
          "X---..x-x-x-xxx-", "R.....O.W.W.WWA." },
        { "Bachata Sensual", "Bachata",
          { "X-------X-------", "X---..x-X-------", "X---..x-X---x---", "X-----x-X-----x-" },
          28, 1.0f, 0.60f, 0.25f, 0.20f, 0.10f, 0.20f, 0.45f, 0.10f, 0.35f, 0.95f, 0.0f, 118, "Sensual Sub", 20,
          { "R.......F.......", "R.....R.F.......", "R.....R.F...R...", "R.....R.F.....A." },
          "X---..x-X---x---", "R.....O.F...A..." },
        { "Bachata Derecho / Mambo", "Bachata",
          { "X---..x-X---x---", "X-x-..x-X-x-x-x-", "X-x-x-x-X-x-x-x-", "X-xx..x-X-xxx-x-" },
          31, 1.0f, 0.90f, 0.80f, 0.35f, 0.05f, 0.35f, 0.50f, 0.10f, 0.0f, 0.70f, 0.0f, 136, "Bachata Derecho", 19,
          { "R.....R.F...O...", "R.O...R.F.f.O.A.", "R.O.R.O.F.f.R.A.", "R.OO..R.F.ffO.A." },
          "X-x-x-x-x-x-x-x-", "R.O.R.O.W.W.W.A." },

        // ---------------------------------------------------------------- Urban
        { "Hip Hop", "Urban",
          { "X-----x---x-----", "X--x------x--x--", "X-----x.x---x-g-", "X--x--x---x-x-g.", "X-gx--x.x-gx-xg." },
          31, 1.0f, 0.55f, 0.35f, 0.25f, 0.20f, 0.30f, 0.40f, 0.10f, 0.10f, 0.85f, 0.35f, 90, "Moog Classic", 1 },
        { "Trap", "Urban",
          { "X-------------x-", "X---------x-----", "X-----x-------x-", "X--x------X---x-", "X--x--x---X--xx-" },
          24, 1.0f, 0.35f, 0.55f, 0.10f, 0.10f, 0.20f, 0.30f, 0.15f, 0.55f, 0.95f, 0.0f, 140, "808 Long Glide", 6 },
        { "Drill", "Urban",
          { "X------x--x-----", "X-----x---X--x--", "X--x---x--x---x-", "X--x--x---x-x--x", "X-xx--x--xx-x-xx" },
          24, 1.0f, 0.40f, 0.50f, 0.15f, 0.10f, 0.30f, 0.35f, 0.20f, 0.70f, 0.95f, 0.0f, 142, "808 Drill Slide", 6 },
        { "Lo-Fi", "Urban",
          { "X-------x-------", "X-----x---x-----", "X---x-----x---g.", "X--x--x-x---x-g.", "X-gx--x-x-gx-xg." },
          31, 1.0f, 0.55f, 0.20f, 0.40f, 0.35f, 0.45f, 0.55f, 0.10f, 0.15f, 0.80f, 0.45f, 82, "Lo-Fi Warm", 14 },
        { "R&B", "Urban",
          { "X-------x-----x.", "X-----x---x---x.", "X---x---x--x--x.", "X--x--x-x--x-x-g", "X-gx--x-x-gx-xxg" },
          31, 1.0f, 0.55f, 0.30f, 0.40f, 0.35f, 0.45f, 0.55f, 0.10f, 0.30f, 0.85f, 0.25f, 92, "Warm Sub", 14 },
        { "Neo Soul", "Urban",
          { "X-----x---x--x--", "X--g--x-x--g-x--", "X-gx--x-g-x-x-gx", "X--x-gx-x--gx-x.", "Xg-xgx-xX-gxgx-x" },
          31, 1.0f, 0.55f, 0.30f, 0.55f, 0.50f, 0.60f, 0.70f, 0.15f, 0.20f, 0.80f, 0.40f, 86, "Finger Bass", 15 },

        // ---------------------------------------------------------------- Pop
        { "Pop", "Pop",
          { "X---x---X---x---", "X-------X---x-x-", "X--x--x-X--x--x-", "X-x-x-x-X-x-x-x-", "X-xxX-x-X-xxX-xx" },
          31, 1.0f, 0.60f, 0.35f, 0.25f, 0.05f, 0.25f, 0.40f, 0.15f, 0.05f, 0.85f, 0.0f, 118, "Pop Pulse", 8 },
        { "Future Pop", "Pop",
          { "X-------x-x-----", "X-----x-X-----x-", "X--x--x-x--x--x-", "X-xxX-xxX-xxX-x-", "XxxxX-xxXxxxX-xx" },
          31, 1.0f, 0.55f, 0.55f, 0.25f, 0.10f, 0.25f, 0.40f, 0.10f, 0.10f, 0.80f, 0.0f, 128, "Future Pluck", 10 },
        { "Synthwave", "Pop",
          { "X-------X-------", "X-x-x-x-X-x-x-x-", "X-xxX-xxX-xxX-xx", "XxxxXxxxXxxxXxxx", "XxxxXxxxXxxxXxXx" },
          31, 1.0f, 0.40f, 0.70f, 0.15f, 0.05f, 0.15f, 0.30f, 0.10f, 0.0f, 0.60f, 0.0f, 100, "Synthwave Saw", 3 },

        // ---------------------------------------------------------------- Dance
        { "House", "Dance",
          { "..X-..x-..X-..x-", "..X-..x-..X-.xx-", "X-.x..x-..X-.x.x", ".xX-.xx-..X-.xx.", "x.X-xxx-..X-xxx." },
          31, 1.0f, 0.45f, 0.50f, 0.20f, 0.15f, 0.25f, 0.30f, 0.05f, 0.05f, 0.75f, 0.10f, 124, "Deep House Organ", 1 },
        { "Deep House", "Dance",
          { "X-----x-..x---x-", "X--x---x--x--x--", "X--x.x.x--X--x.x", ".X-x..x.X-.x..xx", "XgXx.xgxX-gx.xgx" },
          31, 1.0f, 0.55f, 0.40f, 0.30f, 0.30f, 0.35f, 0.45f, 0.10f, 0.10f, 0.75f, 0.20f, 122, "Deep House Organ", 14 },
        { "Tech House", "Dance",
          { "..x...x...x...x.", "..X-.x..X-.x..x.", "..xx.x.x..xx.x.x", ".xxx.x.x.xxx.x.x", "x.xx.xx.x.xx.xxx" },
          31, 1.0f, 0.30f, 0.45f, 0.10f, 0.10f, 0.20f, 0.20f, 0.0f, 0.05f, 0.55f, 0.10f, 126, "Tech Rolling", 7 },
        { "Techno", "Dance",
          { "..x...x...x...x.", "..xx..xx..xx..xx", ".xx..xx..xx..xx.", ".xxx.xxx.xxx.xxx", "xxxxxxxxxxxxxxxx" },
          31, 1.0f, 0.30f, 0.30f, 0.05f, 0.05f, 0.15f, 0.10f, 0.0f, 0.0f, 0.50f, 0.0f, 132, "Techno Pluck", 7 },
        { "Drum & Bass", "Dance",
          { "X---------x-----", "X-------x---x---", "X-----x---x--x--", "X--x--x-X---x-xx", "X-xx--x-X-xx-xxx" },
          31, 1.0f, 0.45f, 0.45f, 0.20f, 0.15f, 0.30f, 0.40f, 0.10f, 0.25f, 0.90f, 0.0f, 174, "Reese Classic", 3 },
        { "Dubstep", "Dance",
          { "X-------x-------", "X-----x-------x-", "X--x--x---x--x--", "X-xx--x-X-x-x-xx", "XxxxX-xxX-xxXxxx" },
          24, 1.0f, 0.40f, 0.60f, 0.10f, 0.10f, 0.20f, 0.30f, 0.05f, 0.35f, 0.90f, 0.0f, 140, "Wobble Growl", 6 },
        { "Future Bass", "Dance",
          { "X-------X-------", "X--x--x-X--x----", "X-----x-X-----x-", "X--x--x-X--x-xx-", "X-xx--x-X-xxX-xx" },
          31, 1.0f, 0.50f, 0.45f, 0.30f, 0.25f, 0.30f, 0.40f, 0.05f, 0.25f, 0.90f, 0.0f, 150, "Future Pluck", 10 },

        // ---------------------------------------------------------------- Groove
        { "Funk", "Groove",
          { "X-----x-..x-..x.", "X--x--x-.x-x--x.", "X-gx.x--x-gx.x-g", "X.xg.xx.Xg.x.xgx", "Xgxg.xxgXg.xgxgx" },
          31, 1.0f, 0.55f, 0.65f, 0.30f, 0.45f, 0.40f, 0.55f, 0.05f, 0.05f, 0.60f, 0.20f, 104, "Funk Pluck", 13 },
        { "Disco", "Groove",
          { "X---x---X---x---", "X-x-X-x-X-x-X-x-", "X-xxX-xxX-xxX-xx", "XxX-xXx-XxX-xXx-", "XxXxXxXxXxXxXxXx" },
          31, 1.0f, 0.30f, 1.40f, 0.15f, 0.20f, 0.20f, 0.35f, 0.0f, 0.0f, 0.55f, 0.0f, 120, "Disco Octave", 14 },

        // ---------------------------------------------------------------- Latin & Caribbean
        { "Reggaeton", "Latin",
          { "X-----x-X-----x-", "X--x---.X--x---.", "X--x--x-X--x--x-", "X--x-xx-X--x-xx-", "X-xx-xx-X-xx-xxx" },
          31, 1.0f, 0.45f, 0.40f, 0.20f, 0.05f, 0.20f, 0.35f, 0.35f, 0.10f, 0.85f, 0.0f, 94, "808 Punchy", 1 },
        { "Salsa Tumbao", "Latin",
          { "......x-----x---", "......x-----x-x-", "X-----x-----x---", "....x.x-----x-x-", "X---x.x---x-x-x-" },
          31, 0.60f, 1.00f, 0.30f, 0.30f, 0.05f, 0.30f, 0.50f, 0.85f, 0.0f, 0.85f, 0.0f, 180, "Tumbao Bass", 2 },
        { "Dancehall", "Latin",
          { "X--x---.x-x-....", "X--x--x-..x-x-..", "X-gx--x-g-x-x-g.", "X--x..x.X--x..x.", "X-gx-gx-X-gx-gx." },
          31, 1.0f, 0.45f, 0.40f, 0.25f, 0.10f, 0.25f, 0.35f, 0.20f, 0.10f, 0.80f, 0.15f, 100, "Dancehall Round", 1 },
        { "Afrobeats", "Latin",
          { "X--x..x...x-x-..", "X-....x-x-..x-..", "X--x--x-..x-x--x", "X-xx..x-x.xx.x..", "Xgxx.gx-x.xxgx.x" },
          31, 1.0f, 0.50f, 0.35f, 0.35f, 0.20f, 0.35f, 0.45f, 0.25f, 0.10f, 0.75f, 0.20f, 106, "Afro Bass", 8 },

        // ---------------------------------------------------------------- Band
        { "Rock", "Band",
          { "X---X---X---X---", "X-x-x-x-X-x-x-x-", "x-x-x-x-x-x-x-x-", "X-xxX-xxX-x-X-xx", "XxxxX-xxXxxxX-xx" },
          31, 1.0f, 0.45f, 0.35f, 0.10f, 0.0f, 0.20f, 0.35f, 0.05f, 0.0f, 0.75f, 0.0f, 120, "Rock Pick", 11 },
        { "Metal", "Band",
          { "X-x-X-x-X-x-X-x-", "X-xxX-xxX-xxX-xx", "Xxx-Xxx-Xxx-Xxxx", "xxxxxxxxxxxxxxxx", "XxxxXxxxXxxxXxXx" },
          28, 1.0f, 0.30f, 0.25f, 0.0f, 0.0f, 0.15f, 0.25f, 0.0f, 0.0f, 0.60f, 0.0f, 150, "Metal Drive", 6 },

        // ---------------------------------------------------------------- Atmospheric
        { "Ambient", "Atmospheric",
          { "X---------------", "X-------x-------", "X-----------x---", "X-------x---x---", "X-----x-x---x---" },
          31, 1.0f, 0.55f, 0.30f, 0.30f, 0.25f, 0.30f, 0.40f, 0.10f, 0.40f, 0.98f, 0.0f, 80, "Ambient Sub Pad", 14 },
    };
    return g;
}

int genreIndexByName (const char* name)
{
    const auto& g = genres();
    for (size_t i = 0; i < g.size(); ++i)
        if (std::strcmp (g[i].name, name) == 0) return (int) i;
    return 0;
}
} // namespace ab8
