# LoRa Cat v1

Perfil experimental de [MeshCore](https://github.com/meshcore-dev/MeshCore/tree/0ec908371c9e3e6c9244edff323990cfcf794a88) per a Heltec WiFi LoRa 32 V4 OLED amb Companion BLE. Projecte independent. [Compilacions i descàrregues](https://github.com/sergsefe/LoRa-Cat-v1/actions/workflows/firmware.yml).

## DUO · Prototip per a dues Heltec V4 OLED

Aquesta funció experimental només envia missatges directes al company configurat. Requereix abast de ràdio directe. El xat normal de MeshCore conserva les seves rutes. No substitueix una balisa de rescat. No contacta amb el 112. Deixa els permisos de telemetria general i els anuncis de posició desactivats si vols limitar la difusió de coordenades. DUO no modifica aquests permisos.

### Preparació

1. Instal·la aquesta compilació a totes dues plaques, amb identitats diferents. Conserva una còpia de cada identitat. Connecta cada mòbil al seu dispositiu.
2. Amb els nodes a prop, intercanvia anuncis de zero salts i afegeix el contacte a cadascun. Espera almenys 8 segons després d'arrencar abans de mantenir PRG premut.
3. A la línia d'ordres local de l'app, executa `duo id` als dos nodes. Copia els 64 caràcters hexadecimals de la clau pública de B a A amb `duo pair CLAU_DE_B` i a l'inrevés. Comprova les claus en persona. No cal compartir claus privades.
4. Activa el GPS i comprova que tinguis posició. Escriu `duo on` al node que ha de respondre automàticament al company. Cal repetir-ho després de cada reinici. Per desactivar-ho, `duo off`. Per desvincular, `duo clear`.
5. Amb `duo test` prova el to local sense enviar res. Respecta el silenci del brunzidor. Amb `duo status` consulta el prefix de l'altre dispositiu i l'estat.

### Durant la sortida

Des de la pàgina principal, PRG curt passa per Meteo, DUO i SOS. A DUO, PRG llarg demana la ubicació (`duo get`). El receptor només respon al company autoritzat, amb una posició de com a màxim 60 segons i un límit d'una resposta cada 30 segons. `duo send` comparteix una posició puntual fins i tot amb resposta automàtica desactivada.

La pantalla indica distància en línia recta (m o k per km), azimut en graus des del nord geogràfic i segons des de la recepció. No detecta cap on mires. Sota 5 m s'omet el rumb. Als cinc minuts la posició remota caduca. L'edat de recepció no inclou retards de transmissió ni l'edat inicial de la fixació.

A SOS, PRG llarg prepara l'avís. Deixa anar i repeteix la pulsació llarga en menys de 7 segons per enviar. Per cancel·lar espera o canvia de pàgina. També existeix l'ordre local `duo sos CONFIRMA` que envia immediatament. El receptor veu un missatge LC1 SOS amb coordenades o SENSE GPS. El to es dispara amb el format exacte de DUO. No hi ha reintents automàtics. L'ACK només indica recepció per ràdio, no lectura ni assistència. Espera la confirmació abans de tornar a enviar. Verifica-ho prèviament en condicions controlades.

### Mapa

Desa [Duo-mapa.html](mapa/Duo-mapa.html) al dispositiu i obre'l en un navegador que executi JavaScript local. Després de rebre posició, copia el resultat de `duo map` al primer camp. El visor funciona sense connexió i genera un KML de dos punts per importar a Organic Maps. Descarrega la regió a Organic Maps abans de sortir. No hi ha actualització en directe ni cartografia inclosa. Les coordenades es poden conservar a l'historial dels missatges i al fitxer exportat.

## Pantalla meteorològica

![Exemple de la vista OLED de 128 × 64 píxels](docs/meteo.svg)

Amb la pantalla encesa, fes una pulsació curta a PRG des de la pàgina principal. La següent pulsació avança a la llista de nodes recents. La pàgina meteorològica s'actualitza aproximadament cada cinc segons mentre és visible.

L'AHT20 dona temperatura i humitat. El BMP280 dona la pressió local en hPa, sense correcció al nivell del mar. Els guions indiquen una lectura absent o fora de rang. Les xifres de la imatge són simulades. Aquesta pantalla no envia cap missatge per ràdio.

## Maquinari previst

| Component | Connexió | Prova |
| --- | --- | --- |
| OLED integrada | SDA 17, SCL 18 | Arrencada i menú |
| GPS L76K | Connector GNSS de la V4, RX 38 i TX 39 de la placa | Activar GPS i comprovar posició a l'exterior |
| AHT20 + BMP280 | 3V3, GND, SDA 4, SCL 3 | Consultar temperatura, humitat i pressió |
| Brunzidor passiu | GPIO6 cap a l'etapa amb transistor i protecció | Provar missatge directe, canal i confirmació |

No connectis un brunzidor de baixa impedància directament al GPIO. Verifica el muntatge sense alimentació. Comprova l'arrencada en fred amb els sensors connectats. Connecta l'antena LoRa abans d'encendre la placa.

## Configuració

Paràmetres inicials segons el [projecte de Catalunya](https://github.com/gabychan/meshcore-cat-firmware/blob/main/.github/workflows/build-firmware.yml) · 869,618 MHz · BW 62,5 kHz · SF7 · CR 4/6. Comprova els valors efectius a l'aplicació si ja hi havia preferències desades. El perfil manté els controladors i els avisos de MeshCore. El triple clic commuta el silenci. La telemetria es consulta amb els permisos de MeshCore. No s'ha afegit cap publicació periòdica en canals.

## Compilació

A GitHub Actions, tria **Heltec V4 OLED → Run workflow**. Els canvis de meteo/, del perfil o del flux a main també activen la compilació. Quan acabi correctament, descarrega l'artefacte LoRa-Cat-v1-Heltec-V4-OLED.

- `firmware-merged.bin` inclou l'arrencada i la taula de particions per a una instal·lació completa.
- `firmware.bin` conté l'aplicació per a una actualització compatible.
- `SHA256SUMS` permet comprovar els fitxers.

Desa la identitat i la configuració fora del repositori abans de flashejar. Prova primer una sola placa. Verifica la connexió BLE, els missatges entre dos nodes, els sons, el GPS i la telemetria local abans d'autoritzar consultes remotes. Evita publicar claus, ubicacions i registres personals.

Per reproduir la compilació localment, segueix els passos de [firmware.yml](.github/workflows/firmware.yml), inclòs el canvi de SF8 a SF7 a la còpia de MeshCore. La configuració de PlatformIO per si sola conserva l'SF original.

## Calibratge per dispositiu

A la consola del dispositiu connectat (Settings → Command Line), envia una ordre per vegada. En una instal·lació nova tots els ajustos són zero. S'admet un decimal amb punt o coma. Cada valor substitueix l'anterior i queda guardat a l'NVS de la placa. Les ordres de calibratge no s'exposen als contactes per ràdio.

| Ordre | Efecte |
| --- | --- |
| `get offsets` | Consulta els tres valors |
| `set temp_offset -1.2` | Exemple de correcció de l'AHT20 en °C (±15) |
| `set hum_offset 3.5` | Exemple en punts d'humitat relativa (±30) |
| `set pressure_offset 0.4` | Exemple de correcció del BMP280 en hPa (±50) |
| `reset offsets` | Torna a zero els tres ajustos |

Compara en condicions estables, amb la placa alimentada per bateria. Amb offsets a zero, calcula referència menys lectura del sensor. Per a la pressió, compara a la mateixa altura i sense reducció a nivell del mar. Refresca la telemetria al mòbil i espera un cicle de l'OLED. La humitat es limita a 0–100 % i es transmet en passos de 0,5 punts. Amb els dos sensors previstos, el canal 1 és el node, el 2 l'AHT20 i el 3 el BMP280. El calibratge de pressió també ajusta l'altitud baromètrica, independent de la del GPS.

Els canvis a duo/, calibration/ i meteo/ activen la compilació.
