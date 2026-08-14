#include <pebble.h>

// ============================================================
// Dunescape - Saharan dune watchface
// ============================================================

// --- Debug: 1 = fast day cycle (1 sim-min/sec), 0 = real time ---
#define DEBUG_FAST_FORWARD 0

#define MAX_W 264
#define MAX_STARS 140
#define STAR_DENSITY 22   // stars per 10000 pixels of sky
// The Milky Way, as a band of crowded stars rather than a glow. At this
// resolution a glow would be a smudge, and it would cost the sky its
// one-colour-per-row rendering, which is what keeps it cheap.
#define MILKY_SHARE  2    // one star in this many joins the band
// Placed low on purpose. The clock covers the upper half of the sky, so a
// band up there is simply behind it; down here it runs clear across the
// display between the date and the dune line, which is also where the Milky
// Way is at its most striking in a real desert sky.
#define MILKY_LEFT   830  // band centre at the left edge, permille of sky
#define MILKY_RIGHT  700  // ...and at the right edge
#define MILKY_SPREAD 55   // scatter either side, permille of sky
#define DEFAULT_LAT 25
#define DEFAULT_LON -6
#define DEFAULT_TIMESIZE 1 // 0 = small, 1 = medium, 2 = large
#define DEFAULT_WIND 2     // see WIND_SCALE below
#define DEFAULT_SAND 0     // Sahara gold; see SAND_PAL
#define DEFAULT_TINT 4     // emery only; see TINT_R/G/B
#define PERSIST_KEY_LAT 0
#define PERSIST_KEY_LON 1
#define PERSIST_KEY_TIMESIZE 2
#define PERSIST_KEY_WIND 3
#define PERSIST_KEY_SAND 4
#define PERSIST_KEY_TINT 5
static int32_t s_lat = DEFAULT_LAT;
static int32_t s_lon = DEFAULT_LON; // degrees east, -180..180
static int32_t s_lon_correction = 0; // minutes offset for solar time
static int32_t s_time_size = DEFAULT_TIMESIZE;
static int32_t s_wind = DEFAULT_WIND;
static int32_t s_sand = DEFAULT_SAND;
static int32_t s_tint = DEFAULT_TINT;

// How fast the dunes drift and reshape, as a permille multiplier on the
// original rate. The dominant ridge wave takes about 5 hours to travel a
// full cycle at 1000.
//
// The top of the ladder is bounded by the redraw interval rather than by
// taste: the watchface only repaints once a minute, so anything quicker than
// a couple of pixels of drift per repaint stops reading as wind and starts
// reading as the display glitching.
//
//                full cycle   moved per day   drift per redraw
//   0 Calm         8.6 days             12%            0.03 px
//   1 Harmattan    2.7 days             37%            0.08 px
//   2 Sirocco        20.5 h            117%            0.25 px
//   3 Shamal          6.5 h            370%            0.80 px
//   4 Haboob          2.1 h           1169%            2.53 px
#define WIND_LEVELS 5
static const uint16_t WIND_SCALE[WIND_LEVELS] = {25, 79, 250, 791, 2500};

// --- Settings ---
#define BT_VIBRATE true

// --- Feature flags ---
// Set to 1 to enable, 0 to disable. Use PBL_IF_COLOR_ELSE or
// PBL_IF_BW_ELSE to target specific devices.
#define FEAT_SUN_DISC     1
#define FEAT_MOON_DISC    1
#define FEAT_HORIZON_GLOW PBL_IF_COLOR_ELSE(1, 0)

// Sun/moon disc sizing
#define DISC_RADIUS_BASE 6
// Moon phase offset is now computed dynamically from the real lunar cycle

// --- Time face ---
// The time is drawn in Oswald Bold, subset to digits and the colon, built
// at three fixed pixel heights per platform. The number in a font resource
// name is its nominal pixel height, which is also its line height, so the
// same value doubles as the layout metric.
//
// Sizes are chosen so the widest string ("23:59") clears the display width
// -- on the round platforms, the chord at the top of the digits rather than
// the full diameter -- and so the tallest glyph stays inside the platform's
// MAX_FONT_GLYPH_SIZE budget (256 bytes, 512 on emery/gabbro).
#if PBL_DISPLAY_WIDTH >= 260          // gabbro: 260x260 round
  #define TIME_FONT_ID_S  RESOURCE_ID_FONT_DUNE_44
  #define TIME_FONT_ID_M  RESOURCE_ID_FONT_DUNE_58
  #define TIME_FONT_ID_L  RESOURCE_ID_FONT_DUNE_74
  static const uint8_t TIME_FONT_H[3]   = {44, 58, 74};
  static const uint8_t TIME_FONT_TOP[3] = {20, 26, 34};
  static const char *const DATE_FONT[3] = {
    FONT_KEY_GOTHIC_28_BOLD, FONT_KEY_GOTHIC_28_BOLD, FONT_KEY_GOTHIC_28_BOLD };
  static const uint8_t DATE_HT[3]       = {32, 32, 32};
  #define AMPM_FONT_KEY   FONT_KEY_GOTHIC_24_BOLD
  #define AMPM_H          26
  #define EDGE_INSET      34
#elif PBL_DISPLAY_WIDTH >= 200        // emery: 200x228
  #define TIME_FONT_ID_S  RESOURCE_ID_FONT_DUNE_42
  #define TIME_FONT_ID_M  RESOURCE_ID_FONT_DUNE_57
  #define TIME_FONT_ID_L  RESOURCE_ID_FONT_DUNE_76
  static const uint8_t TIME_FONT_H[3]   = {42, 57, 76};
  static const uint8_t TIME_FONT_TOP[3] = {11, 7, 6};
  static const char *const DATE_FONT[3] = {
    FONT_KEY_GOTHIC_24_BOLD, FONT_KEY_GOTHIC_24_BOLD, FONT_KEY_GOTHIC_24_BOLD };
  static const uint8_t DATE_HT[3]       = {28, 28, 28};
  #define AMPM_FONT_KEY   FONT_KEY_GOTHIC_18_BOLD
  #define AMPM_H          20
  #define EDGE_INSET      8
#elif PBL_DISPLAY_WIDTH >= 180        // chalk: 180x180 round
  #define TIME_FONT_ID_S  RESOURCE_ID_FONT_DUNE_34
  #define TIME_FONT_ID_M  RESOURCE_ID_FONT_DUNE_42
  #define TIME_FONT_ID_L  RESOURCE_ID_FONT_DUNE_56
  static const uint8_t TIME_FONT_H[3]   = {34, 42, 56};
  static const uint8_t TIME_FONT_TOP[3] = {14, 20, 30};
  static const char *const DATE_FONT[3] = {
    FONT_KEY_GOTHIC_24_BOLD, FONT_KEY_GOTHIC_24_BOLD, FONT_KEY_GOTHIC_24_BOLD };
  static const uint8_t DATE_HT[3]       = {28, 28, 28};
  #define AMPM_FONT_KEY   FONT_KEY_GOTHIC_18_BOLD
  #define AMPM_H          20
  #define EDGE_INSET      26
#else                                 // 144x168: aplite, basalt, diorite, flint
  #define TIME_FONT_ID_S  RESOURCE_ID_FONT_DUNE_30
  #define TIME_FONT_ID_M  RESOURCE_ID_FONT_DUNE_38
  #define TIME_FONT_ID_L  RESOURCE_ID_FONT_DUNE_54
  static const uint8_t TIME_FONT_H[3]   = {30, 38, 54};
  static const uint8_t TIME_FONT_TOP[3] = {10, 7, 3};
  // The date drops to a smaller face at the two smaller clock sizes. On a
  // 144px display a 21px date alongside a 30px clock reads as competing with
  // it rather than sitting under it.
  static const char *const DATE_FONT[3] = {
    FONT_KEY_GOTHIC_18_BOLD, FONT_KEY_GOTHIC_18_BOLD, FONT_KEY_ROBOTO_CONDENSED_21 };
  static const uint8_t DATE_HT[3]       = {20, 20, 24};
  #define AMPM_FONT_KEY   FONT_KEY_GOTHIC_14
  #define AMPM_H          16
  #define EDGE_INSET      4
#endif

// Gap between the bottom of the time's line box and the top of the date
#define DATE_GAP 2

// These were once forked for emery, to compensate for its cold panel by
// hand. That is now the blue tint correction's job -- see TINT_R/G/B -- and
// doing it in one adjustable place beats three fixed ones, so the palette is
// the same on every platform again and the wearer sets how far it is warmed.
#define SUNSET_SKY_BLUE 60
#define SAND_WARM       0
#define GLOW_BLEND      400

// Scrim: the sky (and sand, where it reaches) is darkened behind the time
// and date so the text stays legible against a bright midday sky on the
// washed-out hardware displays. Full strength from the top of the screen
// down to the bottom of the text block, then faded out over SCRIM_FADE_DIV
// of the display height so there is no visible edge.
#define SCRIM_PEAK 380       // 0-1000, fraction of brightness removed
#define SCRIM_FADE_DIV 3     // fade distance = H / SCRIM_FADE_DIV

// --- Trig (int64_t intermediates) ---

static int32_t fp_sin(int32_t deg_k) {
  int32_t a = (int32_t)((int64_t)deg_k * TRIG_MAX_ANGLE / 360000);
  return (int32_t)((int64_t)sin_lookup(a) * 1000 / TRIG_MAX_RATIO);
}

static int32_t fp_cos(int32_t deg_k) {
  int32_t a = (int32_t)((int64_t)deg_k * TRIG_MAX_ANGLE / 360000);
  return (int32_t)((int64_t)cos_lookup(a) * 1000 / TRIG_MAX_RATIO);
}

