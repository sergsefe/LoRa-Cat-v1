from pathlib import Path
import shutil

folder = Path("src/helpers/ui/companion-new")
source = folder / "UITask.cpp"
code = source.read_text()
for old, new in [
    ('#include "UITask.h"', '#include "UITask.h"\n#include "Meteo.h"'),
    ('    FIRST,\n    RECENT,', '    FIRST,\n    METEO,\n    RECENT,'),
    ('    display.setColor(UIColor::title_bkg);\n    display.fillRect(0, 0, display.width(), 12);', '''    if (_page == HomePage::METEO) {
      refresh_sensors();
      display.setColor(UIColor::primary_txt);
      LPPReader data(sensors_lpp.getBuffer(), sensors_lpp.getSize());
      meteo::draw(display, meteo::decode(data));
      return 5100;
    }
    display.setColor(UIColor::title_bkg);
    display.fillRect(0, 0, display.width(), 12);''')
]:
    if code.count(old) != 1:
        raise RuntimeError(f"Unexpected MeshCore source: {old}")
    code = code.replace(old, new)
shutil.copyfile(Path(__file__).with_name("Meteo.h"), folder / "Meteo.h")
source.write_text(code)

# Corrections shared by the OLED and all environmental telemetry requests.
shutil.copyfile(Path(__file__).parent.parent / "calibration/CatCal.h", "src/CatCal.h")
def patch(name, edits):
    path = Path(name)
    data = path.read_text()
    for before, after in edits:
        if data.count(before) != 1:
            raise RuntimeError(f"Unexpected source in {name}: {before}")
        data = data.replace(before, after)
    path.write_text('#include <CatCal.h>\n' + data)

patch("src/helpers/sensors/EnvironmentSensorManager.cpp", [
    ("bool EnvironmentSensorManager::begin() {", "bool EnvironmentSensorManager::begin() {\n  catCal::load();"),
    ("""  AHTX0.getEvent(&humidity, &temp);
  lpp.addTemperature(ch, temp.temperature);
  lpp.addRelativeHumidity(ch, humidity.relative_humidity);""",
     """  if (!AHTX0.getEvent(&humidity, &temp)) return;
  if (!isfinite(temp.temperature) || !isfinite(humidity.relative_humidity)) return;
  lpp.addTemperature(ch, catCal::temp(temp.temperature));
  lpp.addRelativeHumidity(ch, catCal::humidity(humidity.relative_humidity));"""),
    ("""  lpp.addBarometricPressure(ch, BMP280.readPressure() / 100);
  lpp.addAltitude(ch, BMP280.readAltitude(TELEM_BMP280_SEALEVELPRESSURE_HPA));""",
     """  float raw = BMP280.readPressure() / 100.f;
  if (!isfinite(raw) || raw <= 0) return;
  float p = catCal::pressure(raw);
  if (p < 300 || p > 1100) return;
  lpp.addBarometricPressure(ch, p);
  lpp.addAltitude(ch, 44330.f * (1.f - powf(p / TELEM_BMP280_SEALEVELPRESSURE_HPA, 0.1903f)));""")
])
# Only connected companion and local serial CLI. Leave radio command handling unchanged.
patch("examples/companion_radio/MyMesh.cpp", [
    ("if (!handleCommand(text, 0, reply_buf))", "if (!catCal::command(text, reply_buf) && !handleCommand(text, 0, reply_buf))"),
    ("if (handleCommand(cli_command, 0, reply_buf))", "if (catCal::command(cli_command, reply_buf) || handleCommand(cli_command, 0, reply_buf))")
])
