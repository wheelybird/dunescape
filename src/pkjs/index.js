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
  var url = 'data:text/html,' + encodeURIComponent(
    generateConfigPage(currentLat, currentLon, currentSize, currentWind,
                       currentSand, dLat, dLon));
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
    if (isNaN(lat)) lat = 25;
    if (isNaN(lon)) lon = -6;
    if (isNaN(timesize)) timesize = 1;
    if (isNaN(wind)) wind = 2;
    if (isNaN(sand)) sand = 0;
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
    localStorage.setItem('lat', lat.toString());
    localStorage.setItem('lon', lon.toString());
    localStorage.setItem('timesize', timesize.toString());
    localStorage.setItem('wind', wind.toString());
    localStorage.setItem('sand', sand.toString());

    Pebble.sendAppMessage({
      'LAT': lat, 'LON': lon, 'TIMESIZE': timesize, 'WIND': wind,
      'SAND': sand
    }, function() {
      console.log('Config sent: lat=' + lat + ' lon=' + lon
                  + ' timesize=' + timesize + ' wind=' + wind
                  + ' sand=' + sand);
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
  ['0', 'Golden', 'the Sahara, Arabia, the Thar'],
  ['1', 'Red', 'the Namib, the Simpson, Erg Chebbi'],
  ['2', 'Pale', 'White Sands, the Taklamakan'],
  ['3', 'Stone', 'the Atacama, the Tengger']
];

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
                            currentSand, dLat, dLon) {
  var hasDetected = (dLat !== '' && dLon !== '');
  var locateBtn = hasDetected
    ? '<button class="locate" onclick="useDetected()">'
      + 'Use my location (' + dLat + '\u00b0, ' + dLon + '\u00b0)</button>'
    : '<button class="locate" disabled>'
      + 'Location not available</button>';
  var locateNote = hasDetected
    ? ''
    : '<div class="note">Location is detected when the watchface starts. '
      + 'Try reopening settings.</div>';

  return [
    '<!DOCTYPE html><html><head>',
    '<meta name="viewport" content="width=device-width,initial-scale=1">',
    '<title>Dunescape Settings</title>',
    '<style>',
    'body{font-family:sans-serif;margin:20px;background:#f5f0e8;color:#333}',
    'h1{font-size:1.4em;color:#8b6914}',
    'p{color:#666;font-size:0.9em;line-height:1.4}',
    '.field{margin:16px 0}',
    'label{display:block;margin-bottom:6px;font-weight:bold}',
    'select,input{padding:10px;font-size:1em;border:1px solid #ccc;',
    'border-radius:6px;box-sizing:border-box}',
    'select{width:100%}',
    '.coords{display:flex;gap:12px}',
    '.coords .field{flex:1}',
    '.coords input{width:100%}',
    'button{width:100%;padding:14px;font-size:1.1em;',
    'border:none;border-radius:8px;margin-top:12px;color:white}',
    '.save{background:#8b6914;margin-top:20px}',
    '.locate{background:#4a7c3f}',
    '.locate:disabled{background:#999}',
    '.note{font-size:0.8em;color:#999;margin-top:6px}',
    'hr{border:none;border-top:1px solid #ddd;margin:20px 0}',
    'h2{font-size:1.1em;color:#555;margin-bottom:8px}',
    '.sizes{display:flex;gap:10px}',
    '.sizes button{flex:1;margin-top:0;background:#ddd6c4;color:#5a4a1a;',
    'font-weight:bold;padding:16px 0}',
    '.sizes button.sel{background:#8b6914;color:white}',
    '.sizes button.s1{font-size:1.1em}',
    '.sizes button.s2{font-size:1.5em}',
    '.sizes button.s3{font-size:1.9em}',
    '</style></head><body>',
    '<h1>Dunescape</h1>',
    '',
    '<div class="field">',
    '<h2>Time size</h2>',
    '<div class="sizes">',
    sizeBtn('0', 'S', currentSize),
    sizeBtn('1', 'M', currentSize),
    sizeBtn('2', 'L', currentSize),
    '</div>',
    '<div class="note">How large the clock is drawn. Larger sizes are ',
    'easier to read on the watch; smaller ones leave more of the dunes ',
    'visible.</div>',
    '</div>',
    '',
    '<hr>',
    '',
    '<div class="field">',
    '<h2>Wind speed</h2>',
    '<select id="wind">',
    windOptions(currentWind),
    '</select>',
    '<div class="note">How quickly the dunes drift and change shape. The ',
    'watchface redraws once a minute to spare the battery, so you catch the ',
    'landscape having moved between glances rather than moving as you ',
    'watch. At Calm the dunes shift only slightly over a whole day; at ',
    'Haboob each redraw steps them along by a couple of pixels.</div>',
    '</div>',
    '',
    '<hr>',
    '',
    '<div class="field">',
    '<h2>Sand colour</h2>',
    '<select id="sand">',
    sandOptions(currentSand),
    '</select>',
    '<div class="note">Choosing an erg below sets this to match that ',
    'desert. Change it afterwards if you would rather have another.</div>',
    '</div>',
    '',
    '<hr>',
    '',
    '<p>Set the location for the solar and lunar cycle. Selecting your ',
    'location or an erg below will update the coordinates. You can also ',
    'edit the latitude and longitude directly.</p>',
    '',
    locateBtn,
    locateNote,
    '',
    '<hr>',
    '',
    '<div class="field">',
    '<h2>Select an erg</h2>',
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
    '<option value="18,10,0">T\u00e9n\u00e9r\u00e9, Niger</option>',
    '<option value="19,36,0">Tin-Toumma, Niger</option>',
    '<option value="16,-17,1">Lompoul, Senegal</option>',
    '</optgroup>',
    '<optgroup label="Arabia &amp; Middle East">',
    '<option value="21,53,1">Rub\u2019 al Khali (Empty Quarter)</option>',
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
    '</select></div>',
    '',
    '<hr>',
    '',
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
    '<p>S and W are negative. The sun and moon will match the sky at ',
    'this location, regardless of where you are.</p>',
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
    '  var result=JSON.stringify({lat:lat,lon:lon,timesize:timesize,wind:wind,sand:sand});',
    '  window.location.href="pebblejs://close#"+encodeURIComponent(result);',
    '}',
    '</script></body></html>'
  ].join('\n');
}