static int32_t fp_asin(int32_t x) {
  if (x < -1000) x = -1000;
  if (x > 1000) x = 1000;
  if (x < 0) return -fp_asin(-x);
  int32_t target = (int32_t)((int64_t)x * TRIG_MAX_RATIO / 1000);
  int32_t lo = 0, hi = TRIG_MAX_ANGLE / 4;
  for (int i = 0; i < 16; i++) {
    int32_t mid = (lo + hi) / 2;
    if (sin_lookup(mid) < target) lo = mid; else hi = mid;
  }
  return (int32_t)((int64_t)(lo + hi) / 2 * 360000 / TRIG_MAX_ANGLE);
}

static int32_t np_sin(int32_t rad_k) {
  return fp_sin((int32_t)((int64_t)rad_k * 180000 / 3142));
}
static int32_t np_cos(int32_t rad_k) {
  return fp_cos((int32_t)((int64_t)rad_k * 180000 / 3142));
}

static int32_t clamp32(int32_t v, int32_t lo, int32_t hi) {
  return (v < lo) ? lo : (v > hi) ? hi : v;
}

// --- Globals ---
static Window *s_window;
static Layer *s_canvas;
static struct tm s_time;
static int s_day_minute;
static int s_day_of_year;
static uint32_t s_total_minutes;
static bool s_bt_connected;
static int s_battery_pct;
static int32_t s_moon_illum; // 0 = new moon, 1000 = full moon

#if DEBUG_FAST_FORWARD
static int s_sim_minute;
#endif

static int16_t s_star_x[MAX_STARS];
static int16_t s_star_y[MAX_STARS];
static uint8_t s_star_type[MAX_STARS];
static uint8_t s_star_mag[MAX_STARS];   // 0 faintest, 255 brightest
static int s_nstars;

static int16_t s_ridge[MAX_W];
static int16_t s_ridge_ry[MAX_W];    // ridge before rounding to a screen row
static int16_t s_ridge_slope[MAX_W]; // 1/64 of a row per column

static GFont s_time_font;
static int32_t s_dune_phase; // wind-driven drift of the dune surface
static int s_scrim_bot;   // rows at or above this get the full scrim
static int s_scrim_fade;  // rows over which the scrim fades to nothing

// Scrim strength at a given row, 0 (clear) to SCRIM_PEAK (darkest)
static int32_t scrim_at(int py) {
  if (py <= s_scrim_bot) return SCRIM_PEAK;
  int d = py - s_scrim_bot;
  if (d >= s_scrim_fade) return 0;
  return (int32_t)SCRIM_PEAK * (s_scrim_fade - d) / s_scrim_fade;
}

// --- Dune surface ---
// The sand is a lit heightfield, not a flat wash with a ripple painted on.
// Height is a sum of plane waves over a ground plane:
//
//   h(X, Z) = SUM  A[i] * sin( F[i]*Z + G[i]*X + drift )
//
// Z is distance from the viewer and X is world-lateral. Two waves of slightly
// different heading sum into the scalloped, crescent-edged crests of a
// barchanoid ridge field; the third is fine ripple detail.
//
// Because each phase is linear in world position, and world position along a
// screen row is itself linear in the pixel index, the phase advances by a
// constant step across a row. So the inner loop needs no trig at all: one
// table lookup and a couple of multiplies per wave. Both partial derivatives
// share the same cosine, which is what makes the normal cheap.
// The visible sand is the near flank of the dune whose crest is the skyline,
// so it is built as an extrusion of that crest rather than as a pattern laid
// underneath it. For a column, the surface is a function of u alone -- the
// rows below that column's own crest:
//
//   dh/dZ = flank(u) + a broad swell
//   dh/dX = dh/dZ * (screen slope of the crest) + the swell's own gradient
//
// The first term of dh/dX is the chain rule through u = y - crest(x). With h
// a function of u only, that term *is* the extrusion: the flank tilts with
// the crest, and the tilt fades as the flank flattens, so the dune's lobes
// run down from the crest and die out towards the viewer.
//
// There are deliberately no sand ripples. Real crenellations form on the
// shallow slopes of a dune and are a fine detail; at the distance this
// landscape is drawn from they fall below the pixel pitch, and drawing them
// anyway turns the flank into rock strata.
#define FLANK_SLOPE 560     // steepness just under the crest
#define FLANK_LEN_N 13      // flank flattens over FLANK_LEN_N/10 of the sand
#define CREST_TILT 3400     // how hard the crest's own slope tilts the flank
#define SWELL_AX 310        // broad swells running down the fall line
#define SWELL_AU 140
#define SWELL_CYC_X 8       // swells across the display, in tenths of a cycle
#define SWELL_FLOOR 300     // how much of the swell survives at the far foot
#define DUNE_RELIEF 1850            // how hard the relief bites into the light
#define DUNE_KEY 420                // weight of the flat-ground term
#define DUNE_AMBIENT 130            // floor, so lee faces are dark but not flat
// Aerial perspective. Kept light: the blend is towards the sky, so at any
// strength it pulls warm sand towards neutral, and the display has too few
// levels per channel to absorb that without going grey.
#define DUNE_HAZE 90
#define DUNE_PHASE_BITS 16          // phase is in 1/65536 of a turn
#define FLANK_TAB 256               // indexed by rows below the crest

static const int16_t SIN_LUT[256] = {

      0,    25,    49,    74,    98,   122,   147,   171,
    195,   219,   243,   267,   290,   314,   337,   360,
    383,   405,   428,   450,   471,   493,   514,   535,
    556,   576,   596,   615,   634,   653,   672,   690,
    707,   724,   741,   757,   773,   788,   803,   818,
    831,   845,   858,   870,   882,   893,   904,   914,
    924,   933,   942,   950,   957,   964,   970,   976,
    981,   985,   989,   992,   995,   997,   999,  1000,
   1000,  1000,   999,   997,   995,   992,   989,   985,
    981,   976,   970,   964,   957,   950,   942,   933,
    924,   914,   904,   893,   882,   870,   858,   845,
    831,   818,   803,   788,   773,   757,   741,   724,
    707,   690,   672,   653,   634,   615,   596,   576,
    556,   535,   514,   493,   471,   450,   428,   405,
    383,   360,   337,   314,   290,   267,   243,   219,
    195,   171,   147,   122,    98,    74,    49,    25,
      0,   -25,   -49,   -74,   -98,  -122,  -147,  -171,
   -195,  -219,  -243,  -267,  -290,  -314,  -337,  -360,
   -383,  -405,  -428,  -450,  -471,  -493,  -514,  -535,
   -556,  -576,  -596,  -615,  -634,  -653,  -672,  -690,
   -707,  -724,  -741,  -757,  -773,  -788,  -803,  -818,
   -831,  -845,  -858,  -870,  -882,  -893,  -904,  -914,
   -924,  -933,  -942,  -950,  -957,  -964,  -970,  -976,
   -981,  -985,  -989,  -992,  -995,  -997,  -999, -1000,
  -1000, -1000,  -999,  -997,  -995,  -992,  -989,  -985,
   -981,  -976,  -970,  -964,  -957,  -950,  -942,  -933,
   -924,  -914,  -904,  -893,  -882,  -870,  -858,  -845,
   -831,  -818,  -803,  -788,  -773,  -757,  -741,  -724,
   -707,  -690,  -672,  -653,  -634,  -615,  -596,  -576,
   -556,  -535,  -514,  -493,  -471,  -450,  -428,  -405,
   -383,  -360,  -337,  -314,  -290,  -267,  -243,  -219,
   -195,  -171,  -147,  -122,   -98,   -74,   -49,   -25,
};
// Flank slope, and how much of the broad swell survives, as functions of the
// rows below the crest. Rebuilt each frame because both depend on how tall
// the sand is.
static int16_t s_flank[FLANK_TAB];
static int16_t s_decay[FLANK_TAB];

static void build_flank_tables(int sand_rows) {
  int32_t len = sand_rows * FLANK_LEN_N / 10;
  if (len < 8) len = 8;
  for (int u = 0; u < FLANK_TAB; u++) {
    int32_t inv = 1000 - (int32_t)u * 1000 / len;
    if (inv < 0) inv = 0;
    // Quadratic falloff: steep just under the crest, easing to near flat
    s_flank[u] = (int16_t)(FLANK_SLOPE * inv / 1000 * inv / 1000);
    s_decay[u] = (int16_t)(SWELL_FLOOR + (1000 - SWELL_FLOOR) * inv / 1000);
  }
}

static int32_t lut_cos(int32_t phase) {
  return SIN_LUT[((phase >> (DUNE_PHASE_BITS - 8)) + 64) & 0xFF];
}

// --- Dither ---
static const int8_t BAYER[4][4] = {
  {-24,  8,-16, 16},
  { 24, -8, 32,  0},
  {-12, 20, -4, 28},
  { 36,-20, 12,-28}
};

static uint8_t dq(int val, int dither) {
  int v = val + dither;
  if (v < 43)  return 0x00;
  if (v < 128) return 0x55;
  if (v < 213) return 0xAA;
  return 0xFF;
}

// --- Screen tint correction ---
// The Pebble Time 2's panel sits well to the blue of the original Time's. Put
// the two side by side on the same scene and the sand that reads as warm gold
// on a Time comes out lavender-grey on a Time 2; the backlight pushes it
// further still. That is a white balance problem, so it gets a white balance
// answer: scale each channel by the inverse of the panel's own gain, before
// quantising, so the colour that leaves the display is the one that was
// designed. Applied here rather than to the palettes because it has to reach
// the sky, the sand, the sun, the glow and the stars alike.
//
// Emery only. The cast varies from panel to panel and only the wearer can
// judge their own, so this is a setting rather than a constant, and it is the
// only warming the platform gets: the palette itself is now identical
// everywhere. The gains are deliberately not symmetric -- red is lifted
// slightly to make up the brightness the other two lose, which is what keeps
// the corrected scene from simply going dim as well as warm.
//
// Off is the raw palette, which on a Time 2 is cold. The default is the step
// that matches an original Pebble Time held beside it, measured on the pale
// gypsum sand, which shows the cast worst of the four.
#define TINT_LEVELS 7
#if defined(PBL_PLATFORM_EMERY)
static const uint16_t TINT_R[TINT_LEVELS] =
  {1000, 1015, 1032, 1051, 1072, 1095, 1120};
