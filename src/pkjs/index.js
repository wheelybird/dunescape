// Cache device location on startup (pkjs has geolocation access)
var detectedLat = null;
var detectedLon = null;

Pebble.addEventListener('ready', function() {
  // Send persisted config to watch
  var msg = {};
  var lat = localStorage.getItem('lat');
  var lon = localStorage.getItem('lon');
  if (lat !== null && lon !== null) {
    msg.LAT = parseInt(lat, 10);
    msg.LON = parseInt(lon, 10);
  }
  var timesize = localStorage.getItem('timesize');
  if (timesize !== null) {
    msg.TIMESIZE = parseInt(timesize, 10);
  }
  var wind = localStorage.getItem('wind');
  if (wind !== null) {
    msg.WIND = parseInt(wind, 10);
  }
  var sand = localStorage.getItem('sand');
  if (sand !== null) {
    msg.SAND = parseInt(sand, 10);
  }
  var tint = localStorage.getItem('tint');
  if (tint !== null) {
    msg.TINT = parseInt(tint, 10);
  }
  if (Object.keys(msg).length > 0) {
    Pebble.sendAppMessage(msg);
  }

  // Cache device location for config page
  if (navigator.geolocation) {
    navigator.geolocation.getCurrentPosition(function(pos) {
      detectedLat = Math.round(pos.coords.latitude);
      detectedLon = Math.round(pos.coords.longitude);
      localStorage.setItem('detected_lat', detectedLat.toString());
      localStorage.setItem('detected_lon', detectedLon.toString());
    }, function() {}, {timeout: 10000});
  }
});

Pebble.addEventListener('showConfiguration', function() {
  var currentLat = localStorage.getItem('lat') || '25';
  var currentLon = localStorage.getItem('lon') || '-6';
  var currentSize = localStorage.getItem('timesize');
  if (currentSize === null) currentSize = '1';
  var dLat = localStorage.getItem('detected_lat') || '';
  var dLon = localStorage.getItem('detected_lon') || '';
  var currentWind = localStorage.getItem('wind');
  if (currentWind === null) currentWind = '2';
  var currentSand = localStorage.getItem('sand');
  if (currentSand === null) currentSand = '0';
  var currentTint = localStorage.getItem('tint');
  if (currentTint === null) currentTint = '5';
  // The blue cast is a Time 2 panel trait, so the correction is only offered
  // there. Older firmware may not have getActiveWatchInfo at all.
  var isEmery = false;
  try {
    isEmery = (Pebble.getActiveWatchInfo().platform === 'emery');
  } catch (err) {
    isEmery = false;
  }
  var url = 'data:text/html,' + encodeURIComponent(
    generateConfigPage(currentLat, currentLon, currentSize, currentWind,
                       currentSand, currentTint, isEmery, dLat, dLon));
  Pebble.openURL(url);
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (e && e.response) {
    var config;
    try {
      config = JSON.parse(decodeURIComponent(e.response));
    } catch (err) {
      console.log('Config parse error: ' + err);
      return;
    }
    var lat = parseInt(config.lat, 10);
    var lon = parseInt(config.lon, 10);
    var timesize = parseInt(config.timesize, 10);
    var wind = parseInt(config.wind, 10);
    var sand = parseInt(config.sand, 10);
    var tint = parseInt(config.tint, 10);
    if (isNaN(lat)) lat = 25;
    if (isNaN(lon)) lon = -6;
    if (isNaN(timesize)) timesize = 1;
    if (isNaN(wind)) wind = 2;
    if (isNaN(sand)) sand = 0;
    // Absent on every platform but emery, where the page omits the control.
    if (isNaN(tint)) tint = parseInt(localStorage.getItem('tint') || '5', 10);
    if (lat < -90) lat = -90;
    if (lat > 90) lat = 90;
    if (lon < -180) lon = -180;
    if (lon > 180) lon = 180;
    if (timesize < 0) timesize = 0;
    if (timesize > 2) timesize = 2;
    if (wind < 0) wind = 0;
    if (wind > 4) wind = 4;
    if (sand < 0) sand = 0;
    if (sand > 3) sand = 3;
    if (tint < 0) tint = 0;
    if (tint > 6) tint = 6;
    localStorage.setItem('lat', lat.toString());
    localStorage.setItem('lon', lon.toString());
    localStorage.setItem('timesize', timesize.toString());
    localStorage.setItem('wind', wind.toString());
    localStorage.setItem('sand', sand.toString());
    localStorage.setItem('tint', tint.toString());

    Pebble.sendAppMessage({
      'LAT': lat, 'LON': lon, 'TIMESIZE': timesize, 'WIND': wind,
      'SAND': sand, 'TINT': tint
    }, function() {
      console.log('Config sent: lat=' + lat + ' lon=' + lon
                  + ' timesize=' + timesize + ' wind=' + wind
                  + ' sand=' + sand + ' tint=' + tint);
    }, function(err) {
      console.log('Config send failed: ' + JSON.stringify(err));
    });
  }
});

