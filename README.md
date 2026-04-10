# Dunescape

An animated desert watchface for Pebble smartwatches. Dunescape renders a living desert landscape that follows the real solar and lunar cycles, transitioning through sunrise, midday, sunset, and moonlit night throughout the day.

![Dunescape day cycle](preview_basalt.gif)

## Features

- **Real solar cycle** -- the sun rises, tracks across the sky, and sets at times that match the real world for your location.
- **Accurate lunar phase** -- the moon's crescent shape and brightness reflect the actual moon on any given date.
- **Moonlit dunes** -- dune brightness varies with the lunar cycle. A full  moon bathes the sand in silver light with visible shadows; a new moon leaves the desert dark.
- **Procedural sand dunes** with per-pixel shading, shadow ripples, and slope effects. Shadows are strongest at sunrise and sunset, when the low sun casts long dramatic shadows across the dunes.
- **Dynamic sky** -- smooth colour transitions through deep night blue, vivid sunrise/sunset orange, and bright daytime blue.
- **Twinkling stars** that appear at night and drift slowly across the sky.
- **Ordered dithering** for smooth colour gradients on Pebble's limited palette, with graceful fallback on black-and-white devices.
- **Low battery mode** -- below 20% charge, the scene flattens to solid colours, reducing CPU load while serving as a visual indicator.
- **Bluetooth disconnect indicator** -- a small filled circle on the dunes.
- **Location settings** -- set your latitude and longitude from GPS, a curated list of the world's sandy deserts (ergs), or manual entry. Setting the longitude lets you see what the sky would look like at any location, regardless of your timezone.

## Supported Platforms

Aplite (OG Pebble), Basalt (Pebble Time), Chalk (Pebble Time Round), Diorite (Pebble 2), Emery (Pebble Time 2), and Gabbro (Pebble Round 2).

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
```

## Configuration

Open the Pebble app on your phone, find Dunescape, and tap the settings gear.
You can set your location by:

- Tapping **Use my location** to fill in your GPS coordinates
- Selecting from a list of the world's sandy deserts and ergs
- Entering latitude and longitude manually

The sun and moon will match the sky at your chosen location.

## License

[MIT](LICENSE)