static const uint16_t TINT_G[TINT_LEVELS] =
  {1000,  978,  955,  930,  903,  874,  843};
static const uint16_t TINT_B[TINT_LEVELS] =
  {1000,  890,  780,  670,  560,  450,  340};
#endif

static GColor dgc(int r, int g, int b, int px, int py) {
#if defined(PBL_COLOR)
  int d = BAYER[py & 3][px & 3];
#if defined(PBL_PLATFORM_EMERY)
  // dq() saturates above 213, so the lifted red needs no clamp of its own.
  if (s_tint > 0) {
    r = r * TINT_R[s_tint] / 1000;
    g = g * TINT_G[s_tint] / 1000;
    b = b * TINT_B[s_tint] / 1000;
  }
#endif
  return GColorFromRGB(dq(r, d), dq(g, d), dq(b, d));
#else
  int lum = (r * 3 + g * 6 + b) / 10;
  int d = BAYER[py & 3][px & 3] * 2;
  return (lum + d > 128) ? GColorWhite : GColorBlack;
#endif
}

// --- Longitude correction ---
// Compute offset in minutes between configured longitude's solar time
// and the local clock. Solar noon at longitude L occurs at UTC 12:00 - L*4min.
// Local clock = UTC + tz_offset. So correction = L*4 - tz_offset.
static void update_lon_correction(void) {
  time_t now = time(NULL);
  struct tm utc_tm, loc_tm;
  utc_tm = *gmtime(&now);
  loc_tm = *localtime(&now);
  int32_t tz_offset = (loc_tm.tm_hour - utc_tm.tm_hour) * 60
                    + (loc_tm.tm_min - utc_tm.tm_min);
  // Handle day boundary
  if (tz_offset > 720) tz_offset -= 1440;
  if (tz_offset < -720) tz_offset += 1440;
  s_lon_correction = s_lon * 4 - tz_offset;
}

// --- Sky geometry ---
// Altitude of any body, given its hour angle and declination. Both in
// millidegrees, as everything else here is.
static int32_t body_altitude(int32_t ha, int32_t decl) {
  int32_t sin_alt = (int32_t)(
    (int64_t)fp_sin(s_lat * 1000) * fp_sin(decl) / 1000 +
    (int64_t)fp_cos(s_lat * 1000) * fp_cos(decl) / 1000 * fp_cos(ha) / 1000
  );
  return fp_asin(clamp32(sin_alt, -1000, 1000));
}

// Where a body sits across the display, from its hour angle
static int32_t body_x_world(int32_t ha) {
  return 5000 + (int32_t)((int64_t)5500 * fp_sin(ha) / 1000);
}

static int32_t sun_hour_angle(int minute) {
  return (minute - 720 + s_lon_correction) * 250;
}

static int32_t sun_declination(int doy) {
  int32_t day_ang = (int32_t)((int64_t)360000 * (doy - 81) / 365);
  return (int32_t)((int64_t)23450 * fp_sin(day_ang) / 1000);
}

// --- Moon phase ---
// Returns millidays into the lunar cycle (0 = new moon, ~14765 = full moon)
static int32_t compute_moon_phase(struct tm *t) {
  int y = t->tm_year + 1900;
  int m = t->tm_mon + 1;
  int d = t->tm_mday;
  // Julian Day Number (integer formula)
  int a = (14 - m) / 12;
  int adj_y = y + 4800 - a;
  int adj_m = m + 12 * a - 3;
  int jdn = d + (153 * adj_m + 2) / 5 + 365 * adj_y
            + adj_y / 4 - adj_y / 100 + adj_y / 400 - 32045;
  // Days since reference new moon (Jan 6, 2000 = JDN 2451551)
  int32_t days_since = jdn - 2451551;
  // Synodic period: 29.531 days = 29531 millidays
  int32_t millidays = days_since * 1000;
  int32_t phase_md = millidays % 29531;
  if (phase_md < 0) phase_md += 29531;
  return phase_md;
}

// A moon's angular distance from the sun is its phase: a new moon sits with
// the sun, first quarter trails it by a quarter turn, a full moon is
// opposite. So elongation falls straight out of the phase, and the moon's
// hour angle is the sun's less that -- which is why the moon rises later
// each day and why a crescent is only ever seen near dawn or dusk.
static int32_t moon_elongation(int32_t phase_md) {
  return (int32_t)((int64_t)360000 * phase_md / 29531);
}

// The moon's own declination, from its ecliptic longitude -- roughly the
// sun's plus the elongation. This ignores the moon's 5 degree orbital
// inclination, which is worth a couple of pixels of disc position at this
// scale. Deliberate, not an oversight.
static int32_t moon_declination(int doy, int32_t elong) {
  int32_t day_ang = (int32_t)((int64_t)360000 * (doy - 81) / 365);
  return (int32_t)((int64_t)23450 * fp_sin(day_ang + elong) / 1000);
}

// --- Disc screen position ---
static int disc_screen_x(int32_t world_x, int W) {
  return (int)(world_x * W / 10000);
}

static int disc_screen_y(int32_t alt_mdeg, int horizon_y, int H) {
  int sky_height = horizon_y;
  int y = horizon_y - (int)((int64_t)alt_mdeg * sky_height / 90000);
  return clamp32(y, 0, H - 1);
}

// Direction a body lights the scene from. Below the horizon it is clamped to
// grazing rather than lighting from underneath, which is what an afterglow
// does: the sky above where the sun set is still the bright part.
static void light_vector(int32_t body_alt, int32_t body_ha,
                         int32_t *up, int32_t *x, int32_t *z) {
  int32_t a = (body_alt < 0) ? 0 : body_alt;
  // Floor the horizontal component. A truly overhead sun lights every face
  // equally and the relief vanishes at the brightest part of the day, which
  // is accurate and looks like nothing at all.
  int32_t horiz = fp_cos(a);
  if (horiz < 620) horiz = 620;
  *up = fp_sin(a);
  *x = (int32_t)((int64_t)horiz * fp_sin(body_ha) / 1000);
  *z = (int32_t)((int64_t)horiz * fp_cos(body_ha) / 1000);
}

// Moonlight as a fraction of what a full moon gives. Brightness is markedly
// non-linear in the illuminated fraction -- a half moon gives nowhere near
// half the light of a full one, and a thin crescent is next to nothing -- so
// square the fraction rather than using it directly. A full moon in the
// Sahara is bright enough to walk by; a quarter moon is not.
static int32_t moon_light(void) {
  return s_moon_illum * s_moon_illum / 1000;
}

// --- Colour ---
typedef struct { int16_t r, g, b; } Col;

static Col col_lerp(Col a, Col b, int32_t f) {
  f = clamp32(f, 0, 1000);
  return (Col){
    (int16_t)(a.r + (b.r - a.r) * f / 1000),
    (int16_t)(a.g + (b.g - a.g) * f / 1000),
    (int16_t)(a.b + (b.b - a.b) * f / 1000)
  };
}

// Darken a colour by the scrim strength at row py
static Col col_scrim(Col c, int py) {
  int32_t s = scrim_at(py);
  if (s == 0) return c;
  int32_t k = 1000 - s;
  return (Col){(int16_t)(c.r * k / 1000),
               (int16_t)(c.g * k / 1000),
               (int16_t)(c.b * k / 1000)};
}

// Whole-colour form of the tint correction, for the few paths that quantise
// without dithering -- low battery mode's flat fills, and the stars, which
// have a quantiser of their own so that they never fall to black.
#if defined(PBL_PLATFORM_EMERY)
static Col tint_col(Col c) {
  if (s_tint <= 0) return c;
  return (Col){(int16_t)(c.r * TINT_R[s_tint] / 1000),
               (int16_t)(c.g * TINT_G[s_tint] / 1000),
               (int16_t)(c.b * TINT_B[s_tint] / 1000)};
}
#else
#define tint_col(c) (c)
#endif

// --- Sand palettes ---
// Ergs differ enormously in colour, so the location picker chooses one of
// these rather than only setting the sun's timing.
//
// Night is deliberately not varied. Moonlight desaturates everything, so a
// rust dune and a gypsum one look much alike under it, and the night palette
// is already doing work for the moon's phase.
//
// Every pair below was checked against the display's four levels per channel
// before being committed to. The warm ends stay clear of the boundaries where
// a channel dithers between two levels and reads as the desaturated average.
#define SAND_VARIANTS 4
typedef struct { Col day_dk, day_lt, set_dk, set_lt; } SandPal;
static const SandPal SAND_PAL[SAND_VARIANTS] = {
  // Sahara gold -- also Arabia and the Thar. The default.
  { {105, 72, 12}, {255, 246, 178}, {70, 42, 18}, {255, 205, 105 - SAND_WARM} },
  // Namib red -- also the Simpson and Erg Chebbi. Lit sand lands on a solid
  // (FF,AA,55) in every dither cell, which is why it reads as proper rust.
  { { 85, 35, 10}, {255, 170,  85}, {58, 24, 10}, {255, 150,  70 - SAND_WARM} },
  // Gypsum white -- White Sands and the Taklamakan. Neutral here is wanted,
  // not a fault: gypsum in shadow really is blue-grey.
  { { 85, 92,120}, {255, 252, 245}, {62, 58, 70}, {255, 215, 175 - SAND_WARM} },
  // Atacama stone -- also the Tengger
  { { 68, 62, 52}, {228, 216, 190}, {52, 44, 36}, {245, 195, 150 - SAND_WARM} },
};