// Named after real desert winds, ascending by strength. The times are how
// long the dunes take to work through a full change of shape. Deliberately
// not phrased as anything you can watch happening: the watchface redraws
// once a minute, so the landscape moves between glances, not before your
// eyes.
var WINDS = [
  ['0', 'Calm', 'a full change of shape takes about 8 days'],
  ['1', 'Harmattan', 'about 3 days'],
  ['2', 'Sirocco', 'about 20 hours'],
  ['3', 'Shamal', 'about 6 hours'],
  ['4', 'Haboob', 'about 2 hours']
];

// Ergs differ enormously in colour; each preset below carries its own.
var SANDS = [
  ['0', 'Sahara gold', 'also Arabia and the Thar'],
  ['1', 'Namib red', 'also the Simpson and Erg Chebbi'],
  ['2', 'Gypsum white', 'White Sands and the Taklamakan'],
  ['3', 'Atacama stone', 'also the Tengger']
];

// Pebble Time 2 only. Its panel's white point sits well to the blue of the
// original Time's, which drains the warmth out of sunrise and sunset; these
// steps pull the blue channel back down by increasing amounts. Off is the raw
// palette, which on this screen is cold: the default is a long way up the
// ladder on purpose.
var TINTS = [
  ['0', 'Off', 'no correction at all'],
  ['1', 'Barely', 'takes the chill off'],
  ['2', 'Slight', ''],
  ['3', 'Medium', ''],
  ['4', 'Strong', ''],
  ['5', 'Very strong', 'the default; matches an original Pebble Time'],
  ['6', 'Maximum', 'for screens bluer still']
];

function tintOptions(currentTint) {
  var out = [];
  for (var i = 0; i < TINTS.length; i++) {
    var t = TINTS[i];
    out.push('<option value="' + t[0] + '"'
      + (t[0] === currentTint ? ' selected' : '') + '>'
      + t[1] + (t[2] ? ' \u2014 ' + t[2] : '') + '</option>');
  }
  return out.join('');
}

function sandOptions(currentSand) {
  var out = [];
  for (var i = 0; i < SANDS.length; i++) {
    var w = SANDS[i];
    out.push('<option value="' + w[0] + '"'
      + (w[0] === currentSand ? ' selected' : '') + '>'
      + w[1] + ' \u2014 ' + w[2] + '</option>');
  }
  return out.join('');
}

function windOptions(currentWind) {
  var out = [];
  for (var i = 0; i < WINDS.length; i++) {
    var w = WINDS[i];
    out.push('<option value="' + w[0] + '"'
      + (w[0] === currentWind ? ' selected' : '') + '>'
      + w[1] + ' \u2014 ' + w[2] + '</option>');
  }
  return out.join('');
}

function sizeBtn(value, label, currentSize) {
  var cls = 's' + (parseInt(value, 10) + 1)
    + (value === currentSize ? ' sel' : '');
  return '<button type="button" class="' + cls + '" data-v="' + value
    + '" onclick="pickSize(\'' + value + '\')">' + label + '</button>';
}

