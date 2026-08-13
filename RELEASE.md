# Release Notes

## v1.2

### A bigger, bolder clock

The time was previously drawn in Bitham 42 Light, a thin face at a fixed
size. On the higher-resolution displays that left the clock small relative
to the screen, and the light weight gave up most of its contrast on the
real e-paper panel, which is far less vivid than the emulators suggest.

The clock is now set in Oswald Bold, embedded as a resource and subset to
just the digits and the colon so it costs only a few KB. Each platform gets
three sizes tuned to its display -- on Pebble Time 2 that is 42, 57 and
76px against a fixed 42px before, and in a far heavier face at any of them.

Every size is solved against 00:00, which is the widest time rather than
23:59: Oswald's digits are not tabular, a zero being 33px where a one is
23px at a 60px face, so 00:00 runs about 5% wider than the string sizes are
usually checked against. The solve includes the 2px outline, and on the
round watches it uses the chord width at the top of the digits rather than
the full diameter. The tightest fit left is 6px.

On the 144px watches the date drops to a smaller face at the two smaller
clock sizes, where a 21px date alongside a 30px clock competed with it
rather than sitting under it.

### Time size setting

A **Time size** control on the settings page picks small, medium or large.
Medium is the default. The choice is stored on the watch, so it survives a
restart even before the phone reconnects.

### Dune shadows

The dunes are now a lit surface rather than a flat wash with a ripple
painted over it.

Previously there was nothing for the sun to light. The landscape was a
single silhouette line with one height per screen column, and everything
below it was tinted by distance. What the code called a shadow was a fixed
sine ripple across the screen whose phase was offset by the sun's
horizontal position, so the dark band did not fall where the sun could not
reach -- it just slid sideways as the sun moved, which is why the shadow
always sat near the sun rather than opposite it.

The sand is now the near flank of the dune whose crest is the skyline,
built as an extrusion of that crest rather than as a pattern laid
underneath it. For a given column the surface is a function of one thing:
how far below that column's own crest a pixel sits. So the flank tilts with
the crest and the tilt fades as the slope flattens, which is what makes one
side of a dune lit and the other shadowed. Over it sit broad swells running
down the fall line.

There are deliberately no sand ripples. Real crenellations form on the
shallow slopes of a dune and are a fine detail; at the distance this
landscape is drawn from they fall below the pixel pitch, and drawing them
anyway turns the flank into rock strata.

Lighting dots the surface normal against a sun direction built from the
same altitude and hour angle that place the sun on screen, so the shading
and the visible sun always agree. Lit and shaded faces swing round through
the day, and the shadows are longest when the sun is low.

After sunset the moon takes over as the light source, on the same path half
a turn away. Its strength follows the square of the illuminated fraction
rather than the fraction itself, because moonlight is markedly non-linear
in phase -- a half moon gives nowhere near half the light of a full one. So
a crescent leaves the dunes flat and nearly unlit, while a full moon is
bright enough to cast the dunes into proper relief, which is what a full
moon in the Sahara actually does.

Contrast is much wider too. The lit and shaded ends of the sand palette
were close enough together that, once quantised to the four levels per
channel the display actually has, they collapsed to a single step and
sometimes to none at all. They are now two to three steps apart.

None of this costs more to draw. The flank profile and the ripple spacing
are small tables rebuilt once a frame, and the inner loop is two table
lookups and a handful of multiplies with no trigonometry at all -- the two
separate sand renderers, one of which existed only to avoid per-pixel trig,
are now a single path.

### Sun and moon over the clock

With a larger clock the sun and moon spent most of their arc hidden behind
the digits. They are now drawn over the top of the text, ringed in the
shadow colour so they do not merge into the cream of a digit. The rim is
what makes this work on the black-and-white watches too, where there is no
colour difference to rely on.

The discs go in front rather than the digits being cut out of them: the
discs are smaller than the thickest strokes of the clock face, so cutting
the digits out leaves the sun as a dark blob whenever it lands mid-stroke.

The ring goes only where the disc and the text actually meet. Drawn all the
way round whenever a disc was merely near the text, it put a heavy black
circle tracking across the sky with nothing to be separated from. The scene
around each disc is recorded just before the text is drawn, so afterwards
the exact pixels the text touched are known. A disc clear of the clock has
no ring at all.

A daytime moon is not brought forward over the text either. It is faint
enough that its colour is mostly sky, so drawing it over a digit punched a
dark hole through the clock rather than showing a moon. It sits behind,
which is also closer to how hard it is to pick out in a bright sky.

The daytime sun is a light yellow rather than the near-white it used to
be. Each colour channel is quantised to one of four levels, and the old
blue value sat where it dithered between the top two, which came out
white -- close enough to the cream of the clock to be hard to pick out.

### The moon is in the right part of the sky

The moon used to be drawn exactly opposite the sun, which is full-moon
geometry applied at every phase. So thin crescents rode high at midnight,
which never happens.