// --- Palette ---
// Sun altitudes at which the sky and the sand finish returning to their
// daytime colours. The sand's is far higher on purpose -- see get_pal().
#define SKY_DAY_ALT  15000
#define SAND_DAY_ALT 28000

typedef struct { Col sky_top, sky_bot, sand_dk, sand_lt; } Pal;

static Pal get_pal(int32_t alt) {
  // Night sky and sand brightness varies with moon phase
  int32_t mi = s_moon_illum;
  int32_t ml = moon_light();
  Col NT = {(int16_t)(0 + mi * 8 / 1000),
            (int16_t)(0 + mi * 8 / 1000),
            (int16_t)(20 + mi * 15 / 1000)};
  Col NB = {(int16_t)(10 + mi * 10 / 1000),
            (int16_t)(10 + mi * 10 / 1000),
            (int16_t)(40 + mi * 15 / 1000)};
  // Moonlit sand is blue, and has to be pushed well into blue to stay that
  // way: with the channels only 12 apart the difference did not survive
  // quantising to four levels, and eleven of the sixteen dither cells came
  // out neutral grey. Night rendered as though the watch had no colour.
  Col ND = {(int16_t)(22 + ml * 38 / 1000),
            (int16_t)(26 + ml * 38 / 1000),
            (int16_t)(78 + ml * 57 / 1000)};
  Col NL = {(int16_t)(80 + ml * 95 / 1000),
            (int16_t)(86 + ml * 95 / 1000),
            (int16_t)(152 + ml * 103 / 1000)};
  const SandPal *sp = &SAND_PAL[clamp32(s_sand, 0, SAND_VARIANTS - 1)];
  Col ST = {60,20,60},   SB = {255,120,SUNSET_SKY_BLUE};
  Col SD = sp->set_dk,   SL = sp->set_lt;
  Col DT = {30,100,200}, DB = {150,210,255};
  // The lit and shaded ends are deliberately far apart: each channel only has
  // four levels, so a narrow range collapses to a single step once dithered.
  Col DD = sp->day_dk,   DL = sp->day_lt;

  if (alt < -12000)
    return (Pal){NT, NB, ND, NL};
  if (alt < 2000) {
    int32_t f = (alt + 12000) * 1000 / 14000;
    return (Pal){col_lerp(NT,ST,f), col_lerp(NB,SB,f),
                 col_lerp(ND,SD,f), col_lerp(NL,SL,f)};
  }
  // The sky goes back to blue well before the ground loses its warmth. Sky
  // colour is scattered light, which turns as soon as the sun is clear of the
  // horizon; sand colour is the direct beam, and that stays warm while the
  // sun is still low. Running both off one crossover made the golden hour
  // about as long as it takes to notice it.
  int32_t f_sky  = clamp32((alt - 2000) * 1000 / (SKY_DAY_ALT - 2000), 0, 1000);
  int32_t f_sand = clamp32((alt - 2000) * 1000 / (SAND_DAY_ALT - 2000), 0, 1000);
  return (Pal){col_lerp(ST,DT,f_sky),  col_lerp(SB,DB,f_sky),
               col_lerp(SD,DD,f_sand), col_lerp(SL,DL,f_sand)};
}

static const Col STARCOL[] = {
  {230,240,255},{255,250,240},{255,245,230},{255,235,220},
  {255,225,225},{255,240,245},{235,255,240},{245,240,255}
};

// --- Stars ---
static void init_stars(int w, int h) {
  uint32_t rs = 99887766;
  s_nstars = 0;
  int n = w * h * STAR_DENSITY / 10000;
  if (n > MAX_STARS) n = MAX_STARS;
  int sky_h = h * 2 / 3;
  int spread = sky_h * MILKY_SPREAD / 1000;
  if (spread < 1) spread = 1;

  for (int i = 0; i < n; i++) {
    rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5;
    int x = rs % w;
    rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5;
    int y;
    if (i % MILKY_SHARE == 0) {
      int centre = (MILKY_LEFT + (MILKY_RIGHT - MILKY_LEFT) * x / w)
                   * sky_h / 1000;
      y = centre + (int)(rs % (2 * spread + 1)) - spread;
      y = clamp32(y, 0, sky_h - 1);
    } else {
      y = rs % sky_h;
    }
    s_star_x[i] = (int16_t)x;
    s_star_y[i] = (int16_t)y;
    rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5;
    s_star_type[i] = rs % 8;
    rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5;
    // Skewed towards the faint end, as a real sky is
    s_star_mag[i] = (uint8_t)((rs & 0xFF) * (rs >> 8 & 0xFF) / 255);
    s_nstars++;
  }
}

// --- Ridge ---
static void compute_ridge(int W, int H) {
  // Driven by absolute time rather than minutes since launch, so the dunes
  // carry on from where they were instead of snapping back to their starting
  // shape every time the watchface is reloaded. At the slower wind settings a
  // reset would otherwise undo hours of drift.
#if DEBUG_FAST_FORWARD
  int64_t tm = (int64_t)s_total_minutes;
#else
  int64_t tm = (int64_t)(time(NULL) / 60);
#endif
  int32_t scale = WIND_SCALE[clamp32(s_wind, 0, WIND_LEVELS - 1)];

  // Wrapped at a full turn (2*pi milli-radians, times the 1000 the arguments
  // are scaled by) so the phase cannot overflow however long the watch has
  // been up, or how fast the wind is set.
  int32_t p1 = (int32_t)((tm * 20400 * scale / 1000) % 6283000);
  int32_t p2 = (int32_t)((tm * 10200 * scale / 1000) % 6283000);

  // The dune surface migrates with the same wind, a full cycle in about the
  // same time the skyline takes to travel one of its own.
  s_dune_phase = (int32_t)((tm * 240 * scale / 1000) % 65536);

  for (int px = 0; px < W; px++) {
    int32_t wx = (int32_t)px * 10000 / W;
    int32_t arg1 = (wx * 400 - p1) / 1000;
    int32_t arg2 = (wx * 900 + p2) / 1000;
    int32_t ry = 6800 + 800 * np_sin(arg1) / 1000 + 400 * np_cos(arg2) / 1000;
    s_ridge_ry[px] = (int16_t)ry;
    s_ridge[px] = (int16_t)(ry * H / 10000);
  }
  // Taken from the unrounded ridge: at these amplitudes the crest moves well
  // under a row per column, so differencing the rounded value would quantise
  // the slope to 0 or +/-1 and the flank shading would come out in blocks.
  for (int px = 1; px < W - 1; px++)
    s_ridge_slope[px] = (int16_t)((int32_t)(s_ridge_ry[px + 1] - s_ridge_ry[px - 1])
                                  * H * 32 / 10000);
  s_ridge_slope[0] = s_ridge_slope[1];
  s_ridge_slope[W - 1] = s_ridge_slope[W - 2];
}

// --- Sun / moon disc ---
// The disc is described rather than drawn directly, because it is rasterised
// twice: once into the scene, and again after the text has been drawn, to
// punch the digits through it. Both passes must agree pixel for pixel, so
// they share disc_pixel().
typedef struct {
  int cx, cy, rad;
  Col col;
  int32_t alpha;      // overall visibility, 0-1000
  int phase_dir;      // moon terminator direction, -1 or 1
  int phase_offset;   // moon terminator offset; 0 for a full disc
  Col sky_top, sky_bot;
} Disc;

// Colour of the disc at one pixel, or false if the pixel is not part of it.
static bool disc_pixel(const Disc *d, int px, int py, int W, int H, GColor *out) {
  if (px < 0 || px >= W || py < 0 || py >= H) return false;
  if (py >= s_ridge[px]) return false;

  int dx = px - d->cx;
  int dy = py - d->cy;
  int32_t dist_sq = dx * dx + dy * dy;
  int32_t rad_sq = d->rad * d->rad;
  if (dist_sq > rad_sq) return false;

  // Unlit part of the moon: a second circle offset across the disc
  if (d->phase_offset) {
    int sdx = dx - d->phase_dir * d->phase_offset;
    if (sdx * sdx + dy * dy <= rad_sq) return false;
  }

  int32_t edge_f = clamp32((rad_sq - dist_sq) * 1000 / (rad_sq / 3 + 1), 0, 1000);
  int32_t final_alpha = d->alpha * edge_f / 1000;
  int32_t sky_f = (int32_t)py * 1000 / H;
  Col sky_here = col_scrim(col_lerp(d->sky_top, d->sky_bot, sky_f), py);
  Col blended = col_lerp(sky_here, d->col, final_alpha);
  *out = dgc(blended.r, blended.g, blended.b, px, py);
  return true;
}

static void draw_disc(GContext *ctx, const Disc *d, int W, int H) {
  for (int py = d->cy - d->rad; py <= d->cy + d->rad; py++) {
    for (int px = d->cx - d->rad; px <= d->cx + d->rad; px++) {
      GColor c;
      if (disc_pixel(d, px, py, W, H, &c)) {
        graphics_context_set_stroke_color(ctx, c);
        graphics_draw_pixel(ctx, GPoint(px, py));
      }
    }
  }
}

// Largest disc bbox plus a two pixel ring, for the snapshot buffers below
#define DISC_SNAP_MAX 24

// What the scene looked like around each disc just before the text was
// drawn. Comparing a pixel against its own earlier value is exact; testing
// it against the text colour is not, because midday sand quantises to the
// very same cream.
static uint8_t s_disc_snap[2][DISC_SNAP_MAX * DISC_SNAP_MAX];

