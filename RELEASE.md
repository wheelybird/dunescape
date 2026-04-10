# Release Notes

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