A moon's angular distance from the sun *is* its phase: a new moon sits with
the sun, first quarter trails it by six hours, only a full moon is
opposite. That falls straight out of the phase already being computed, so
the moon now keeps its proper company -- waxing crescents low in the west
after sunset, waning ones in the eastern sky before dawn, a full moon
rising as the sun sets.

Two things follow from getting this right. There are now nights with no
moon in the sky at all, and on those the dunes are as dark as the desert
gets. And a gibbous moon is often up in the afternoon, so the moon is drawn
in daylight too, as a pale wash against a bright sky.

### Sand colour follows the erg

The settings page already offered a curated list of deserts, but choosing
one only set the sun's timing. Real ergs differ enormously in colour, so
the palette now follows the choice:

| | Deserts |
|---|---|
| Sahara gold | also Arabia and the Thar. The default |
| Namib red | also the Simpson and Erg Chebbi |
| Gypsum white | White Sands and the Taklamakan |
| Atacama stone | also the Tengger |

Each of the twenty-seven presets carries its own colour, so picking a
desert sets a sensible one; it can still be changed afterwards.

Every pair was checked against the display's four levels per channel before
being settled on. Namib red's lit sand lands on a solid (FF,AA,55) in all sixteen
dither cells, which is what makes it read as rust rather than a muddy
orange. Gypsum white comes out neutral to cool, which here is wanted rather
than a fault -- gypsum in shadow really is blue-grey.

Night is deliberately not varied. Moonlight desaturates everything, so a
rust dune and a gypsum one look much alike under it.

### A longer golden hour

The sand used to lose its sunrise and sunset colour as fast as the sky did,
which gave about eighty minutes of warm light at each end of the day.

Sky and sand now part company. Sky colour is scattered light and turns blue
as soon as the sun is clear of the horizon, so it still finishes by fifteen
degrees of altitude; sand colour is the direct beam, which stays warm while
the sun is low, and now runs to twenty-eight. At ten degrees the sand keeps
70% of its sunset colour where it kept 39%, and at twenty degrees it still
keeps 31% where it had none.

That comes to roughly three hours of warm light at each end of the day
instead of eighty minutes. It tells most on the pale sand, which has no
strong colour of its own to hold and so takes the sky's: pink at sunrise,
cream through the early morning, white by mid-morning.

### Night sky

A bright moon now drowns the stars. It used to make no difference at all --
a full moon and a new one gave an identical star field, which is not
something you could miss having stood in a desert under either. Stars carry
a magnitude, skewed towards the faint end as a real sky is, and moonlight
culls the faint ones first rather than dimming everything equally, because
that is what it does. It only counts while the moon is above the horizon.

Moonlit sand is now blue rather than grey. It was always meant to be, but
the blue sat only about twelve above the other two channels, and that
difference does not survive being quantised to four levels per channel:
eleven of the sixteen dither cells came out neutral. Night rendered as
though the watch had no colour at all -- 82% of the pixels were pure grey
under a new moon. It is now 62%, and a moonlit dune reads as the blue it
actually is.

The sky is also about four times as densely populated as it was -- 27 stars
on a Pebble Time 2 was a thin showing for the Sahara -- and about half of
them are crowded into a band, which is the Milky Way.

The band is drawn as crowded stars rather than as a glow. At this
resolution a glow would be a smudge, and it would cost the sky its
one-colour-per-row drawing. It sits low, between the date and the dune
line: the clock covers the upper half of the sky, so a band up there is
simply behind it, and low is where the Milky Way is at its best in a real
desert sky anyway.

### Wind speed

The dunes drift and change shape over time, and how fast they do it is now
a setting, named after real desert winds:

| | A full change of shape takes | The crest moves, over a day |
|---|---|---|
| Calm | about 8 days | 16px |
| Harmattan | about 3 days | 42px |
| Sirocco | about 20 hours | a full sweep |
| Shamal | about 6 hours | several sweeps |
| Haboob | about 2 hours | several sweeps |

Sirocco is the default. The whole ladder is slower than v1.1, which drifted
at roughly four times that -- faster than a landscape this size wants to
move.

None of this is something you can watch happening. The watchface redraws
once a minute, which is what keeps it off the battery, so the dunes move
between glances rather than before your eyes. That also sets the top of the
ladder: past about two pixels of drift per redraw the movement stops
reading as wind and starts reading as the display glitching, which is where
Haboob sits.

The dunes now also follow the clock rather than counting from when the
watchface was loaded, so their shape carries over instead of snapping back
to the start every time you come back from another app. Without that the
slower settings would have spent most of their time undoing themselves.

### Blue tint correction for the Pebble Time 2

Held side by side with an original Pebble Time on the same scene, the Time
2's panel is visibly the bluer of the two. The sand that reads as warm gold
on a Time comes out lavender-grey on a Time 2, and the backlight pushes it
further still. The pale gypsum palette shows it worst, having the least
colour of its own to hide behind.