static void snapshot_disc(GContext *ctx, const Disc *d, int slot, int W, int H) {
  int r2 = d->rad + 2;
  int n = 2 * r2 + 1;
  if (n > DISC_SNAP_MAX) n = DISC_SNAP_MAX;
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;
  for (int j = 0; j < n; j++) {
    int py = d->cy - r2 + j;
    uint8_t *dst = &s_disc_snap[slot][j * DISC_SNAP_MAX];
    if (py < 0 || py >= H) continue;
    GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, py);
    for (int i = 0; i < n; i++) {
      int px = d->cx - r2 + i;
      if (px < info.min_x || px > info.max_x) continue;
#if defined(PBL_COLOR)
      dst[i] = info.data[px];
#else
      dst[i] = (((uint8_t *)info.data)[px >> 3] >> (px & 7)) & 1;
#endif
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}

// Put the disc back on top of the clock, and ring it -- but only where the
// text is actually against it. A rim drawn all the way round appears as a
// heavy black circle tracking across the sky whether or not it has anything
// to be separated from; the ring is only there to stop the disc merging
// into the cream of a digit.
static void overlay_disc(GContext *ctx, const Disc *d, int slot, int W, int H,
                         int band_top, int band_bot, GColor dark, bool rim) {
  int r2 = d->rad + 2;
  int n = 2 * r2 + 1;
  if (n > DISC_SNAP_MAX) n = DISC_SNAP_MAX;

  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;

  for (int j = 0; j < n; j++) {
    int py = d->cy - r2 + j;
    if (py < band_top || py > band_bot || py < 0 || py >= H) continue;
    const uint8_t *was = &s_disc_snap[slot][j * DISC_SNAP_MAX];
    GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, py);

    for (int i = 0; i < n; i++) {
      int px = d->cx - r2 + i;
      if (px < info.min_x || px > info.max_x) continue;

      GColor c;
      if (disc_pixel(d, px, py, W, H, &c)) {
#if defined(PBL_COLOR)
        info.data[px] = c.argb;
#else
        uint8_t *row = (uint8_t *)info.data;
        uint8_t m = 1 << (px & 7);
        if (gcolor_equal(c, GColorWhite)) row[px >> 3] |= m;
        else row[px >> 3] &= ~m;
#endif
        continue;
      }
      if (!rim) continue;

      // Outside the lit disc: rim it only if the text put something here
#if defined(PBL_COLOR)
      bool touched = (info.data[px] != was[i]);
#else
      uint8_t *row = (uint8_t *)info.data;
      bool touched = ((((row[px >> 3] >> (px & 7)) & 1) != was[i]));
#endif
      if (!touched) continue;

      bool near_disc = false;
      for (int ny = py - 2; ny <= py + 2 && !near_disc; ny++)
        for (int nx = px - 2; nx <= px + 2 && !near_disc; nx++)
          if (disc_pixel(d, nx, ny, W, H, &c)) near_disc = true;
      if (!near_disc) continue;

#if defined(PBL_COLOR)
      info.data[px] = dark.argb;
#else
      row[px >> 3] &= ~(1 << (px & 7));
#endif
    }
  }

  graphics_release_frame_buffer(ctx, fb);
}

// Split out of canvas_update deliberately. Held inline, this section's
// locals shared one stack frame with every other part of the render, and on
// the 64KB colour watches that frame plus the firmware's custom-font text
// rendering ran the app's stack into its guard page.
__attribute__((noinline))
static void draw_sand(GContext *ctx, int W, int H, int min_ridge, int avg_ridge,
                      const Pal *p, bool low_batt, int32_t l_up, int32_t l_x,
                      int32_t l_z, int32_t relief) {
  if (low_batt) {
    // Flat sand: single colour per row, no per-pixel shading or dithering.
    // Midpoint of the sand palette for a washed-out look.
    Col flat_sand = col_lerp(p->sand_dk, p->sand_lt, 600);
    for (int py = min_ridge; py < H; py++) {
      Col fs = tint_col(col_scrim(flat_sand, py));
#if defined(PBL_COLOR)
      GColor sand_gc = GColorFromRGB(dq(fs.r, 0), dq(fs.g, 0), dq(fs.b, 0));
#else
      int flum = (fs.r * 3 + fs.g * 6 + fs.b) / 10;
      GColor sand_gc = (flum > 128) ? GColorWhite : GColorBlack;
#endif
      for (int px = 0; px < W; px++) {
        if (py >= s_ridge[px]) {
          // Draw a horizontal run from px to end of contiguous sand
          int run_start = px;
          while (px < W - 1 && py >= s_ridge[px + 1]) px++;
          graphics_context_set_fill_color(ctx, sand_gc);
          graphics_fill_rect(ctx, GRect(run_start, py, px - run_start + 1, 1), 0, GCornerNone);
        }
      }
    }
  } else {

  // Shade the surface: dot the light against the normal of the flank,
  // n = (-dh/dX, 1, -dh/dZ). No normalisation -- steeper faces run brighter
  // and darker than they strictly should, which is the whole point on a
  // display with four levels per channel.
  build_flank_tables(H - min_ridge);
  int32_t swell_step = 65536 * SWELL_CYC_X / 10 / W;


  for (int py = min_ridge; py < H; py++) {
    int32_t wy = (int32_t)py * 10000 / H;
    int32_t row_k = 1000 - scrim_at(py);

    // Aerial perspective is keyed to the mean skyline, since it is about
    // distance rather than the shape of any one dune.
    int32_t dh = wy - (int32_t)avg_ridge * 10000 / H;
    int32_t haze = (dh < 700) ? (700 - dh) * DUNE_HAZE / 700 : 0;

    for (int px = 0; px < W; px++) {
      int rpx = s_ridge[px];
      if (py < rpx) continue;

      // Rows below this column's own crest -- the whole point, since every
      // term below is a function of it and so follows the crest line.
      int u = py - rpx;
      if (u >= FLANK_TAB) u = FLANK_TAB - 1;

      // The swell has no phase term in u, so it runs straight down the fall
      // line as a lobe rather than banding across the flank.
      int32_t cs = lut_cos(swell_step * px + s_dune_phase);
      int32_t sw = cs * s_decay[u] / 1000;

      int32_t dhdz = s_flank[u] + SWELL_AU * sw / 1000;
      // Note the sign. Screen y grows downwards, so a crest that climbs to
      // the right has a *falling* s_ridge, and the ground it stands on rises
      // to the right. Get this backwards and every slope is lit from the
      // wrong side: the face towards the sun goes dark and the one away from
      // it lights up.
      int32_t dhdx = SWELL_AX * sw / 1000
                   - dhdz * s_ridge_slope[px] * CREST_TILT / 100000;

      int32_t rel = (int32_t)(((int64_t)l_x * dhdx + (int64_t)l_z * dhdz)
                              / 1000);
      // The flat-ground term is held well below full weight, or an overhead
      // sun floods every face to the top of the palette and the relief
      // disappears exactly when the sand is brightest.
      int32_t lit = clamp32(l_up * DUNE_KEY / 1000 - rel * relief / 1000,
                            -1000, 1000);
      int32_t f = DUNE_AMBIENT + (lit + 1000) * (1000 - DUNE_AMBIENT) / 2000;

#if defined(PBL_BW)
      // Narrower range than the colour path: one bit per pixel only dithers
      // usefully near mid-grey, and the extremes go to solid blocks.
      int grey = 58 + f * 148 / 1000;
      if (haze) grey += (200 - grey) * haze / 1000;
      grey = grey * row_k / 1000;
      graphics_context_set_stroke_color(ctx, dgc(grey, grey, grey, px, py));
#else
      Col sand = col_lerp(p->sand_dk, p->sand_lt, f);
      if (haze) sand = col_lerp(sand, p->sky_bot, haze);
      graphics_context_set_stroke_color(ctx,
        dgc(sand.r * row_k / 1000, sand.g * row_k / 1000,
            sand.b * row_k / 1000, px, py));
#endif
      graphics_draw_pixel(ctx, GPoint(px, py));
    }
  }

  } // end if (low_batt) else
}

// --- Outlined text ---
// Pebble has no text stroke, so the string is drawn repeatedly in the
// shadow colour at offsets around the origin before the fill pass. Ring 1
// gives a 1px outline; ring 2 thickens it to 2px for the larger fonts.
static const int8_t OUT_DX[16] = {-1, 0, 1,-1, 1,-1, 0, 1,
                                  -2, 0, 2,-2, 2,-2, 0, 2};
static const int8_t OUT_DY[16] = {-1,-1,-1, 0, 0, 1, 1, 1,
                                  -2,-2,-2, 0, 0, 2, 2, 2};

static void draw_outlined(GContext *ctx, const char *txt, GFont font,
                          GRect box, GTextAlignment align,
                          GColor fg, GColor bg, int weight) {
  int n = (weight > 1) ? 16 : 8;
  graphics_context_set_text_color(ctx, bg);
  for (int i = 0; i < n; i++) {
    graphics_draw_text(ctx, txt, font,
      GRect(box.origin.x + OUT_DX[i], box.origin.y + OUT_DY[i],
            box.size.w, box.size.h),
      GTextOverflowModeTrailingEllipsis, align, NULL);
  }
  graphics_context_set_text_color(ctx, fg);
  graphics_draw_text(ctx, txt, font, box,
    GTextOverflowModeTrailingEllipsis, align, NULL);
}

// --- Time font ---
static void load_time_font(void) {
  static const uint32_t ids[3] = {
    TIME_FONT_ID_S, TIME_FONT_ID_M, TIME_FONT_ID_L
  };
  if (s_time_font) fonts_unload_custom_font(s_time_font);
  s_time_font = fonts_load_custom_font(
    resource_get_handle(ids[clamp32(s_time_size, 0, 2)]));
}

