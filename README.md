# Dunescape

An animated desert watchface for Pebble smartwatches. Dunescape renders a living desert landscape that follows the real solar and lunar cycles, transitioning through sunrise, midday, sunset, and moonlit night throughout the day.

A full day, midnight to midnight in half-hour steps: the real sunrise, the sun
tracking across the sky, sunset, and a moonlit night.

| Pebble Time | Pebble 2 | Pebble Time Round | Pebble Time 2 |
|:-:|:-:|:-:|:-:|
| ![Pebble Time](preview_basalt.gif) | ![Pebble 2](preview_diorite.gif) | ![Pebble Time Round](preview_chalk.gif) | ![Pebble Time 2](preview_emery.gif) |

The Pebble Time 2 frames are captured with the blue tint correction turned off.
That correction exists to cancel the tint of the Time 2's own screen, so on any
other display it would only look too warm.

## Features

- **Real solar cycle** -- the sun rises, tracks across the sky, and sets at times that match the real world for your location.
- **Accurate lunar phase and position** -- the moon's crescent shape, brightness and place in the sky all follow the real moon. Crescents keep company with the sun and are only seen near dawn or dusk; a full moon rises as the sun sets; some nights it is not up at all.
- **Moonlit dunes** -- dune brightness varies with the lunar cycle. A full  moon bathes the sand in silver light with visible shadows; a new moon leaves the desert dark.
- **Lit dune surface** -- the sand is the flank of the dune whose crest forms the skyline, shaded by dotting its surface normal against the real sun direction, so the light follows the shape of the crest. Lit and shaded faces swing round through the day, shadows are longest when the sun is low, and after dark the moon takes over as the light source, dimmed by its phase.
- **Dynamic sky** -- smooth colour transitions through deep night blue, vivid sunrise/sunset orange, and bright daytime blue.
- **Twinkling stars** that appear at night and drift slowly across the sky, with the Milky Way crowded into a band above the dunes. A bright moon drowns the faint ones, leaving only the strong.
- **Ordered dithering** for smooth colour gradients on Pebble's limited palette, with graceful fallback on black-and-white devices.
- **Low battery mode** -- below 20% charge, the scene flattens to solid colours, reducing CPU load while serving as a visual indicator.
- **Bluetooth disconnect indicator** -- a small filled circle on the dunes.
- **Sand colour** -- Sahara gold, Namib red, gypsum white or Atacama stone, following the erg you pick: the Sahara is golden, the Namib rust red, White Sands nearly white, the Atacama stony.
- **Location settings** -- set your latitude and longitude from GPS, a curated list of the world's sandy deserts (ergs), or manual entry. Setting the longitude lets you see what the sky would look like at any location, regardless of your timezone.
- **Adjustable wind speed** -- how fast the dunes drift and reshape, from Calm (the crest shifts about 16 pixels over a whole day) to Haboob (a full change of shape in about two hours), named after real desert winds. The screen redraws once a minute, so the landscape moves between glances rather than as you watch.
- **Blue tint correction** (Pebble Time 2) -- that watch's screen is bluer than the original Pebble Time's, which leaves the desert looking grey and cold where it should look warm. Seven steps of white balance correction, set by default to match an original Pebble Time, and adjustable because how blue the screen is varies from watch to watch.
- **Adjustable clock size** -- small, medium or large, set from the settings page. The clock is drawn in a heavy condensed face sized for each display, over a soft darkening of the sky that keeps it readable against a bright midday horizon.

## Supported Platforms

Aplite (OG Pebble), Basalt (Pebble Time), Chalk (Pebble Time Round), Diorite (Pebble 2), Emery (Pebble Time 2), Flint (Pebble 2 Duo), and Gabbro (Pebble Round 2).

## Building

Requires the [Pebble SDK](https://developer.rebble.io/sdk/):

```bash
pebble build
```

Install on a watch via the phone app (with developer connection enabled):

```bash
pebble install --phone <phone-ip>
```

Test in the emulator:

```bash
pebble install --emulator basalt
```

## Project Structure

```
dunescape/
  package.json              Pebble project manifest
  wscript                   Build configuration
  src/c/main.c              Watchface source
  src/pkjs/index.js         Configuration page
  resources/images/
    dunes_icon.png           25x25 app menu icon
  resources/fonts/
    Oswald-Bold.ttf          Clock face, subset to digits at build time
    OFL.txt                  SIL Open Font License for Oswald
```

## Configuration

Open the Pebble app on your phone, find Dunescape, and tap the settings gear.
You can set the **time size** to small, medium or large, choose a
**wind speed** for how quickly the dunes shift, pick a **sand colour**, and
set your location by:

- Tapping **Use my location** to fill in your GPS coordinates
- Selecting from a list of the world's sandy deserts and ergs
- Entering latitude and longitude manually

The sun and moon will match the sky at your chosen location, and picking an
erg also sets the sand colour to match that desert.

On a Pebble Time 2 there is also a **blue tint correction**, which warms the
whole scene to compensate for that watch's cooler screen.

## License

[MIT](LICENSE)

The bundled Oswald font is © the Oswald Project Authors and is licensed
under the [SIL Open Font License 1.1](resources/fonts/OFL.txt).