That is a white balance problem, so it gets a white balance answer. A new
**Blue tint correction** setting scales each channel by the inverse of the
panel's own gain -- blue down hardest, green a little, red lifted slightly
so the scene warms rather than merely dims -- and it is applied at the point
of dithering, so it reaches the sky, the sand, the sun, the glow and the
stars alike rather than being patched into individual palettes.

The alternative was tried first and dropped: three constants forked for
emery, warming the sunset sky and sand and leaning harder on the horizon
glow. Baked into the build, they suited one panel and one taste. The
palette is now identical on every platform and the warming is the wearer's
to set.

Seven steps, from Off to Maximum. Off is the raw palette, which on this
screen is cold, so the default sits well up the ladder: at the step measured
against an original Pebble Time held beside it, on the pale gypsum sand,
which of the four shows the cast worst. It is a setting and not a constant
because the cast varies from panel to panel and only the wearer can judge
their own; for the same reason it appears on the settings page for the Time
2 only. The note beside it suggests a warm white for the watch's own
backlight colour, which is where the rest of the cast comes from.

### Readability against a bright sky

- The sky and dunes are now darkened behind the clock and date, at full
  strength across the top of the display and fading out below the text.
  The darkening is applied while the scene is drawn rather than painted
  over it, so it costs nothing extra and stays smooth through the dither.
  The sun keeps its own brightness where it passes behind the text.
- The dark outline around the text thickens from 1px to 2px at the larger
  sizes, so it stays proportional to the weight of the digits.
- Text colour moved from bright yellow to a warm cream by day and near
  white at night, both of which sit higher up the display's luminance
  range than the yellow did.
- The date is set in a larger face on the bigger displays instead of a
  fixed 21px.
- In 12-hour mode, AM/PM now sits right-aligned on the date row. It
  previously sat at a hard-coded offset beside the time, which no longer
  fits at these sizes.

### Pebble 2 Duo

Added Flint as a build target. The SDK has supported it all along but it had
never been listed, so it was never built.

### Stack headroom

The app runs on a small fixed stack, and this release asks a lot more of it
than v1.1 did: bigger fonts, two discs, a lit surface. An overflow during
drawing crashed the watchface outright on Pebble Time and Pebble Time Round,
which is why the sand renderer was moved out of the drawing function -- a
function's locals sit on the stack for as long as it runs, including while it
is calling something else.

The scene calculation is now split out for the same reason. Working out where
the sun and moon are takes a couple of dozen intermediates, and while those
lived in the drawing function they stayed on the stack through everything
below, including the text rendering, which is the stack-hungriest thing the
app calls. Splitting it takes the drawing function's frame from 360 bytes to
208 and puts all of that back as headroom under the text.

### Notes

The moon's declination comes from its ecliptic longitude, roughly the sun's
plus the elongation. That ignores the moon's five degree orbital
inclination, which is worth a couple of pixels of disc position at this
scale.

## v1.1

### Location settings

Dunescape now has a configuration page accessible from the Pebble phone app.
You can set your latitude and longitude so the solar cycle matches your real
location rather than the default (25N, the Moroccan Sahara). Three ways to
set it:

- **Use my location** -- detects your coordinates from the phone's GPS
- **Select an erg** -- a curated list of the world's sandy deserts, from the
  Sahara to the Namib, Taklamakan, and beyond
- **Manual entry** -- type any latitude and longitude

Setting the longitude shifts solar noon so the sun and moon track correctly
for the chosen location, regardless of your local timezone.

### Accurate lunar phase

The moon now follows the real lunar cycle. Its crescent shape is computed from
the actual synodic period rather than the rough approximation used in v1.0.
The moon appears as a full disc, crescent, or anything in between depending
on the real date.

### Moonlit dunes

Night-time dune brightness varies with the moon phase. Under a full moon the
sand is noticeably brighter with visible shadow detail -- inspired by the
remarkably bright moonlit nights in the real Sahara. Under a new moon the
desert is much darker.

### Improved text readability

- The time and date now have an 8-direction dark outline, making them legible
  against any sky colour.
- Text colour simplified to bright yellow (day) and light grey (night) for
  consistent readability.
- Date font changed to Roboto Condensed 21 for a cleaner look with the
  outline.
- Leading zero removed from the date (e.g. "Thu 9 Apr" instead of "Thu 09
  Apr").

### Improved dune contrast

- Shadow and slope intensity now peaks at sunrise and sunset, creating
  dramatic low-angle shadows across the dunes. Midday shadows are more
  moderate, reflecting the flatter light of an overhead sun.
- Sunset sand palette darkened for better contrast on the e-paper display.

### Bluetooth indicator

- Changed from a barely-visible sky-blue outline to a filled deep-blue
  circle, much easier to spot on the washed-out hardware display.

### Slower dune movement

- Dune ridge animation speed halved for a more natural, gradual shift.

### Pebble Round 2

- Added Gabbro (Pebble Round 2) as a build target.

### Other

- Project restructured to standard Pebble SDK 3 layout.
- Open-sourced under the MIT licence.