// Where the sun and moon are, and which way the light runs. Split out of
// canvas_update and kept from inlining on purpose. It is the deepest call
// chain in the app that matters here, not the tidiness: this block needs a
// couple of dozen intermediates, and while they sat in canvas_update they
// stayed on its frame for the whole of the drawing below, including the
// text rendering, which is the stack-hungriest thing the app calls. Only
// the ten values below outlive the calculation, so only those are kept.
typedef struct {
  int32_t alt, moon_alt, sx_w, moon_x_w, phase_md;
  int32_t moon_over, l_up, l_x, l_z, relief;
} Scene;
static Scene sc;
static Pal pal;

__attribute__((noinline))
static void compute_scene(int W, int H, int minute) {
  int32_t ha = sun_hour_angle(minute);
  int32_t alt = body_altitude(ha, sun_declination(s_day_of_year));
  int32_t sx_w = body_x_world(ha);

  // Moon illumination from the real lunar cycle
  int32_t phase_md = compute_moon_phase(&s_time);
  int32_t dist_from_full = phase_md - 14765;
  if (dist_from_full < 0) dist_from_full = -dist_from_full;
  if (dist_from_full > 14765) dist_from_full = 29531 - dist_from_full;
  s_moon_illum = 1000 - dist_from_full * 1000 / 14765;

  // ...and its position, which follows from that same phase rather than
  // being the sun's mirrored. A crescent now keeps company with the sun and
  // is only ever seen near dawn or dusk, as it should be.
  int32_t elong = moon_elongation(phase_md);
  int32_t moon_ha = ha - elong;
  int32_t moon_alt = body_altitude(moon_ha, moon_declination(s_day_of_year, elong));
  int32_t moon_x_w = body_x_world(moon_ha);
  pal = get_pal(alt);
  compute_ridge(W, H);

  // Light direction, as a unit-ish vector in (lateral, up, into-screen).
  // The azimuth is the hour angle, which is what places the disc on screen,
  // so the shading and the visible sun agree. After sunset the moon takes
  // over: same path, half a turn away.
  //
  // Both vectors are built, then cross-faded, rather than switching from one
  // to the other at the horizon. Switching put the light on the opposite
  // side of the sky the instant the sun set -- with the sun's strength still
  // faded in behind it, since only the strength was being blended -- so
  // shadows pointed the wrong way through sunrise and sunset, which is
  // exactly when they are longest and most obvious.
  int32_t sun_up, sun_x, sun_z, moon_up, moon_x, moon_z;
  light_vector(alt, ha, &sun_up, &sun_x, &sun_z);
  light_vector(moon_alt, moon_ha, &moon_up, &moon_x, &moon_z);

  // The sun keeps the scene until it is well down: its afterglow still lights
  // the dunes from where it set. The moon only takes over below about eight
  // degrees. Its floor stands in for starlight on a new moon.
  int32_t sun_k = clamp32((alt + 8000) * 1000 / 8000, 0, 1000);
  // A moon below the horizon lights nothing. On the nights it is down, the
  // floor is all that is left, and the dunes are as dark as the desert gets.
  int32_t moon_over = clamp32((moon_alt + 2000) * 1000 / 4000, 0, 1000);
  int32_t moon_k = (1000 - sun_k)
                 * (80 + moon_light() * moon_over / 1000 * 920 / 1000) / 1000;
  int32_t tot = sun_k + moon_k;
  if (tot < 1) tot = 1;

  int32_t l_up = (sun_up * sun_k + moon_up * moon_k) / tot;
  int32_t l_x  = (sun_x  * sun_k + moon_x  * moon_k) / tot;
  int32_t l_z  = (sun_z  * sun_k + moon_z  * moon_k) / tot;
  // Direction is normalised above; strength rides on the relief alone, so
  // the flat-ground term stays put and the night palette is not dimmed twice.
  int32_t relief = DUNE_RELIEF * (sun_k + moon_k * 780 / 1000) / 1000;
  if (relief > DUNE_RELIEF) relief = DUNE_RELIEF;

  sc.alt = alt;             sc.moon_alt = moon_alt;
  sc.sx_w = sx_w;           sc.moon_x_w = moon_x_w;
  sc.phase_md = phase_md;   sc.moon_over = moon_over;
  sc.l_up = l_up;           sc.l_x = l_x;
  sc.l_z = l_z;             sc.relief = relief;
}