function generateConfigPage(currentLat, currentLon, currentSize, currentWind,
                            currentSand, currentTint, isEmery, dLat, dLon) {
  var hasDetected = (dLat !== '' && dLon !== '');
  var locateBtn = hasDetected
    ? '<button class="locate" onclick="useDetected()">'
      + 'Use my location (' + dLat + '°, ' + dLon + '°)</button>'
    : '<button class="locate" disabled>Location not available</button>';
  var locateNote = hasDetected
    ? '<div class="note">Sets the coordinates below to where you are now.</div>'
    : '<div class="note">Your location is detected when the watchface '
      + 'starts. Try closing and reopening these settings.</div>';

  // Only the Pebble Time 2 gets the screen section; on every other watch the
  // control is left out of the page entirely rather than shown greyed out.
  var screenSection = !isEmery ? '' : [
    '<section>',
    '<h2>Screen</h2>',
    '<div class="field">',
    '<label>Blue tint correction</label>',
    '<select id="tint">',
    tintOptions(currentTint),
    '</select>',
    '<div class="note">The Time 2’s screen is bluer than the original ',
    'Pebble Time’s, which leaves the desert looking grey and cold where it ',
    'should look warm. This warms the whole scene back up to compensate, ',
    'and comes set to the step that matches an original Pebble Time held ',
    'beside it. How blue the screen is varies from watch to watch, though, ',
    'so try the neighbouring settings around sunrise or sunset — when the ',
    'colours matter most — and keep whichever looks right on yours.</div>',
    '<div class="note">The backlight makes the tint stronger. If it bothers ',
    'you, your watch’s own backlight colour setting will take some of it ',
    'out: try a warm white, around R 255, G 205, B 140, and adjust the blue ',
    'down further from there.</div>',
    '</div>',
    '</section>',
    ''
  ].join('\n');

  return [
    '<!DOCTYPE html><html><head>',
    '<meta name="viewport" content="width=device-width,initial-scale=1">',
    '<title>Dunescape Settings</title>',
    '<style>',
    'body{font-family:sans-serif;margin:0;padding:20px 16px 32px;',
    'background:#f5f0e8;color:#333}',
    'h1{font-size:1.5em;color:#8b6914;margin:0 0 4px}',
    '.tag{color:#a99a78;font-size:0.85em;margin:0 0 20px}',
    'section{background:#fffdf8;border:1px solid #e6ddc9;border-radius:10px;',
    'padding:14px 14px 16px;margin-bottom:16px}',
    'h2{font-size:1.05em;color:#8b6914;margin:0 0 12px;',
    'border-bottom:1px solid #efe7d5;padding-bottom:8px}',
    '.field{margin:0 0 14px}',
    '.field:last-child{margin-bottom:0}',
    'label{display:block;margin-bottom:6px;font-weight:bold;font-size:0.9em}',
    'select,input{padding:10px;font-size:1em;border:1px solid #ccc;',
    'border-radius:6px;box-sizing:border-box;background:#fff}',
    'select{width:100%}',
    '.coords{display:flex;gap:12px}',
    '.coords .field{flex:1;margin-bottom:0}',
    '.coords input{width:100%}',
    'button{width:100%;padding:14px;font-size:1.05em;border:none;',
    'border-radius:8px;color:white}',
    '.save{background:#8b6914;margin-top:4px;font-size:1.1em}',
    '.locate{background:#4a7c3f}',
    '.locate:disabled{background:#b5b5b5}',
    '.note{font-size:0.8em;color:#8d8674;margin-top:6px;line-height:1.45}',
    '.sizes{display:flex;gap:10px}',
    '.sizes button{flex:1;background:#e8e0cd;color:#5a4a1a;',
    'font-weight:bold;padding:14px 0}',
    '.sizes button.sel{background:#8b6914;color:white}',
    '.sizes button.s1{font-size:1.05em}',
    '.sizes button.s2{font-size:1.45em}',
    '.sizes button.s3{font-size:1.85em}',
    '</style></head><body>',
    '<h1>Dunescape</h1>',
    '<p class="tag">A desert that follows the real sun and moon.</p>',
    '',
    '<section>',
    '<h2>Clock</h2>',
    '<div class="field">',
    '<label>Size</label>',
    '<div class="sizes">',
    sizeBtn('0', 'S', currentSize),
    sizeBtn('1', 'M', currentSize),
    sizeBtn('2', 'L', currentSize),
    '</div>',
    '<div class="note">Larger is easier to read at a glance; smaller ',
    'leaves more of the dunes visible.</div>',
    '</div>',
    '</section>',
    '',
    '<section>',
    '<h2>Landscape</h2>',
    '<div class="field">',
    '<label>Sand colour</label>',
    '<select id="sand">',
    sandOptions(currentSand),
    '</select>',
    '<div class="note">Picking an erg below sets this to match that ',
    'desert. Change it afterwards if you would rather have another.</div>',
    '</div>',
    '<div class="field">',
    '<label>Wind speed</label>',
    '<select id="wind">',
    windOptions(currentWind),
    '</select>',
    '<div class="note">How quickly the dunes drift and change shape. The ',
    'watchface redraws once a minute to spare the battery, so you catch the ',
    'landscape having moved between glances rather than moving as you ',
    'watch. At Calm the dunes shift only slightly over a whole day; at ',
    'Haboob each redraw steps them along by a couple of pixels.</div>',
    '</div>',
    '</section>',
    '',
    screenSection,
    '<section>',
    '<h2>Location</h2>',
    '<div class="note" style="margin:0 0 12px">The sun and moon follow the ',
    'sky at this location, whichever one you choose and wherever you ',
    'happen to be.</div>',
    '<div class="field">',
    locateBtn,
    locateNote,
    '</div>',
    '<div class="field">',
    '<label>Select an erg location</label>',
    '<select id="preset" onchange="applyPreset(this.value)">',
    '<option value="">-- Select --</option>',
    '<optgroup label="Sahara">',
    '<option value="31,-4,1">Erg Chebbi, Morocco</option>',
    '<option value="30,-3,0">Erg Chegaga, Morocco</option>',
    '<option value="33,7,0">Grand Erg Oriental, Algeria</option>',
    '<option value="30,0,0">Grand Erg Occidental, Algeria</option>',
    '<option value="26,-1,0">Erg Chech, Algeria/Mali</option>',
    '<option value="26,12,0">Ubari Sand Sea, Libya</option>',
    '<option value="25,13,0">Idhan Murzuq, Libya</option>',
    '<option value="18,10,0">Ténéré, Niger</option>',
    '<option value="19,36,0">Tin-Toumma, Niger</option>',
    '<option value="16,-17,1">Lompoul, Senegal</option>',
    '</optgroup>',
    '<optgroup label="Arabia &amp; Middle East">',
    '<option value="21,53,1">Rub’ al Khali (Empty Quarter)</option>',
    '<option value="29,41,1">An Nafud, Saudi Arabia</option>',
    '<option value="22,56,0">Sharqiya Sands, Oman</option>',
    '</optgroup>',
    '<optgroup label="Namibia &amp; Southern Africa">',
    '<option value="-25,15,1">Sossusvlei / Deadvlei</option>',
    '<option value="-20,13,2">Skeleton Coast</option>',
    '<option value="-24,15,1">Namib Sand Sea</option>',
    '</optgroup>',
    '<optgroup label="Asia">',
    '<option value="28,71,0">Thar Desert, India</option>',
    '<option value="27,73,0">Cholistan, Pakistan</option>',
    '<option value="38,82,2">Taklamakan, China</option>',
    '<option value="42,101,0">Badain Jaran, China</option>',
    '<option value="41,104,3">Tengger, China</option>',
    '<option value="34,53,0">Maranjab, Iran</option>',
    '</optgroup>',
    '<optgroup label="Americas">',
    '<option value="31,-113,0">Gran Desierto de Altar, Mexico</option>',
    '<option value="32,-106,2">White Sands, New Mexico</option>',
    '<option value="-30,-70,3">Atacama, Chile</option>',
    '</optgroup>',
    '<optgroup label="Australia">',
    '<option value="-25,137,1">Simpson Desert</option>',
    '<option value="-22,120,1">Great Sandy Desert</option>',
    '</optgroup>',
    '</select>',
    '</div>',
    '<div class="coords">',
    '<div class="field">',
    '<label>Latitude</label>',
    '<input type="number" id="lat" min="-90" max="90" ',
    'value="' + currentLat + '">',
    '</div>',
    '<div class="field">',
    '<label>Longitude</label>',
    '<input type="number" id="lon" min="-180" max="180" ',
    'value="' + currentLon + '">',
    '</div>',
    '</div>',
    '<div class="note">South and west are negative.</div>',
    '</section>',
    '',
    '<button class="save" onclick="done()">Save</button>',
    '',
    '<script>',
    'var dLat=' + (hasDetected ? dLat : 'null') + ';',
    'var dLon=' + (hasDetected ? dLon : 'null') + ';',
    'function useDetected(){',
    '  if(dLat===null)return;',
    '  document.getElementById("lat").value=dLat;',
    '  document.getElementById("lon").value=dLon;',
    '  document.getElementById("preset").selectedIndex=0;',
    '}',
    'function applyPreset(val){',
    '  if(!val)return;',
    '  var parts=val.split(",");',
    '  document.getElementById("lat").value=parts[0];',
    '  document.getElementById("lon").value=parts[1];',
    '  if(parts.length>2)document.getElementById("sand").value=parts[2];',
    '}',
    'var timesize="' + currentSize + '";',
    'function pickSize(v){',
    '  timesize=v;',
    '  var b=document.querySelectorAll(".sizes button");',
    '  for(var i=0;i<b.length;i++){',
    '    if(b[i].getAttribute("data-v")===v)b[i].className+=" sel";',
    '    else b[i].className=b[i].className.replace(" sel","");',
    '  }',
    '}',
    'function done(){',
    '  var lat=document.getElementById("lat").value;',
    '  var lon=document.getElementById("lon").value;',
    '  var wind=document.getElementById("wind").value;',
    '  var sand=document.getElementById("sand").value;',
    '  var t=document.getElementById("tint");',
    '  var tint=t?t.value:"";',
    '  var result=JSON.stringify({lat:lat,lon:lon,timesize:timesize,',
    '                             wind:wind,sand:sand,tint:tint});',
    '  window.location.href="pebblejs://close#"+encodeURIComponent(result);',
    '}',
    '</script></body></html>'
  ].join('\n');
}
