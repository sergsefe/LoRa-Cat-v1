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