// --- Render ---
static void canvas_update(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  int W = bounds.size.w;
  int H = bounds.size.h;

  if (W > MAX_W) W = MAX_W;

#if DEBUG_FAST_FORWARD
  int minute = s_sim_minute % 1440;
#else
  int minute = s_day_minute;
#endif

  // Text block layout. Computed up front because the scene below is drawn
  // with a scrim keyed to where the text lands.
  int tsz = clamp32(s_time_size, 0, 2);
  int time_h = TIME_FONT_H[tsz];
  int time_top = TIME_FONT_TOP[tsz];
  int date_h = DATE_HT[tsz];
  int date_top = time_top + time_h + DATE_GAP;
  int band_top = time_top - 2;
  int band_bot = date_top + date_h + 2;
  s_scrim_bot = date_top + date_h / 2;
  s_scrim_fade = H / SCRIM_FADE_DIV;   // provisional; retuned to the horizon

  compute_scene(W, H, minute);

  // Low battery indicator: when battery <= 20%, render the scene in flat
  // colours with no dithering -- solid sky and solid dunes, as if the
  // landscape is losing power. Also much cheaper to render.
  bool low_batt = (s_battery_pct <= 20);

  // Average ridge height (horizon reference for discs)
  int32_t ridge_sum = 0;
  for (int px = 0; px < W; px++) ridge_sum += s_ridge[px];
  int avg_ridge = (int)(ridge_sum / W);

  // Highest point of the skyline, i.e. the topmost row of sand
  int min_ridge = H;
  for (int px = 0; px < W; px++)
    if (s_ridge[px] < min_ridge) min_ridge = s_ridge[px];
  if (min_ridge < 0) min_ridge = 0;

  // Fade the scrim out before the sand starts, not at the mean skyline. It
  // exists to darken sky behind the text; over sand it only drains the
  // colour. Dimming lit sand by even a sixth drops it from a warm (FF,FF,AA)
  // into a neutral (AA,AA,AA) in some dither cells, and against a warm sky
  // that reads distinctly cold.
  s_scrim_fade = min_ridge - s_scrim_bot;
  if (s_scrim_fade < H / 8) s_scrim_fade = H / 8;

  // --- Sky ---
  int max_ridge = 0;
  for (int px = 0; px < W; px++)
    if (s_ridge[px] > max_ridge) max_ridge = s_ridge[px];
  if (max_ridge > H) max_ridge = H;

#if FEAT_HORIZON_GLOW
  int32_t glow_strength = 0;
  Col glow_col = {0, 0, 0};
  {
    int32_t abs_alt = (sc.alt < 0) ? -sc.alt : sc.alt;
    if (abs_alt < 8000) {
      glow_strength = clamp32((8000 - abs_alt) * 1000 / 8000, 0, 1000);
      if (sc.alt < 0)
        glow_col = (Col){255, 80, 30};
      else if (sc.alt < 3000) {
        int32_t f = sc.alt * 1000 / 3000;
        glow_col = col_lerp((Col){255, 90, 40}, (Col){255, 180, 80}, f);
      } else {
        int32_t f = (sc.alt - 3000) * 1000 / 5000;
        glow_col = col_lerp((Col){255, 180, 80}, (Col){200, 190, 150}, f);
      }
    }
  }
#endif

  if (low_batt) {
    // Flat sky: single colour, no gradient, no dithering.
    // Use the midpoint of the sky gradient.
    Col flat_sky = tint_col(col_lerp(pal.sky_top, pal.sky_bot, 500));
    int scrim_end = s_scrim_bot + s_scrim_fade;
    if (scrim_end > max_ridge) scrim_end = max_ridge;
    // Rows under the scrim still need a per-row colour; the rest is one fill.
    for (int py = 0; py < scrim_end; py++) {
      Col s = tint_col(col_scrim(flat_sky, py));
#if defined(PBL_COLOR)
      graphics_context_set_fill_color(ctx,
        GColorFromRGB(dq(s.r, 0), dq(s.g, 0), dq(s.b, 0)));
#else
      (void)s;
      graphics_context_set_fill_color(ctx, GColorBlack);
#endif
      graphics_fill_rect(ctx, GRect(0, py, W, 1), 0, GCornerNone);
    }
    if (scrim_end < max_ridge) {
#if defined(PBL_COLOR)
      graphics_context_set_fill_color(ctx,
        GColorFromRGB(dq(flat_sky.r, 0), dq(flat_sky.g, 0), dq(flat_sky.b, 0)));
#else
      graphics_context_set_fill_color(ctx, GColorBlack);
#endif
      graphics_fill_rect(ctx, GRect(0, scrim_end, W, max_ridge - scrim_end),
                         0, GCornerNone);
    }
  } else {
    for (int py = 0; py < max_ridge; py++) {
      int32_t f = (int32_t)py * 1000 / H;
      Col sky = col_lerp(pal.sky_top, pal.sky_bot, f);

#if FEAT_HORIZON_GLOW
      if (glow_strength > 0) {
        int dist_to_horizon = avg_ridge - py;
        if (dist_to_horizon >= 0 && dist_to_horizon < H / 3) {
          int32_t proximity = 1000 - (int32_t)dist_to_horizon * 1000 / (H / 3);
          int32_t blend = glow_strength * proximity / 1000;
          blend = blend * GLOW_BLEND / 1000;
          sky = col_lerp(sky, glow_col, blend);
        }
      }
#endif

      sky = col_scrim(sky, py);

      GColor prev = dgc(sky.r, sky.g, sky.b, 0, py);
      int rs = 0;
      for (int px = 1; px <= W; px++) {
        GColor cur;
        if (px < W) cur = dgc(sky.r, sky.g, sky.b, px, py);
        else cur.argb = ~prev.argb;
        if (cur.argb != prev.argb) {
          graphics_context_set_fill_color(ctx, prev);
          graphics_fill_rect(ctx, GRect(rs, py, px - rs, 1), 0, GCornerNone);
          prev = cur; rs = px;
        }
      }
    }
  }

  // --- Sun disc ---
  // Static rather than local: as locals these two structs put 120 bytes on
  // canvas_update's frame, which the 64KB colour watches cannot spare.
  static Disc sun_disc;
  bool has_sun = false;
#if FEAT_SUN_DISC
  if (sc.alt > -3000) {
    int sun_sx = disc_screen_x(sc.sx_w, W);
    int sun_sy = disc_screen_y(sc.alt, avg_ridge, H);
    int rad = DISC_RADIUS_BASE + W / 80;

    int ridge_at_sun = (sun_sx >= 0 && sun_sx < W) ? s_ridge[sun_sx] : avg_ridge;
    if (sun_sy < ridge_at_sun) {
      // Blue drives the hue here: each channel quantises to 00/55/AA/FF, so a
      // blue near 220 dithers between AA and FF and the disc comes out white.
      // Holding it in the 55 band (roughly 70-90 before dithering) is what
      // makes a light yellow rather than a cream.
      Col sun_col;
      if (sc.alt > 10000)
        sun_col = (Col){255, 250, 88};
      else if (sc.alt > 3000) {
        int32_t f = (sc.alt - 3000) * 1000 / 7000;
        sun_col = col_lerp((Col){255, 215, 84}, (Col){255, 250, 88}, f);
      } else if (sc.alt > 0) {
        int32_t f = sc.alt * 1000 / 3000;
        sun_col = col_lerp((Col){255, 180, 80}, (Col){255, 210, 80}, f);
      } else {
        int32_t f = clamp32((sc.alt + 3000) * 1000 / 3000, 0, 1000);
        sun_col = col_lerp((Col){255, 100, 40}, (Col){255, 180, 80}, f);
      }

      sun_disc = (Disc){
        .cx = sun_sx, .cy = sun_sy, .rad = rad, .col = sun_col,
        .alpha = (sc.alt < 2000)
          ? clamp32((sc.alt + 3000) * 1000 / 5000, 0, 1000) : 1000,
        .phase_dir = 0, .phase_offset = 0,
        .sky_top = pal.sky_top, .sky_bot = pal.sky_bot
      };
      has_sun = true;
      draw_disc(ctx, &sun_disc, W, H);
    }
  }
#endif

  // --- Moon disc ---
  static Disc moon_disc;
  bool has_moon = false;
#if FEAT_MOON_DISC
  // Drawn whenever the moon is actually up, rather than whenever the sun is
  // down. Those are not the same thing: a gibbous moon is often in the
  // afternoon sky, and there are nights with no moon at all.
  {
    if (sc.moon_alt > -3000) {
      int moon_sx = disc_screen_x(sc.moon_x_w, W);
      int moon_sy = disc_screen_y(sc.moon_alt, avg_ridge, H);
      int rad = DISC_RADIUS_BASE + W / 100;

      int ridge_at_moon = (moon_sx >= 0 && moon_sx < W) ? s_ridge[moon_sx] : avg_ridge;
      if (moon_sy < ridge_at_moon) {
        // How readily the moon shows. In daylight that depends mostly on how
        // much of it is lit -- a gibbous moon is easy to pick out in an
        // afternoon sky, a thin crescent is nearly impossible -- and falls
        // off as the sun climbs. Continuous across sunset, going fully solid
        // once the sky has drained.
        int32_t base = 250 + s_moon_illum * 450 / 1000;
        int32_t moon_vis;
        if (sc.alt > 0) {
          int32_t glare = clamp32(sc.alt * 1000 / 45000, 0, 1000);
          moon_vis = base * (1000 - glare * 550 / 1000) / 1000;
        } else {
          int32_t f = clamp32((-sc.alt) * 1000 / 6000, 0, 1000);
          moon_vis = base + (1000 - base) * f / 1000;
        }
        if (sc.moon_alt < 2000)
          moon_vis = moon_vis * clamp32((sc.moon_alt + 3000) * 1000 / 5000, 0, 1000) / 1000;

        if (moon_vis > 100) {
          moon_disc = (Disc){
            .cx = moon_sx, .cy = moon_sy, .rad = rad,
            .col = (Col){220, 225, 240},
            .alpha = moon_vis,
            // Waxing (0..14765): right side lit => phase_dir = -1
            // Waning (14765..29531): left side lit => phase_dir = 1
            .phase_dir = (sc.phase_md < 14765) ? -1 : 1,
            // 0 at full moon (complete disc), rad+1 at new (invisible)
            .phase_offset =
              (int)((int64_t)(1000 - s_moon_illum) * (rad + 1) / 1000),
            .sky_top = pal.sky_top, .sky_bot = pal.sky_bot
          };
          has_moon = true;
          draw_disc(ctx, &moon_disc, W, H);
        }
      }
    }
  }
#endif

  draw_sand(ctx, W, H, min_ridge, avg_ridge, &pal, low_batt, sc.l_up, sc.l_x,
            sc.l_z, sc.relief);

  // --- Ridge outline (B&W only) ---
#if defined(PBL_BW)
  graphics_context_set_stroke_color(ctx, GColorBlack);
  for (int px = 0; px < W - 1; px++) {
    int y0 = s_ridge[px];
    int y1 = s_ridge[px + 1];
    if (y0 >= 0 && y0 < H && y1 >= 0 && y1 < H) {
      if (y0 == y1) {
        graphics_draw_pixel(ctx, GPoint(px, y0));
      } else {
        int ylo = (y0 < y1) ? y0 : y1;
        int yhi = (y0 < y1) ? y1 : y0;
        for (int y = ylo; y <= yhi; y++)
          graphics_draw_pixel(ctx, GPoint(px, y));
      }
    }
  }
#endif

  // --- Stars ---
  int32_t star_vis = (sc.alt < 5000) ? clamp32((5000 - sc.alt) * 1000 / 15000, 0, 1000) : 0;
  // Moonlight drowns the faint stars first, and only while the moon is
  // actually above the horizon. A cull rather than a dimming: a bright moon
  // does not make every star fainter so much as leave only the strong ones.
  int32_t moonwash = moon_light() * sc.moon_over / 1000;
  int star_cull = (int)(moonwash * 235 / 1000);
  if (star_vis > 0) {
    int scroll = (int)(s_total_minutes / 4) % W;
    for (int i = 0; i < s_nstars; i++) {
      if (s_star_mag[i] < star_cull) continue;
      int sx = (s_star_x[i] + scroll) % W;
      int sy = s_star_y[i];
      if (sy >= 0 && sy < H && sx >= 0 && sx < W && sy < s_ridge[sx]) {
        uint32_t th = (uint32_t)(i * 7919 + s_total_minutes * 3);
        int flicker = 850 + (int)(((th * 2654435761u) >> 24) % 150);
        int32_t vis = star_vis * (520 + (int32_t)s_star_mag[i] * 480 / 255)
                    / 1000;
        Col sc = tint_col(col_scrim(STARCOL[s_star_type[i]], sy));
#if defined(PBL_COLOR)
        int sr = clamp32(sc.r * vis / 1000 * flicker / 1000, 0, 255);
        int sg = clamp32(sc.g * vis / 1000 * flicker / 1000, 0, 255);
        int sb = clamp32(sc.b * vis / 1000 * flicker / 1000, 0, 255);
        uint8_t qr = (sr < 85) ? 0x55 : (sr < 170) ? 0xAA : 0xFF;
        uint8_t qg = (sg < 85) ? 0x55 : (sg < 170) ? 0xAA : 0xFF;
        uint8_t qb = (sb < 85) ? 0x55 : (sb < 170) ? 0xAA : 0xFF;
        graphics_context_set_stroke_color(ctx, GColorFromRGB(qr, qg, qb));
#else
        (void)flicker; (void)sc; (void)vis;
        graphics_context_set_stroke_color(ctx, GColorWhite);
#endif
        graphics_draw_pixel(ctx, GPoint(sx, sy));
      }
    }
  }

  // Record the scene around each disc before the text lands, so the rim can
  // be limited to where the two actually meet.
  if (has_sun) snapshot_disc(ctx, &sun_disc, 0, W, H);
  if (has_moon) snapshot_disc(ctx, &moon_disc, 1, W, H);

  // --- Text colours ---
  // Warm cream by day, near-white at night. Both sit at the top of the
  // display's luminance range, which is what carries on the real e-paper
  // panel; the dark outline and the scrim do the rest of the work.
#if defined(PBL_COLOR)
  Col tc = (sc.alt < -5000) ? (Col){250, 250, 255} : (Col){255, 246, 205};
  GColor text_col = dgc(tc.r, tc.g, tc.b, 0, 0);
  GColor shadow_col = GColorBlack;
#else
  GColor text_col = GColorWhite;
  GColor shadow_col = GColorBlack;
#endif

  // --- Time ---
  static char tbuf[10];
#if DEBUG_FAST_FORWARD
  snprintf(tbuf, sizeof(tbuf), "%02d:%02d", minute / 60, minute % 60);
#else
  if (clock_is_24h_style()) {
    strftime(tbuf, sizeof(tbuf), "%H:%M", &s_time);
  } else {
    strftime(tbuf, sizeof(tbuf), "%I:%M", &s_time);
    // Strip leading zero (shift string left if first char is '0')
    if (tbuf[0] == '0') {
      for (int i = 0; tbuf[i]; i++) tbuf[i] = tbuf[i + 1];
    }
  }
#endif

  // Small sizes get a 1px outline, larger ones 2px, so the outline stays
  // proportional to the stroke weight of the digits.
  int outline = (time_h >= 56) ? 2 : 1;

  draw_outlined(ctx, tbuf, s_time_font, GRect(0, time_top, W, time_h + 8),
                GTextAlignmentCenter, text_col, shadow_col, outline);

  // Date
#if !DEBUG_FAST_FORWARD
  {
    static char dbuf[16];
    strftime(dbuf, sizeof(dbuf), "%a %e %b", &s_time);
    GFont date_font = fonts_get_system_font(DATE_FONT[tsz]);
    draw_outlined(ctx, dbuf, date_font, GRect(0, date_top, W, date_h + 6),
                  GTextAlignmentCenter, text_col, shadow_col, 1);
  }

  // AM/PM indicator for 12h mode. The time itself is too wide to sit
  // alongside at these sizes, so it goes on the date row, right-aligned.
  if (!clock_is_24h_style()) {
    static char ampmbuf[3];
    strftime(ampmbuf, sizeof(ampmbuf), "%p", &s_time);
    GFont ampm_font = fonts_get_system_font(AMPM_FONT_KEY);
    int ampm_y = date_top + (date_h - AMPM_H) / 2;
    draw_outlined(ctx, ampmbuf, ampm_font,
                  GRect(0, ampm_y, W - EDGE_INSET, AMPM_H + 6),
                  GTextAlignmentRight, text_col, shadow_col, 1);
  }
#endif

  // Bring the sun and moon back out from behind the clock. Without this the
  // discs spend most of their arc hidden by the text, which got noticeably
  // worse once the font grew.
  if (has_sun)
    overlay_disc(ctx, &sun_disc, 0, W, H, band_top, band_bot, shadow_col, true);
  // A daytime moon is not brought forward at all. It is faint enough that
  // its colour is mostly sky, so drawing it over a digit would punch a dark
  // hole through the clock rather than showing a moon. Let the text cover
  // it -- which is also what happens when you look up.
  if (has_moon && sc.alt < 0)
    overlay_disc(ctx, &moon_disc, 1, W, H, band_top, band_bot, shadow_col, true);

  // --- Bluetooth disconnect indicator ---
  // Small empty circle on the dune. Square displays: bottom-right.
  // Round displays: bottom-centre.
  if (!s_bt_connected) {
    int bt_rad = 4;
    int bt_cx = PBL_IF_ROUND_ELSE(W / 2, W - 14);
    int bt_cy = H - 10;

#if defined(PBL_COLOR)
    // Deep blue filled circle
    graphics_context_set_fill_color(ctx, GColorFromRGB(0x00, 0x40, 0xAA));
    graphics_fill_circle(ctx, GPoint(bt_cx, bt_cy), bt_rad);
    graphics_context_set_stroke_color(ctx, GColorFromRGB(0x00, 0x40, 0xAA));
#else
    // Black filled circle as background, then white circle outline on top
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, GPoint(bt_cx, bt_cy), bt_rad + 1);
    graphics_context_set_stroke_color(ctx, GColorWhite);
#endif
    graphics_draw_circle(ctx, GPoint(bt_cx, bt_cy), bt_rad);
  }
}

// --- Bluetooth ---
static void bt_handler(bool connected) {
  s_bt_connected = connected;
  if (!connected && BT_VIBRATE) {
    if (!quiet_time_is_active()) {
      vibes_double_pulse();
    }
  }
  layer_mark_dirty(s_canvas);
}

// --- Battery ---
static void battery_handler(BatteryChargeState state) {
  s_battery_pct = state.charge_percent;
  layer_mark_dirty(s_canvas);
}

// --- Tick ---
static void tick_handler(struct tm *tick_time, TimeUnits units) {
  s_time = *tick_time;
  s_day_of_year = tick_time->tm_yday;

#if DEBUG_FAST_FORWARD
  s_sim_minute++;
  if (s_sim_minute >= 1440) s_sim_minute -= 1440;
  s_day_minute = s_sim_minute;
#else
  s_day_minute = tick_time->tm_hour * 60 + tick_time->tm_min;
#endif

  s_total_minutes++;
  layer_mark_dirty(s_canvas);
}

// --- Window ---
static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  init_stars(bounds.size.w, bounds.size.h);
  load_time_font();
  s_canvas = layer_create(bounds);
  layer_set_update_proc(s_canvas, canvas_update);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas);
  if (s_time_font) {
    fonts_unload_custom_font(s_time_font);
    s_time_font = NULL;
  }
}

// --- AppMessage ---
extern uint32_t MESSAGE_KEY_LAT;
extern uint32_t MESSAGE_KEY_LON;
extern uint32_t MESSAGE_KEY_TIMESIZE;
extern uint32_t MESSAGE_KEY_WIND;
extern uint32_t MESSAGE_KEY_SAND;

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  Tuple *lat_tuple = dict_find(iter, MESSAGE_KEY_LAT);
  if (lat_tuple) {
    int32_t lat = lat_tuple->value->int32;
    if (lat < -90) lat = -90;
    if (lat > 90) lat = 90;
    s_lat = lat;
    persist_write_int(PERSIST_KEY_LAT, s_lat);
  }
  Tuple *lon_tuple = dict_find(iter, MESSAGE_KEY_LON);
  if (lon_tuple) {
    int32_t lon = lon_tuple->value->int32;
    if (lon < -180) lon = -180;
    if (lon > 180) lon = 180;
    s_lon = lon;
    persist_write_int(PERSIST_KEY_LON, s_lon);
    update_lon_correction();
  }
  Tuple *ts_tuple = dict_find(iter, MESSAGE_KEY_TIMESIZE);
  if (ts_tuple) {
    int32_t ts = clamp32(ts_tuple->value->int32, 0, 2);
    if (ts != s_time_size) {
      s_time_size = ts;
      load_time_font();
    }
    persist_write_int(PERSIST_KEY_TIMESIZE, s_time_size);
  }
  Tuple *wind_tuple = dict_find(iter, MESSAGE_KEY_WIND);
  if (wind_tuple) {
    s_wind = clamp32(wind_tuple->value->int32, 0, WIND_LEVELS - 1);
    persist_write_int(PERSIST_KEY_WIND, s_wind);
  }
  Tuple *sand_tuple = dict_find(iter, MESSAGE_KEY_SAND);
  if (sand_tuple) {
    s_sand = clamp32(sand_tuple->value->int32, 0, SAND_VARIANTS - 1);
    persist_write_int(PERSIST_KEY_SAND, s_sand);
  }
  Tuple *tint_tuple = dict_find(iter, MESSAGE_KEY_TINT);
  if (tint_tuple) {
    s_tint = clamp32(tint_tuple->value->int32, 0, TINT_LEVELS - 1);
    persist_write_int(PERSIST_KEY_TINT, s_tint);
  }
  layer_mark_dirty(s_canvas);
}

static void inbox_dropped_handler(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_WARNING, "AppMessage dropped: %d", (int)reason);
}

static void init(void) {
  // Settings are read before the window is pushed: window_load picks the
  // time font from s_time_size.
  if (persist_exists(PERSIST_KEY_LAT)) {
    s_lat = persist_read_int(PERSIST_KEY_LAT);
    if (s_lat < -90 || s_lat > 90) s_lat = DEFAULT_LAT;
  }
  if (persist_exists(PERSIST_KEY_LON)) {
    s_lon = persist_read_int(PERSIST_KEY_LON);
    if (s_lon < -180 || s_lon > 180) s_lon = DEFAULT_LON;
  }
  if (persist_exists(PERSIST_KEY_TIMESIZE)) {
    s_time_size = persist_read_int(PERSIST_KEY_TIMESIZE);
    if (s_time_size < 0 || s_time_size > 2) s_time_size = DEFAULT_TIMESIZE;
  }
  if (persist_exists(PERSIST_KEY_WIND)) {
    s_wind = persist_read_int(PERSIST_KEY_WIND);
    if (s_wind < 0 || s_wind >= WIND_LEVELS) s_wind = DEFAULT_WIND;
  }
  if (persist_exists(PERSIST_KEY_SAND)) {
    s_sand = persist_read_int(PERSIST_KEY_SAND);
    if (s_sand < 0 || s_sand >= SAND_VARIANTS) s_sand = DEFAULT_SAND;
  }
  if (persist_exists(PERSIST_KEY_TINT)) {
    s_tint = persist_read_int(PERSIST_KEY_TINT);
    if (s_tint < 0 || s_tint >= TINT_LEVELS) s_tint = DEFAULT_TINT;
  }
  update_lon_correction();

  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load, .unload = window_unload,
  });
  window_stack_push(s_window, true);

  // AppMessage for config page
  app_message_register_inbox_received(inbox_received_handler);
  app_message_register_inbox_dropped(inbox_dropped_handler);
  // The config page sends every setting in one message. Each int32 tuple
  // costs eleven bytes on the wire, so the six of them come to about 67 --
  // over the 64 this used to ask for, which was sized when there were four.
  // A dropped config message is silent apart from a log line, so this had
  // room to go wrong quietly. 256 leaves space for settings still to come.
  app_message_open(256, 64);

  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  s_time = *t;
  s_day_minute = t->tm_hour * 60 + t->tm_min;
  s_day_of_year = t->tm_yday;
  s_total_minutes = 0;

  s_bt_connected = connection_service_peek_pebble_app_connection();
  connection_service_subscribe((ConnectionHandlers){
    .pebble_app_connection_handler = bt_handler
  });

  BatteryChargeState bat = battery_state_service_peek();
  s_battery_pct = bat.charge_percent;
  battery_state_service_subscribe(battery_handler);

#if DEBUG_FAST_FORWARD
  s_sim_minute = 720;
  tick_timer_service_subscribe(SECOND_UNIT, tick_handler);
#else
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
#endif
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  connection_service_unsubscribe();
  battery_state_service_unsubscribe();
  app_message_deregister_callbacks();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
