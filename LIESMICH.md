NODISKEMU
=========

SD/MMC-Interface und -Controller für den IEEE-488-Bus
------------------------------------------------------

English version: [README.md](README.md)

Diese deutsche Fassung folgt der englischen README Abschnitt für
Abschnitt. Weichen beide voneinander ab, gilt die englische.

Einführung
----------

NODISKEMU ist eine Firmware für Geräte wie petSD, petSD+ oder Dave
Currans pet microSD, mit der der IEEE-488-Bus auf SD-Karten zugreifen
kann. Stell es dir als CBM 2031 vor, mit einem modernen Speichermedium
statt Disketten. Angeregt wurde das Projekt von MMC2IEC[1] von Lars
Pontoppidan, von dem es auch ein paar Stücke Code übernommen hat. Es lief
einmal auf derselben Hardware, bis es für den dort verwendeten ATmega32
zu groß wurde.

Die Firmware ist auf DOS- und Dateiebene schon gut mit den CBM-Laufwerken
verträglich, es bleibt aber noch viel zu tun. Wenn nicht ausdrücklich
anders beschrieben, funktioniert nichts, was Code im Laufwerk ausführen
will. Dazu gehört jeder Software-Schnelllader.

NODISKEMU ist ein Fork von sd2iec[2] von Ingo Korb (und anderen) und nicht
für Geräte mit dem seriellen Commodore-Bus gedacht, wie MMC2IEC, SD2IEC
oder uIEC. Der meiste Code ist zwar noch vorhanden, das Übersetzen für
diese Geräte kann aber jederzeit scheitern oder geht schon jetzt nicht
mehr. Für sie bleibst du besser bei sd2iec.

1. http://pontoppidan.info/lars/index.php?proj=mmc2iec
2. http://sd2iec.de


Soll das ein Witz sein?
-----------------------

Das **IST** doch ein Disk-Emulator, oder?

NODISKEMU bildet kein bestimmtes altes Commodore-Laufwerk nach. Es
emuliert weder eine 6502-CPU, noch lässt es ein Commodore-DOS laufen. Es
ist einfach ein Speicher, der auf unterster Ebene mit Funktionen wie OPEN
oder TALK umgehen kann und Befehle an Kanal 15 so auswertet wie andere
Laufwerke auch.

Der tiefere Sinn des Namens: Es gibt Unterschiede zu echten
Diskettenlaufwerken, und es wird sie immer geben.


Unterstützte Karten
-------------------
MMC-, SD- und SDHC-Karten (bzw. microSD/microSDHC) werden unterstützt,
formatiert mit FAT16 oder FAT32.

SDXC, microSDXC oder exFAT gehen nicht.

Will deine Karte nicht, formatiere sie mit dem SD Formatter 4.0, frei
erhältlich für Windows und Mac unter
https://www.sdcard.org/downloads/formatter_4/


Verträglichkeit (IEEE-488)
--------------------------

### Funktioniert ###

Geräte mit IEEE-488-Bus arbeiten mit jedem CBM/PET mit BASIC 2, BASIC 4
oder BSOS zusammen.

Die CBM-II-Serie wird voll unterstützt. Ein neueres KERNAL lohnt sich
aber, weil die älteren ein paar Fehler haben. Die PROXA-7000-Erweiterung
wird voll unterstützt.

OS-9 auf dem SuperPET soll vom FAT-Dateisystem starten, aber nicht von
Disk-Images.

### Probleme ###

Der erste PET mit BASIC 1 geht nicht, weil seine IEEE-Routinen hoffnungslos
fehlerhaft sind.

Mit Drucker-Interfaces von Ultra Electronic und mehreren Nachbauten davon
(darunter meinem) gibt es bekannte Probleme.

### Ungetestet ###

Noch nicht getestet sind die Z-RAM-Karte (eine Z80-CP/M-Karte) und die
Softbox von Small Systems Engineering Ltd., ein Z80-CP/M-Rechner am
IEEE-488-Bus.


Verzeichnisse
-------------

Die Standard-Geräteadresse des petSD ist 11, damit sie sich nicht mit dem
eingebauten Laufwerk des CBM 8296 beißt, das meist auf 8 steht. Du kannst
sogar noch ein weiteres Laufwerk als Gerät 9 betreiben, ohne dass es mit
der 11 des petSD kollidiert.

Das Directory zeigst du wie gewohnt an, entweder auf BASIC-2-Art mit

```
LOAD"$",11
LIST
```

oder mit `CATALOG` unter BASIC 4. Du kannst es zu `cA` abkürzen und die
Geräteadresse angeben:

```
cAu11
```

Dazu gibt es aber noch ein paar weitergehende Möglichkeiten:

### Directory-Filter ###

Mit =B (wie bei CMD) oder =D zeigst du nur Verzeichnisse an. Auf einem
echten Commodore-Laufwerk passt D auf alles. Versteckte Dateien nimmst du mit
*=H ins Directory auf; auf einer 1541 bewirkt das nichts. NODISKEMU
kennzeichnet versteckte Dateien mit einem H nach dem Schreibschutzzeichen,
also „PRG<H“ oder „PRG H“. Auf FAT ist eine Datei durch das Attribut
„versteckt“ verborgen.

### Nicht geschlossene Dateien ###

Eine Datei, die gerade geschrieben wird oder nie geschlossen wurde
(Stromausfall, Reset), steht wie auf einem Commodore-Laufwerk mit einem
`*` vor ihrem Typ im Directory („*SEQ“). Öffnest du sie zum Lesen, kommt
`60,WRITE FILE OPEN`; im Modify-Modus (`,M`) lässt sie sich trotzdem
lesen. In Images steht die Markierung wie bei CBM-DOS im
Directory-Eintrag, auf FAT ist es das System-Attribut: gesetzt, wenn die
Datei zum Schreiben oder Anhängen geöffnet wird, entfernt beim CLOSE. Am
PC entfernt `attrib -s` es. REL-Dateien werden nie markiert.

Directories im „kurzen“ und „langen“ Format von CMD mit Zeitstempeln gehen
auch („$=T“), einschließlich Filtern nach Zeitstempel. Die ganze Syntax
steht in einem CMD-Handbuch, hier zwei einfache Beispiele:

Kurzes Format:
```
LOAD"$=T",11
LIST
```

Langes Format:
```
LOAD"$=T:*=L",11
LIST
```

### Partitionsverzeichnis ###

Das Partitionsverzeichnis wie bei CMD ($=P) geht, auch mit Filtern
($=P:S*). Alle Partitionen haben den Typ „FAT“; das könnte sich der
Verträglichkeit wegen später zu „NAT“ ändern.

### Directory drucken ###

Das Beispiel geht von einem Drucker als Gerät 4 aus:

```
LOAD "$",11
OPEN 4,4:CMD 4
LIST
PRINT#4:CLOSE 4
```


Floppy-Befehle senden
---------------------

BASIC 2 kennt nur sehr wenige Floppy-Befehle:
`LOAD, SAVE, VERIFY, OPEN, CLOSE, GET#, INPUT#` und `PRINT#`.
Für alles, was über das Laden und Speichern von Programmen und das
Anzeigen des Directorys hinausgeht, schickst du Befehle an den
Befehlskanal 15 des Laufwerks.

Das geht auf zwei Arten: Entweder hängst du den Befehl an den OPEN-Befehl
an, oder du schickst ihn danach mit PRINT#. Ein Beispiel:

```
OPEN1,11,15,"CD:DIRNAME":CLOSE1
```
Das öffnet den logischen Kanal 1 zu Gerät 11 und schickt `CD:DIRNAME` an
den Befehlskanal 15.

BASIC 4 bringt einige weitere Befehle mit, etwa `CATALOG`. BASIC wertet
die Parameter aus und baut daraus einen Befehl, den es an den
Befehlskanal 15 schickt. Das ist also nur eine bequemere Hülle für
Floppy-Befehle und fügt keine DOS-Funktionen hinzu; ausgeführt wird
weiterhin alles im Laufwerk.

Auch die zusätzlichen Befehle von BASIC 4 sind in ihrer Verwendung recht
begrenzt. Am weitesten und bequemsten kommst du mit einem sogenannten
DOS-Wedge. Den gibt es nur im Direktmodus, nicht in Programmen.

Stell jedem Floppy-Befehl ein `@` oder `>` voran; alles danach geht an den
Befehlskanal 15, zum Beispiel:

```
@CD:DIRNAME
```

Einen ladbaren DOS-Wedge (als speicherresidentes Programm) gibt es unter
http://petsd.net/wedge.php für CBM/PET mit BASIC 2 und BASIC 4 und unter
http://cbm2wedge.sourceforge.net für die CBM-II-Serie.

Noch besser ist ein neueres Editor-ROM mit eingebautem Wedge[1] oder BSOS[2]
für den CBM 8296: Dann ist der Wedge gleich nach dem Einschalten da.

1. http://www.6502.org/users/sjgray/projects/editrom
2. https://github.com/Edilbert/BSOS


Floppy-Status abfragen
----------------------

Bei einem Fehler blinkt eine rote LED am Laufwerk. Die Fehlermeldung
bekommst du, indem du den Status vom Kanal 15 liest.

BASIC 2 hat dafür leider keinen eigenen Befehl, deshalb ist es recht
umständlich:

```
10 OPEN1,11,15
20 INPUT#1,E,E$,T,S
30 PRINT E;E$;T;S
40 CLOSE1
```

`INPUT` geht im Direktmodus nicht, du brauchst also wirklich ein kleines
Programm, um den Status zu lesen und anzuzeigen.

BASIC 4 macht es besser: Es hat die Pseudovariablen `ds` und `ds$`, die es
nach Floppy-Befehlen vom Kanal 15 aktualisiert. Manchmal verpasst es aber
eine Änderung. Wenn du dich wirklich auf den aktuellen Status verlassen
musst, bleibt dir nur der altmodische Weg.

Auch hier ist ein DOS-Wedge am bequemsten: `@` und RETURN, und du bekommst
immer den aktuellen Status.


Lange Dateinamen
----------------
Lange Dateinamen (also Namen, die nicht ins 8.3-Schema passen) werden auf
FAT unterstützt. Ein Name mit mehr als 16 Zeichen wird für den Commodore
gekürzt: Er behält seinen Anfang, eine Tilde `~` (auf dem PET als Pi),
die letzten vier Zeichen vor der Endung und die Endung. Aus
`Waterloo2-Language-No6702-1.d64` wird so `Waterlo~02-1.d64`. Mit diesem
gekürzten Namen lässt sich die Datei öffnen, auch Swap-Listen verwenden
ihn. Bis Version 1.3.1 wurde stattdessen der 8.3-Kurzname
(`WATERL~1.D64`) verwendet. Verwendest du am PC andere Zeichen als ASCII
oder am Commodore andere als deren PETSCII-Gegenstücke, siehst du auf dem
anderen System womöglich seltsame Zeichen: Lange Namen stehen als Unicode
auf der Karte, NODISKEMU wertet aber nur das untere Byte jedes Zeichens
aus.


Gültige FAT-Dateinamen
----------------------
Gültige Zeichen in Dateinamen auf FAT haben einen ASCII-Code von 32
(Leerzeichen) bis 126 („~“). Steuerzeichen sind also nicht erlaubt, nur
7-Bit-ASCII ohne einige Sonderzeichen. Verboten sind:

        " * , / \ : = ? @


Außerdem dürfen weder Leerzeichen noch Punkt („.“) am Anfang oder Ende
eines Dateinamens stehen. Enthält ein Dateiname unerlaubte Zeichen, werden
sie als `{$xx}` mit ihrem PETSCII-Code geschrieben, außer es wird eine
x00-Datei geschrieben, siehe „XEnum“ unten.


Geräteadresse ändern
--------------------
Nach dem Einschalten wird die Geräteadresse aus dem EEPROM geholt. Hat das
Gerät Jumper oder Schalter für die Adresse, übernimmt es deren Einstellung,
wenn sie sich beim Einschalten gegenüber dem letzten Mal geändert hat.

Es gibt bis zu vier Wege, die Geräteadresse zu ändern:

1. Befehl U0 (siehe dort)
2. Hardware (Jumper oder Schalter)
3. LCD-Menü
4. NODISKEMU.CFG, siehe „Mehrere Laufwerke“ unten

Jumper werden nur beim Einschalten gelesen; eine Änderung wirkt erst nach
einem Reset oder Aus- und Einschalten.

Widersprechen sich die Einstellungen (z. B. Jumper auf Adresse 10, im
EEPROM aber Adresse 9), gilt die letzte Änderung bzw. der letzte Befehl.


EEPROM-Dateisystem
------------------
**WARNUNG**: Das EEPROM-Dateisystem ist neu und kann noch Fehler haben.
Leg darauf nichts ab, dessen Verlust du dir nicht leisten kannst, und
sorg immer für eine Sicherung. Auch das Format kann sich in späteren
Versionen ändern; rechne also damit, dass die Partition irgendwann
gelöscht werden muss.

Geräte mit NODISKEMU haben immer ein EEPROM für die Einstellungen, auf
manchen ist es aber viel größer als nötig. Um den freien Platz zu nutzen
(derzeit auf jedem Mikrocontroller mit mindestens 128 KB Flash), gibt es
ein eigenes EEPROM-Dateisystem. Darauf kannst du zum Beispiel einen
kleinen Dateibrowser oder Schnelllader ablegen, der dann unabhängig von
der gerade eingesteckten Karte verfügbar ist.

Das EEPROM-Dateisystem meldet sich immer unter der letzten
Partitionsnummer an (siehe „Partitionen“ unten). In der Partitionsliste
(„$=P“) findest du seine aktuelle Nummer, oder du sprichst es über den
Alias an (siehe unten).

Damit sich leichter rechnen lässt, zählt das EEPROM-Dateisystem Blöcke zu
256 Byte statt der 254 Byte der Commodore-Laufwerke. Intern wird noch
feiner verteilt (in Sektoren zu 64 Byte); deshalb kann ein leeres
Dateisystem weniger freie Blöcke zeigen, als alle Dateien eines vollen
zusammen belegen.

Das EEPROM-Dateisystem kennt keine Unterverzeichnisse. Es lässt sich wie
üblich mit N: formatieren, Diskname und ID werden dabei ignoriert. Wie
viel hineinpasst, hängt vom Gerät ab: Auf AVR-Geräten sind es 3,25 KB und
höchstens 8 Dateien, auf dem a2iec 7 KB und höchstens 16 Dateien. Wie
viele Dateien tatsächlich passen, hängt von ihrer Länge ab; längere
Dateien brauchen mehr als einen Directory-Eintrag.


Partitionen
-----------

NODISKEMU kann wie die CMD-Laufwerke mehrere Partitionen verwalten. Die
Partitionen (die bei manchen Geräten auf getrennten Datenträgern liegen)
werden über die Laufwerksnummer in den Befehlen des Computers
angesprochen und ab 1 gezählt. Partition 0 ist ein Sonderfall: Weil die
meiste Software keine Laufwerksnummern kennt oder immer 0 schickt, zeigt
diese Partition auf die gerade gewählte Partition. Standardmäßig geht ein
Zugriff auf Partition 0 auf Partition 1. Das änderst du, indem du
„CP<num>“ an den Befehlskanal schickst, mit <num> als ASCII-Zahl von 1
bis 255. „C<Shift-P>“ (0x42 0xd0) macht dasselbe, erwartet die
Partitionsnummer aber binär als drittes Zeichen des Befehls.

Damit du das EEPROM-Dateisystem immer gleich erreichst, egal wie viele
Partitionen gerade da sind, gibt es ein besonderes Zeichen dafür: Sieht
NODISKEMU an der Stelle einer Partitionsnummer ein „!“, direkt gefolgt
von einem Doppelpunkt („!:“), greift es auf das EEPROM-Dateisystem zu,
wenn es vorhanden ist. Über seine Partitionsnummer erreichst du es
natürlich weiterhin. Außerdem lädt „$!“ immer das Directory des
EEPROM-Dateisystems (wenn vorhanden), so wie „$1“ bis „$9“ für die
Partitionen 1 bis 9.


Mehrere Laufwerke
-----------------

Mit der Build-Option `CONFIG_MULTIDRIVE` (in `config-petSD+` eingeschaltet)
kann ein Gerät gleichzeitig unter bis zu 4 Busadressen antworten. Jede
Adresse ist entweder ein Einzellaufwerk oder ein Doppellaufwerk mit
Laufwerk 0 und Laufwerk 1 wie eine CBM 4040, 8050 oder 8250. So gibt es
bis zu 8 Laufwerke auf einer SD-Karte. Jedes Laufwerk zeigt auf ein
Verzeichnis oder ein Disk-Image.

Ohne Konfigurationsdatei ändert sich nichts: Das Gerät verhält sich wie
ein einzelnes Laufwerk unter der Adresse aus dem EEPROM.

### NODISKEMU.CFG ###

Die Laufwerke stehen in der Textdatei `NODISKEMU.CFG` im Hauptverzeichnis
der Karte, eine Zeile je Laufwerk. Version 1.3.0 las `PETSD.CFG`; kommst
du von dort, benenne die Datei um (die Zeilen gelten unverändert). Den
Namen kann man beim Übersetzen mit `CONFIG_MD_CONFIG_FILE` ändern.

```
# NODISKEMU drives
8:0  = /
8:1  = /GAMES
9:0  = /WORK
10:0 = /CBM8050/DISK1.D80
10:1 = /CBM8050/DISK2.D80
```

Regeln:

- `adresse:laufwerk = pfad`, Leerzeichen um `:` und `=` sind erlaubt.
- Adressen 4 bis 30, Laufwerk 0 oder 1, höchstens 4 Geräte.
- Ein Gerät braucht Laufwerk 0; eine Zeile für Laufwerk 1 macht es zum
  Doppellaufwerk.
- Der Pfad beginnt im Hauptverzeichnis der Karte und nennt ein
  Verzeichnis oder ein Disk-Image. Namen schreibst du so, wie ein PC sie
  zeigt, lange Namen ungekürzt, z. B.
  `/My Collection/Waterloo2-Language-1.d64`. Groß- und Kleinschreibung
  spielt keine Rolle, die Höchstlänge ist 112 Zeichen. Platzhalter gehen
  nicht.
- 8.3-Kurznamen wie `/COLLEC~1` gehen noch, solltest du aber nicht
  verwenden: Sie hängen von der Reihenfolge ab, in der die Dateien
  angelegt wurden, und vom Betriebssystem. Eine zurückgespielte Sicherung
  der Karte kann dann unbemerkt auf ein anderes Verzeichnis zeigen.
- Ein Pfad zu einer Datei, die weder Verzeichnis noch Disk-Image ist,
  wird wie ein fehlender Pfad abgewiesen.
- Jede Zeile, die nicht diesem Muster folgt, ist ein Kommentar, meist mit
  `#` am Anfang. Ein Kommentar hinter einem Pfad geht nicht, er würde zum
  Teil des Pfads.
- Steht ein Laufwerk doppelt da, gilt die erste Zeile.
- Die Datei wird beim Einschalten und nach jedem Kartenwechsel gelesen.

Gibt es den Pfad von Laufwerk 1 nicht oder wird er abgewiesen, meldet
dieses Laufwerk `74,DRIVE NOT READY`. Gibt es den Pfad von Laufwerk 0
nicht, fehlt das ganze Gerät. Ist keines brauchbar, arbeitet NODISKEMU
wie früher als Einzellaufwerk unter der Adresse aus dem EEPROM.

### Drucker ###

Eine Zeile `<adresse> = printer:<pfad>` macht eine Adresse zu einem
Drucker, dessen Ausgabe in Dateien auf der Karte landet, z. B.
`4 = printer:/PRINT` (IEEE-Bus; Adressen 4 bis 30, ein Laufwerk unter
derselben Adresse hat Vorrang). Das Verzeichnis muss existieren, sonst
wird das Hauptverzeichnis verwendet. Wie ein echter Drucker hört er nur
zu: Es gibt keinen Fehlerkanal.

Druckaufträge heißen nach Datum und Uhrzeit, wenn eine Uhr eingebaut ist
(20261202-193305.PRT), sonst PRINT001.PRT, PRINT002.PRT, ... Meldet die
Uhr eine ungültige Zeit, wird sie alle 10 Sekunden neu gefragt; sobald sie
gültig ist, tragen die Aufträge das Datum im Namen. Eine neue Datei
beginnt mit einem OPEN mit Namen (`OPEN4,4,0,"TITEL"`, der Name wird nicht
gedruckt) und wenn nach 30 Sekunden Pause wieder Daten kommen. Ein OPEN
ohne Namen und sein CLOSE kommen nie auf den Bus. Alles andere, auch nach
einem CLOSE, wird deshalb an die letzte Datei angehängt; es geht also
nichts verloren, wenn ein Programm den Drucker nie schließt. Zwei Sekunden
nach dem letzten Byte wird die Datei auf die Karte geschrieben.

Die Dateien enthalten die Bytes so, wie sie gesendet wurden (PETSCII mit
allen Steuerzeichen), mit einer Ausnahme: 0x00 0x00 steht für ein
0-Byte, 0x00 0x60+n heißt, dass die folgenden Bytes über die
Sekundäradresse n kamen (bei den Commodore-Druckern 0 = Großschrift und
Grafik, 7 = Groß- und Kleinschrift; ohne Sekundäradresse zählt 0). Diese
Kennung steht am Anfang jeder Datei und bei jedem Wechsel der
Sekundäradresse. Im Directory erscheint eine .PRT-Datei als SEQ, du
kannst sie also mit OPEN ...,S,R zurücklesen; die Endung wird wie .SEQ
ausgeblendet.

### Laufwerksnummern ###

Ist `NODISKEMU.CFG` aktiv, ist die Zahl vor dem Doppelpunkt die
Laufwerksnummer des angesprochenen Geräts, keine Partitionsnummer:

| Befehl                  | Bedeutung                                  |
|-------------------------|--------------------------------------------|
| `$`                     | Directory von Laufwerk 0, dann Laufwerk 1  |
| `$1`                    | Directory von Laufwerk 1                   |
| `NAME` (lesen)          | erst Laufwerk 0 durchsuchen, dann 1        |
| `NAME` (schreiben)      | Laufwerk 0                                 |
| `0:NAME`, `1:NAME`      | Laufwerk 0 oder Laufwerk 1                 |
| `1:NAME` (Einzellaufwerk) | `74,DRIVE NOT READY`                     |

Das entspricht den Doppellaufwerken mit CBM-DOS 2, die BASIC-4-Befehle
arbeiten also wie erwartet, z. B. `DIRECTORY D1,U8`, `DLOAD"NAME",D1,U8`
oder `COPY D0,"OLD" TO D1,"NEW",U8`. Der Befehl `C` kopiert zwischen
Laufwerk 0 und Laufwerk 1 desselben Geräts.

Über CBM-DOS hinaus kannst du jedes Laufwerk jeder Adresse aus
NODISKEMU.CFG als `adresse.laufwerk` vor dem Doppelpunkt nennen, überall,
wo eine Laufwerksnummer erlaubt ist: `C11.0:NEW=8.1:OLD` kopiert ohne den
Computer zwischen zwei Adressen; `LOAD"9.0:PROG",8`,
`OPEN 2,8,2,"11.1:DATA,S,R"`, `S`, `R`, `CD` und `$11.0` (auch ohne
Doppelpunkt, wie `$1`) gehen genauso. Eine nicht eingerichtete Adresse
gibt 74,DRIVE NOT READY. Fehler werden auf dem Kanal der Adresse
gemeldet, an die der Befehl ging.

`CD`, `MD` und `RD` nehmen die Laufwerksnummer direkt nach dem Befehl:
`CD1:GAMES`, `CD1/GAMES/ACTION/`, `CD1//` (Hauptverzeichnis der Karte),
`CD1:_` (Pfeil nach links, eine Ebene höher). Ohne Nummer wirken sie auf
Laufwerk 0. Jedes Laufwerk behält sein eigenes aktuelles Verzeichnis bis
zum nächsten Kartenwechsel oder Reset; `CD` ändert `NODISKEMU.CFG` nicht.

### Adressen ändern ###

- `U0>` und `M-W 119` ändern die Adresse des angesprochenen Geräts
  (beide Laufwerke) bis zum nächsten Kartenwechsel oder Reset. Eine schon
  belegte Adresse oder eine außerhalb von 4..30 wird mit
  `30,SYNTAX ERROR` abgewiesen.
- `XW` speichert die Einstellungen wie bisher im EEPROM. Ist
  `NODISKEMU.CFG` aktiv, schreibt es außerdem die neue Adresse des
  angesprochenen Geräts in die Datei. Dabei ändert sich nur das
  Adressfeld der Zeilen dieses Geräts, alles andere bleibt, wie es ist.
  Die Datei wird erst als `NODISKEMU.TMP` geschrieben und dann umbenannt.

### LCD-Menü ###

Der Eintrag „Configure drives“ im Hauptmenü ersetzt „Change device
number“. Er listet alle Laufwerke auf. Du kannst Geräte und Laufwerk 1
hinzufügen und entfernen, Adressen ändern und mit einem Dateibrowser ein
Verzeichnis oder Disk-Image wählen; lange Namen schreibt er ungekürzt.
„Save and exit“ schreibt `NODISKEMU.CFG` Zeile für Zeile, eigene
Kommentare und Leerzeilen bleiben erhalten. Ohne `NODISKEMU.CFG` wird eine
reine Adressänderung wie bisher im EEPROM gespeichert, und es entsteht
keine Datei.

Ist `NODISKEMU.CFG` aktiv, fragt „Browse files“ zuerst, welches Laufwerk
du durchsehen willst.

### Kartenwechsel ###

Nach einem Kartenwechsel wird die Konfiguration der neuen Karte gelesen.
Ein noch offener Befehl für eine Adresse, die es auf der neuen Karte nicht
gibt, wird verworfen.

### Einschränkungen ###

- Alle Laufwerke teilen sich das FAT-Dateisystem der Karte, und die
  Firmware prüft nicht, ob eine Datei oder ein Verzeichnis von einem
  anderen Laufwerk benutzt wird. Schreib nicht von zwei Laufwerken in
  dasselbe Disk-Image (jedes Laufwerk hat seine eigene Kopie der BAM,
  Blöcke können doppelt belegt werden). Lösche (`S`), ersetze (`@:`) oder
  formatiere (`N`) kein Disk-Image, das ein anderes Laufwerk eingebunden
  hat, und entferne (`RD`) kein Verzeichnis, das ein anderes Laufwerk
  benutzt: Das kann andere Dateien und das Dateisystem der ganzen Karte
  beschädigen.
- Die Statusanzeige zeigt nur die Adressen 8 bis 11, siehe
  „Statusanzeige“.
- Schnelllader (nur IEC) sind mit mehr als einem Laufwerk ungetestet.
- Die Swap-Liste (`XS`, `AUTOSWAP.LST`, Swap-Tasten) ist in der Firmware
  derzeit abgeschaltet, mit und ohne mehrere Laufwerke.


x00-Dateien
-----------

P00/S00/U00/R00-Dateien werden transparent unterstützt: Sie erscheinen im
Directory mit ihrem internen Dateinamen statt mit dem FAT-Namen.
Umbenennen ändert nur den internen Namen. Der Befehl XE legt fest, ob beim
Schreiben x00-Endungen verwendet werden; standardmäßig legt NODISKEMU
keine x00-Dateien an.

Ohne x00 werden Zeichen, die in FAT-Namen nicht erlaubt sind, als `{$xx}`
geschrieben (siehe „XEnum“). Eine x00-Datei wird trotzdem geschrieben,
wenn es den FAT-Namen einer neuen Datei schon gibt (FAT unterscheidet A
nicht von a).

x00-Dateien werden immer gelesen, auch wenn das Schreiben ausgeschaltet
ist.

Erkannt werden sie an der Endung (P/S/U/R mit zwei Ziffern) und an der
Kennung im Header.


Disk-Images
-----------

Disk-Images werden an Endung und Dateigröße erkannt:

        Endung     Laufwerk                 Größe (mit Fehlerinfo)
        .D64/.D41  1541, 2031, 4040         174848 (175531)
        .D67       2040/3040 (DOS 1)        176640
        .D71       1571                     349696 (351062)
        .D80       8050                     533248 (535331)
        .D81       1581                     819200
        .D82       8250, SFD-1001           1066496 (1070662)
        .DNP       CMD Native Partition     ein Vielfaches von 65536

`HEADER"NAME.D64",Ixx` (`N:NAME.D64,xx`) auf einem FAT-Laufwerk legt ein
neues, formatiertes Image an (siehe „N“). Images der Festplatten
D9060/D9090 (.D60, .D90) lassen sich so anlegen, aber noch nicht
einbinden. Hat ein Image einen angehängten Fehlerinfo-Block, werden damit
Lesefehler nachgebildet. Schreiben in einen Sektor mit Fehler geht immer,
löscht den angezeigten Fehler aber nicht. D81-Images mit Fehlerinfo-Block
werden nicht unterstützt.

Achtung: Mindestens ein Programm (DirMaster v2.1/Style von THE WIZ)
erzeugt fehlerhafte DNP-Dateien. Typisches Anzeichen: Gehst du aus einem
Unterverzeichnis, das mit diesem Programm angelegt wurde, mit CD:_ (Pfeil
nach links) ins übergeordnete Verzeichnis zurück, landest du nicht dort,
sondern auf einem falschen Sektor. Das in NODISKEMU abzufangen, würde
unvertretbar viele Ressourcen kosten. Leg mit dieser DirMaster-Version
also besser keine Unterverzeichnisse an. Mit einem Hex-Editor lässt sich
der Fehler beheben; das genaue Vorgehen würde hier aber zu weit führen.

REL-Dateien
-----------

REL-Dateien (relative Dateien) funktionieren wie auf den
Commodore-Laufwerken, in Disk-Images ebenso wie auf FAT: Leg eine mit
ihrer Satzlänge an (`DOPEN#2,"NAME",L64` oder
`OPEN2,8,2,"0:NAME,L,"+CHR$(64)`), wähle einen Satz mit `RECORD#` (dem
Befehl `P`), dann lies und schreib Sätze.

In Disk-Images folgt NODISKEMU dem DOS des jeweiligen Laufwerkstyps:

- D64/D41, D71 und D80 wie 1541/4040, 1571 und 8050: nur Side-Sektoren,
  höchstens 720 Datenblöcke je Datei.
- D81 und D82 wie 1581 und 8250: mit Super-Side-Sektor, eine Datei kann
  also die ganze Diskette füllen.
- D67 (DOS 1) kennt keine REL-Dateien, DNP-Images unterstützen sie nicht.

Beim Lesen richtet sich NODISKEMU nach dem, was auf der Diskette steht;
eine REL-Datei von jedem dieser Laufwerke lässt sich also lesen. `C`
kopiert REL-Dateien Satz für Satz (siehe „C“), `V` prüft und repariert sie
(siehe „V“).

Auf FAT liegt eine REL-Datei als `name[rsNN].rel` (Standard), mit der
Satzlänge NN als Dezimalzahl im Namen und den Sätzen ohne Header einfach
hintereinander. CIT schreibt und liest dasselbe Format (siehe „CIT“), du
kannst eine REL-Datei also am PC zwischen Karte und Disk-Image hin- und
herkopieren. Beispiel: Eine Datei „KUNDEN“ mit Sätzen zu 64 Byte heißt auf
der Karte `kunden[rs64].rel` und erscheint im Directory als
`"KUNDEN" REL`. Mit XE1 oder XE2 ist sie stattdessen eine R00-Datei mit
der Satzlänge im x00-Header (`kunden.r00`). Wie bei den Laufwerken wird
eine neue oder gewachsene Datei bis zum Ende ihres letzten 254-Byte-Blocks
mit leeren Sätzen ($FF) aufgefüllt. Alte Dateien `NAME.REL` mit der
Satzlänge im ersten Byte lassen sich weiterhin lesen.


CIT
---

CIT (Commodore Image Tools, Programmname `cit`) von Stefan (natas,
MacGyver4B) legt Commodore-Disk-Images am PC an, zeigt ihren Inhalt,
wandelt sie um und repariert sie: D64, D67, D71, D80, D81, D82 und
weitere. Es läuft unter Windows, Linux und macOS, und ohne Installation
im Browser:

- Quellen und Beschreibung: https://github.com/MacGyver4B/CIT
  (MIT-Lizenz; Linux und macOS: `make`)
- Windows: `cit.exe` aus den Releases dieses Repositorys
- Browser: https://macgyver4b.github.io/CIT/

NODISKEMU und CIT folgen denselben Regeln: `V` prüft und repariert ein
Image wie `cit --repair` (`cit --check` meldet nur), und REL-Dateien
auf FAT haben dieselben Namen (`name[rsNN].rel`). Du kannst ein Image
also am PC prüfen oder reparieren und Dateien ohne Verlust zwischen
Karte und Image verschieben.


X-IMG-Disk-Imager
-----------------

Mit `CONFIG_XIMG` (in `config-petSD+` eingeschaltet) wird eine ganze
Diskette zwischen einem CBM-Laufwerk am IEEE-Bus (4040, 8050, 8250,
SFD-1001) und einem Image auf der Karte (D64, D80, D82) kopiert, in beide
Richtungen; die Festplatten D9060 und D9090 werden als D60/D90 gesichert.
Der PET bleibt Bus-Controller und lässt `tools/ximg/ximg4.prg` laufen; die
Spurdaten gehen direkt von der Floppy auf die Karte. Programm und
`X-IMG:`-Befehle sind in `tools/ximg/README.md` beschrieben (deutsch).
Bisher nur in VICE mit echter Laufwerksemulation getestet.


Große Puffer
------------

Für Befehle, die direkt auf das Speichermedium zugreifen, gibt es größere
Puffer. Einen großen Puffer bekommst du, indem du eine Datei namens
„##<d>“ öffnest (genau drei Zeichen), wobei <d> eine einzelne Ziffer ist:
die Zahl der 256-Byte-Puffer, die zu einem großen verkettet werden, z. B.
„##2“ für 512 Byte, „##4“ für 1024 Byte usw. Anders als bei einem
normalen Puffer, bei dem der Schreib-/Lesezeiger auf Byte 1 steht,
beginnt ein großer Puffer bei Byte 0, weil das dem Autor sinnvoller
erschien.

Gibt es nicht genug freie Puffer für die gewünschte Größe, steht
70,NO CHANNEL im Fehlerkanal, und es wird keine Datei geöffnet. Ist der
Dateiname nicht genau drei Zeichen lang, gibt es der Verträglichkeit
wegen einen normalen Puffer („#“).

Der Befehl B-P nimmt einen dritten Parameter mit dem oberen Byte der
Pufferposition. „B-P 9 4 1“ zum Beispiel setzt den Zeiger auf Byte 260
(1\*256+4) des Puffers auf Sekundäradresse 9.


LCD-Dateibrowser
----------------

Der LCD-Dateibrowser verwendet freie Sektorpuffer als Zwischenspeicher für
Directory-Einträge; schon ein freier Puffer genügt. Ist ein Verzeichnis
größer als der Zwischenspeicher, blätterst du einfach mit NEXT oder PREV
weiter, die angrenzenden Einträge werden automatisch nachgeladen.
„Reading...“ zeigt ein Nachladen an; dabei wird das Verzeichnis neu
gelesen, damit die Sortierung (Verzeichnisse, Images, Namen) auf FAT
erhalten bleibt. Disk-Images behalten ihre eigene Reihenfolge. Vor dem
Wechsel in ein Verzeichnis oder dem Einbinden eines Images gibt der
Browser seine Puffer frei.

SELECT auf einer normalen Datei schließt das ganze Menü und kehrt zur
Statusanzeige zurück, auf FAT ebenso wie in Disk-Images. Ein Verzeichnis
oder Disk-Image öffnest du wie gewohnt durch Auswählen. „Return to main
menu“ führt weiterhin ins Hauptmenü.

Hältst du SELECT etwa eine Sekunde gedrückt, verlässt du das Menü sofort,
aus dem Dateibrowser wie aus dem Hauptmenü. Steht der Cursor auf einem
Verzeichnis oder Disk-Image, wird es vorher geöffnet, wie bei einem kurzen
Druck. Ein kurzer Druck wirkt erst beim Loslassen, damit er sich von einem
langen unterscheiden lässt. Ein so gewähltes Verzeichnis gilt bis zum
nächsten Kartenwechsel oder Neustart; `NODISKEMU.CFG` wird nicht geändert.

Namen erscheinen so, wie der PET sie auflistet: in Großbuchstaben, oder
gemischt bei Namen mit geshifteten Buchstaben (gemischt geschriebene Namen
vom PC). Backslash, Pfeil nach oben, Pfeil nach links und Pi haben eigene
Zeichen, jedes andere Grafikzeichen erscheint als kariertes Kästchen.
Lange Namen werden wie im Directory auf 16 Zeichen gekürzt (siehe „Lange
Dateinamen“); bleibt eine Zeile eine Sekunde markiert, läuft der volle
Name (bis zu 40 Zeichen) durch.

Hältst du PREV oder NEXT gedrückt, wird das Blättern nach zwei und vier
Sekunden schneller, mit Wiederholabständen von 150, 80 und 40 ms. Nach
dem Loslassen oder einem Richtungswechsel geht es wieder langsam los.


Statusanzeige
-------------

Auf einem Display mit 20x4 Zeichen zeigt die Statusanzeige die Laufwerke
der Adressen 8 bis 11, eines je Zeile. In der letzten Spalte steht
senkrecht der Busname (IEEE oder IEC), in der Spalte davor ein kleines
Zeichen für die Art des Laufwerks:

        #08                I
        #09                E
        #10:1 T018 S00    4E
        #11:0/ARBEIT      FE

- `#10:1` sind Adresse und Laufwerk. Das `#` wird zu einem Balken, solange
  der Computer auf dieses Laufwerk zugreift; der Balken bleibt noch eine
  Sekunde nach dem letzten Zugriff stehen. Das wirkt also wie eine
  Aktivitäts-LED je Laufwerk.
- Das kleine Zeichen in der vorletzten Spalte (kleiner als die übrigen
  Zeichen) ist F für ein FAT-Verzeichnis, P für ein DNP-Image oder
  bei einem Disk-Image die letzte Ziffer des Commodore-Laufwerks: 4 für
  D64 (4040, 1541; auch D41 und D67), 7 für D71 (1571), 0 für D80 (8050),
  1 für D81 (1581), 2 für D82 (8250). Adressen ohne Laufwerk dieses Geräts
  haben kein Zeichen.
- Bei einem Disk-Image zeigt die Zeile Spur und Sektor, bei einem
  FAT-Laufwerk das Verzeichnis. Lange Pfade, der Name einer offenen Datei
  und Fehlertexte laufen durch die Zeile.
- Eine Adresse ohne Laufwerk dieses Geräts bleibt dem IEEE-Bus überlassen.
  Antwortet dort ein anderes Laufwerk, zeigt die Zeile, was der Computer
  damit macht: Die Bytes seines OPEN und von Kanal 15 werden mitgelesen,
  rein passiv.

Die Anzeige hat nur für vier Adressen Platz: Laufwerke ab Adresse 12 und
der Drucker (siehe „Drucker“) funktionieren, erscheinen aber nicht.
Kleinere Displays behalten die bisherige Statusanzeige.


Diagnose
--------

Weil manche SD-Steckplätze unzuverlässige Kartenerkennungsschalter zu
haben scheinen, gibt es auf den Geräten mit SD-Karte einen Testmodus
dafür. Du schaltest ihn ein, indem du beim Einschalten die Taste PREV
gedrückt hältst.

Geräte mit eingebautem LCD (also der petSD+) zeigen die Diagnose auf dem
Display, wenn das Menü eingeschaltet ist (siehe auch Befehl XM).

Halte beim petSD+ PREV gedrückt, bis die Startprüfung fertig ist, um in
die Diagnose zu kommen, oder NEXT, um den LCD-Kontrast einzustellen.

Das Folgende gilt nur für Geräte ohne eingebautes LCD (also den alten
petSD und den pet microSD):

Die rote LED (dirty) zeigt den Kartenerkennungsschalter: Leuchtet sie, ist
der Schalter geschlossen. Das heißt nicht, dass die Verbindung zur Karte
klappt, sondern nur, dass der mechanische Schalter im Steckplatz
geschlossen ist.

Auf Geräten mit zwei von NODISKEMU gesteuerten LEDs zeigt die grüne LED
(busy) den Schreibschutzschalter: Leuchtet sie, ist der Schreibschutz an.
Wegen der Bauart der Schreibschutzkerbe bei SD-Karten stimmt die Anzeige
nur, wenn die Karte ganz eingesteckt ist.

Den Diagnosemodus verlässt du, indem du das Gerät aus- und wieder
einschaltest oder einmal NEXT drückst.


Weitere wichtige Hinweise
-------------------------

- Hältst du beim Einschalten die Taste für den Diskettenwechsel (vorwärts)
  gedrückt, verwendet die Software Standardwerte statt der Werte im
  EEPROM. (TODO: derzeit abgeschaltet)
- Überschreiben (@foo) löscht zuerst die alte Datei.
- Dateigrößen im Directory sind in Blöcken (zu 254 Byte) angegeben, die
  Meldung „blocks free“ zählt aber eigentlich freie Cluster. Das ist ein
  Kompromiss aus Verträglichkeit, Genauigkeit und Codegröße.
- Wenn bekannt, wird das untere Byte des Zeigers auf die nächste Zeile im
  Directory auf (Dateigröße MOD 254)+2 gesetzt, damit sich die genaue
  Dateigröße bei Bedarf berechnen lässt. Die 2 wird addiert, damit der
  Wert nie mit dem Endezeichen (0) oder dem Standardwert (1, verwendet
  zumindest von 1541 und 1571) verwechselt werden kann.
- Unterstützt deine Hardware mehr als eine SD-Karte, setzt der Wechsel
  einer Karte die aktuelle Partition auf 1 und das aktuelle
  Verzeichnis aller Partitionen auf das Hauptverzeichnis zurück. Das nur
  für die gewechselte Karte zu tun, würde viele Probleme machen, wenn
  alte und neue Karte unterschiedlich viele Partitionen haben.
- Wenn du ein Programm schreibst, das NODISKEMU aus irgendeinem Grund
  erkennen muss, nimm dafür NICHT M-R. Nimm den Befehl UI und prüfe, ob
  die Meldung „nodiskemu“ enthält.


Referenz der Floppy-Befehle
---------------------------

### B-A/B-F ###

        B-A: laufwerk spur sektor
        B-F: laufwerk spur sektor

Belegt oder gibt einen Block in der BAM eines eingebundenen Images frei,
wie ein Commodore-Laufwerk: B-A belegt den Block, wenn er frei ist; sonst
belegt es nichts und meldet `65,NO BLOCK` mit dem nächsten freien Block
(weiter hinten auf derselben Spur, dann auf den folgenden Spuren) oder
`65,NO BLOCK,00,00`, wenn die Diskette voll ist. B-F meldet nie einen
Fehler. Ein FAT-Verzeichnis hat keine Blöcke zum Belegen: B-A meldet dort
`65,NO BLOCK,00,00`, B-F tut nichts.


### B-P ##

        B-P: kanal position

Setzt den Pufferzeiger des angegebenen Kanals auf einen neuen Wert.
`B-P: 2 1` setzt den Zeiger von Kanal 2 auf den Anfang des Datenbereichs
im Direktzugriffspuffer.


### B-R/B-W ###

        B-R: kanal laufwerk spur sektor
        B-W: kanal laufwerk spur sektor

Liest und schreibt Blöcke auf die umständliche Art. Nimm in neuen
Programmen besser U1/U2.


### C ###

Kopierbefehl, sollte mit CMD verträglich sein. Die Syntax ist

        C[partition][pfad]:zielname=[[partition][pfad]:]quellname[,[[p][p]:]quellname...]

Damit kannst du mehrere Dateien in eine Zieldatei kopieren; alle
Quelldateien werden dann an die Zieldatei angehängt. Jeder Quellname wird
für sich ausgewertet und gilt relativ zum aktuellen Verzeichnis. In
Quellnamen sind Platzhalter erlaubt, kopiert wird aber nur die erste
passende Datei.

Das Kopieren von REL-Dateien sollte gehen, ist aber nicht gut getestet.
REL- und andere Dateien beim Anhängen zu mischen, geht nicht.

Nur mit Laufwerksnummern, wie bei den Commodore-Doppellaufwerken
(BASIC 4.0: COPY D0 TO D1 schickt „C1=0“), werden alle Dateien eines
Laufwerks mit ihren Namen kopiert: „C1=0“ oder zwischen zwei beliebigen
Laufwerken „C11.0=8.1“. Unterverzeichnisse werden ausgelassen. Ein
Namensmuster und ein Typfilter wie bei LOAD"$" beschränken das Kopieren
auf die passenden Dateien: „C1=0:LOG*=S“ (alle SEQ-Dateien, die mit LOG
beginnen), „C9.1=9.0:GAME“ (eine Datei, gleicher Name); passt keine, gibt
es 62,FILE NOT FOUND. „$0:LOG*=S“ (siehe „$“) sagt vorher, wie viele es
sind. Steht ein Name auf dem Ziel schon, endet das Kopieren mit
63,FILE EXISTS (die Dateien davor sind kopiert); dasselbe Laufwerk auf
beiden Seiten gibt 64,FILE TYPE MISMATCH.


### CD ###

CD (change directory) wählt das aktuelle Verzeichnis und bindet
Disk-Images ein oder aus. Unterverzeichnisse werden mit derselben Syntax
wie bei den CMD-Laufwerken angesprochen, Laufwerks- und
Partitionsnummern werden dabei aber ganz ignoriert.

Kurzübersicht:

Befehl         | Bemerkung
---------------|------------------------------------------------------------
`CD:_`         |wechselt ins übergeordnete Verzeichnis (_ ist auf dem PET der Pfeil nach links)
`CD_`          |ebenso
`CD:foo`       |wechselt nach foo
`CD/foo`       |ebenso
`CD//foo`      |wechselt nach \foo
`CD/foo/:bar`  |wechselt nach foo\bar
`CD/foo/bar`   |ebenso

Platzhalter gehen überall im Pfad. Um in ein Disk-Image zu wechseln, muss
die Image-Datei der letzte Teil des Pfads sein, nach einem Schrägstrich
oder einem Doppelpunkt.

Um Images ein- oder auszubinden, wechselst du in sie wie in ein
Verzeichnis und verlässt sie mit CD:_ (Pfeil nach links auf dem PET).
Images werden an Endung und Dateigröße erkannt; ob eine Datei wirklich
ein gültiges Image ist, lässt sich nicht zuverlässig feststellen.

### CP, C\<Shift-P> ###

Wechselt die aktuelle Partition, Einzelheiten unter „Partitionen“ oben.

### D ###

Duplizieren, wie bei den Commodore-Doppellaufwerken (BASIC 4.0:
BACKUP D0 TO D1 schickt „D1=0“): kopiert ein ganzes Disk-Image Sektor für
Sektor auf ein anderes Image desselben Typs und derselben Größe, „D1=0“
von Laufwerk 0 auf Laufwerk 1 oder zwischen zwei beliebigen Laufwerken
„D11.0=8.1“ (siehe „Laufwerksnummern“). Das Ziel wird ganz überschrieben,
auch Name und ID.

Fehler: 31,SYNTAX ERROR ohne „=“, 74,DRIVE NOT READY für ein Laufwerk,
das es nicht gibt, 64,FILE TYPE MISMATCH, wenn nicht beide Laufwerke
Images desselben Typs und derselben Größe haben (ein FAT-Verzeichnis lässt
sich nicht duplizieren, nimm dafür C), 26,WRITE PROTECT ON für ein
schreibgeschütztes Ziel-Image.

Der direkte Sektorzugriff früherer Versionen (DI, DR, DW auf rohe Sektoren
des Speichers) wurde entfernt.

### $ ###

Zählt Directory-Einträge und meldet den freien Platz, ohne ein Directory
zu laden; ein BASIC-Programm im Speicher bleibt also erhalten:

        PRINT#15,"$9.0:LOG*=S":INPUT#15,E,E$,T,S

Die Syntax ist die von LOAD"$...": Laufwerk, Namensmuster, Typfilter
(=P, =S, =U, =R, =C, =D). E$ ist die Zeile „BLOCKS FREE“ des Directorys,
VAL(E$) die Zahl der Blöcke; T*256+S ist die Zahl der passenden Einträge
(versteckte nicht mitgezählt), „$:NAME“ sagt also, ob es die Datei gibt.
Beispiel: „00,661 BLOCKS FREE.,00,03“.

Auf einem FAT-Laufwerk mit mehr als 65535 freien Blöcken bleibt die Zahl
bei 65535, und der freie Anteil wird angehängt, auch im Directory:
„65535 BLOCKS FREE. 97.32%“.


### G-P ###

Partitionsinfo holen, Einzelheiten im CMD-FD/HD-Handbuch. Die Angaben sind
teilweise erfunden; Rückmeldungen sind willkommen.


### MD ###

Legt ein Verzeichnis an (make directory). MD hat eine ähnliche Syntax wie
CD und legt das Verzeichnis nach dem Doppelpunkt (:) relativ zu dem
Verzeichnis davor an.

`MD/foo/:bar` legt bar in foo an

`MD//foo/:bar` legt bar in \foo an


### M-R, M-W, M-E ###

Ist mit XR keine Datei eingerichtet, sieht M-R in einer kleinen internen
Tabelle gängiger Adressen zur Laufwerkserkennung nach und liefert Daten,
die die meisten unterstützten Schnelllader in einen verträglichen Modus
zwingen (z. B. 1541-Modus für Dreamload und ULoad Model 3, abgeschalteter
Schnelllader beim Action Replay 6). Ist die Adresse unbekannt, kommen
mehr oder weniger zufällige Daten zurück.

Leider liest GEOS zur Laufwerkserkennung ziemlich große Teile des
Laufwerks-ROMs mit M-R, die sich nicht sinnvoll in die interne Tabelle
aufnehmen lassen. Damit die Laufwerkserkennung von GEOS mit NODISKEMU
richtig funktioniert und sich zwischen den Modi 1541/71/81 wechseln lässt,
gibt es eine dateibasierte M-R-Emulation: Ist mit dem Befehl XR eine Datei
als Quelle für M-R eingerichtet, wird ihr Inhalt für M-R-Befehle
geliefert, die eine Adresse im Bereich $8000-$ffff lesen wollen. Die
ROM-Datei sollte eine Kopie des ROM-Inhalts einer 1541/71/81 sein (Header
werden automatisch übersprungen), ihr Name darf höchstens 16 Zeichen lang
sein. Bei einem M-R-Befehl wird die Datei an drei Stellen gesucht:

1. im aktuellen Verzeichnis der aktuellen Partition
2. im Hauptverzeichnis der aktuellen Partition
3. im Hauptverzeichnis der ersten Partition

Wird die Datei an keiner dieser Stellen gefunden oder tritt beim Lesen
ein Fehler auf, gilt die interne Tabelle. Beachte: Die ROM-Datei wird NUR
für M-R verwendet. Außer in sehr speziellen Fällen, in denen die
Laufwerkserkennung scheitert (z. B. GEOS), verschlechtert sie
wahrscheinlich die Verträglichkeit von NODISKEMU, weil die meisten
eingebauten Schnelllader nur die 1541-Variante des Laders erkennen.

Beim Schreiben in den Speicher kennt NODISKEMU die Adresse, mit der eine
1541 ihre Geräteadresse ändert, und ändert dann seine eigene Adresse auf
den gewünschten Wert. Außerdem prüft es, ob die gesendeten Daten zu einem
der bekannten Software-Schnelllader passen, damit beim M-E der richtige
Emulationscode verwendet wird.


### N ###

Formatiert ein Disk-Image (new). Der zugehörige BASIC-4-Befehl ist
`HEADER`.

`N:name,id` formatiert das eingebundene Disk-Image (`N:name` ohne ID
löscht nur das Directory). Bei DNP-Images wird der Befehl ignoriert,
außer das aktuelle Verzeichnis ist das Hauptverzeichnis des DNP-Images.

`N:NAME.EXT,id` mit der Endung eines Disk-Images legt eine neue
Image-Datei an und formatiert sie; der Diskname ist der Dateiname ohne
Endung. Bekannte Typen: D64 (D41), D67, D71, D81, D80, D82 und die
Festplatten D60 (D9060) und D90 (D9090). Die ID ist nötig, eine schon
vorhandene Datei gibt `63,FILE EXISTS`.

- In einem FAT-Verzeichnis wird das Image dort angelegt und nicht
  eingebunden: Ein Programm, das diesen Befehl schickt, will sich meist
  selbst darum kümmern.
- Auf einem Laufwerk mit eingebundenem Image wird die neue Datei daneben
  angelegt und tritt an dessen Stelle, wie eine frisch eingelegte und
  formatierte Diskette.

Disketten-Images werden vollständig formatiert (jeder Block gelöscht).
Die Festplatten-Images bekommen nur ihre Struktur (Schnellformat) und
lassen sich noch nicht einbinden: Auf einem Laufwerk mit eingebundenem
Image meldet `N:` dann `79,IMAGE FILE INVALID` und lässt das Laufwerk im
Verzeichnis der neuen Datei.


### P ###

Positionieren geht nicht nur bei REL-Dateien, sondern auch bei normalen
Dateien auf einer FAT-Partition. Für normale Dateien ist das Format
`"P"+chr$(kanal)+chr$(lo)+chr$(midlo)+chr$(midhi)+chr$(hi)`;
damit springst du auf den Versatz `hi*2^24+midhi*65536+256*midlo+lo`
(ab 0 gezählt) in der Datei. Schickst du weniger als vier Bytes für den
Versatz, gelten die fehlenden als null.


### R ###

Benennt eine Datei um. Achtung: Der neue Name kommt zuerst!

        R:NEUERNAME=ALTERNAME

Umbenennen sollte wie bei den CMD-Laufwerken funktionieren; die
Fehlermeldungen bei ungültigen Zeichen im Namen können abweichen.


### RD ###

RD (remove directory) kann nur Unterverzeichnisse des aktuellen
Verzeichnisses entfernen.

`RD:foo` löscht foo


### S ###

Löscht (scratch) eine Datei.

`S:DELETEME,METOO` löscht `DELETEME` und `METOO`.

Platzhalter gehen uneingeschränkt, Verzeichnisse werden ignoriert. Mehrere
durch Komma getrennte Dateien gehen auch; ihre Zahl ist nur durch die
größte Befehlslänge begrenzt (meist 100 bis 120 Zeichen).


### T-R und T-W ###

Hat deine Hardware eine Echtzeituhr (RTC), gibt es die Befehle T-R (Zeit
lesen) und T-W (Zeit schreiben). Ohne RTC geben beide
30,SYNTAX ERROR,00,00 zurück; ist eine RTC da, aber nicht richtig
gestellt, gibt T-R 31,SYNTAX ERROR,00,00 zurück.

Beide Befehle erwarten ein viertes Zeichen für das Zeitformat. Bei T-W
folgt die neue Zeit direkt auf dieses Zeichen, ohne Leerzeichen oder
anderes dazwischen. Bei den Formaten A, B und D wird genau das Format
erwartet, das T-R mit demselben Formatzeichen liefert; beim Format I wird
der Wochentag ignoriert und aus dem Datum berechnet.

Die Formate:

- „A“SCII: "SUN. 01/20/08 01:23:45 PM"+CHR$(13)
  Der Wochentag ist einer von "SUN.", "MON.", "TUES", "WED.", "THUR",
  "FRI.", "SAT.". Das Jahr ist modulo 100.

- „B“CD oder „D“ezimal:
   Beide Formate verwenden 9 Bytes für die Zeit. Bei BCD ist alles
   BCD-codiert, bei Dezimal werden die Zahlen unverändert gesendet bzw.
   ausgewertet.

Byte        | Wert
------------|----------------------------------------------------------------
           0| Wochentag (0 für Sonntag)
           1| Jahr (modulo 100 bei BCD; -1900 bei Dezimal, also 108 für 2008)
           2| Monat (ab 1)
           3| Tag (ab 1)
           4| Stunde (1-12)
           5| Minute (0-59)
           6| Sekunde (0-59)
           7| AM/PM-Flag (0 ist AM, alles andere PM)
           8| CHR$(13)


Beim Stellen der Uhr gilt ein Jahr unter 80 als 20xx. Jahre nach 2099
werden nicht unterstützt. T-W weist Jahre außerhalb des Bereichs mit
31,SYNTAX ERROR,00,00 ab.

- „I“SO-8601-Teilmenge: "2008-01-20T13:23:45 SUN"+CHR$(13)
  Dieses Format entspricht ISO 8601 und hängt eine Abkürzung des
  Wochentags an, aus derselben Tabelle wie beim Format A, aber ohne das
  vierte Zeichen. Bei T-W wird alles nach den Sekunden ignoriert und der
  Wochentag aus dem Datum berechnet. Zum Stellen der Uhr muss das Jahr in
  diesem Format immer mit Jahrhundert angegeben werden. Unterstützt
  werden die ISO-Jahre 1980 bis 2099. Um Platz zu sparen, nimmt NODISKEMU
  beim Stellen mit T-WI nur genau diese Darstellung an und keine andere
  nach ISO 8601.


### U0 ###

  Die Geräteadresse lässt sich mit "U0>"+chr$(neue adresse) ändern;
  andere U0-Befehle gibt es derzeit nicht.


### U1/U2 ###

Blöcke lassen sich uneingeschränkt lesen und schreiben, solange ein
Disk-Image eingebunden ist.

`U1 kanal laufwerk spur sektor` liest einen Block,
`U2 kanal laufwerk spur sektor` schreibt einen Block


### UI/UJ ###

Soft-/Hard-Reset: UI setzt nur die Meldung „73,...“ im Fehlerkanal, UJ
schließt alle aktiven Puffer, setzt aber weder das aktuelle Verzeichnis
noch das eingebundene Image, die Swap-Liste oder sonst etwas zurück.


### U < Shift-J > ###

Echter Hard-Reset: Dieser Befehl startet den AVR-Prozessor neu (am
Bootloader vorbei, falls einer installiert ist). < Shift-J > hat den
Zeichencode 202.


### V ###

Prüft ein eingebundenes Disk-Image (validate; D64/D41, D67, D71, D81, D80,
D82; DNP noch nicht): Die BAM wird wie bei einem Commodore-Laufwerk neu
aus dem Directory aufgebaut, mit diesen Unterschieden:

- Ein falscher Verweis, eine Schleife oder eine Kette, die in die Blöcke
  einer anderen Datei läuft, wird abgeschnitten: Der letzte gute Block
  bekommt den Verweis 0/$FF, und die Blockzahl des Eintrags wird
  berichtigt. Gemeinsam benutzte Blöcke behält die Datei, die im
  Directory zuerst kommt. Eine Datei ohne eigenen Block bleibt zum
  Hinweis als DEL-Eintrag mit Verweis auf den Header im Directory
  stehen.
- Eine Schleife oder ein falscher Verweis im Directory selbst beendet das
  Directory an dieser Stelle.
- Eine nicht geschlossene Datei (`*`) wird geschlossen, wenn ihre Kette
  vollständig ist, jeder Block in der alten BAM belegt ist und keine
  geschlossene Datei denselben Namen hat (ein unterbrochenes Ersetzen mit
  `@:`); sonst wird sie gelöscht, wie es CBM-DOS immer tut.
- Trennlinien (Verweis auf 0/0 oder auf den Header) und Partitionen der
  1581 (ein Bereich von Blöcken) bleiben erhalten.
- REL-Dateien: Sind Datenkette und Side-Sektoren in Ordnung, bleiben
  beide erhalten. Kaputte Side-Sektoren werden aus der Datenkette neu
  aufgebaut (auf D81/D82 mit Super-Side-Sektor); eine kaputte Datenkette
  wird in der Reihenfolge intakter Side-Sektoren neu verkettet. Ist beides
  kaputt, bleiben die Daten als USR-Datei und die Side-Sektoren als
  DEL-Datei mit demselben Namen erhalten, es geht also nichts verloren.

Das sind die Regeln von CIT (`cit --repair`, siehe „CIT“). Ein hier
geprüftes Image sieht danach also genauso aus wie ein mit CIT repariertes.
Noch nicht umgesetzt: DNP-Images und nicht geschlossene Dateien auf FAT.


X: Erweiterte Befehle
---------------------

### XEnum ###

Setzt den „Endungsmodus“ (file extension mode). Er legt fest, ob Dateien
auf FAT mit x00-Header und -Endung geschrieben werden oder nicht. Mögliche
Werte für num:


        0: Nie x00-Dateien schreiben (SEQ/USR/REL mit Endung, Standard)
        1: x00-Dateien für SEQ/USR/REL schreiben, nicht für PRG
        2: Immer x00-Dateien schreiben
        3: Endungen für SEQ/USR/REL, ohne x00-Header
        4: Wie 3, aber auch für PRG

Bei Modus 3 oder 4 wird das Ausblenden der Endungen automatisch
eingeschaltet. Die Einstellung lässt sich mit XW im EEPROM speichern. Der
Standard ist 0 mit ausgeblendeten Endungen (XE+): Eine PRG-Datei behält
ihren einfachen Namen, SEQ-, USR- und REL-Dateien bekommen ihren Typ in
den FAT-Namen und erscheinen mit diesem Typ. Eine x00-Datei (Modus 2)
bewahrt den vollen CBM-Namen, ihren Typ und die Satzlänge in ihrem
Header. Eine schon im EEPROM gespeicherte Einstellung bleibt.

Ohne x00 (Modi 0, 3, 4 und PRG in Modus 1) wird der CBM-Name als FAT-Name
geschrieben: ungeshiftete Buchstaben als a-z, geshiftete als A-Z, jedes
Zeichen ohne genaue Entsprechung als `{$xx}` mit seinem PETSCII-Code
(Grafik, Shift-Leerzeichen, Pfund, Pfeile, `" * , / : < = > ? \ |`, `[`
sowie ein Leerzeichen oder Punkt am Anfang oder Ende), nie als ähnlich
aussehendes Zeichen. SEQ und USR bekommen `.SEQ`/`.USR`, REL-Dateien
`name[rsNN].rel`, PRG in Modus 4 `.PRG`. Beim Lesen wird `{$xx}` wieder
zu denselben Bytes; eine Datei wandert also ohne Verlust zwischen Karte,
PC und CIT. Geshiftete Buchstaben in einem Namen, den FAT nur als 8.3
(ohne langen Namen) speichert, werden ebenfalls als `{$xx}` geschrieben,
weil 8.3-Namen Groß- und Kleinschreibung verlieren. Gibt es den FAT-Namen
schon (FAT unterscheidet A nicht von a), wird die Datei als x00
geschrieben.

Damit Programme, die D64-Dateien schreiben, weiter funktionieren, werden
PRG-Dateien mit der Endung D64, D41, D71, D81, D80, D82 oder DNP
immer ohne x00-Header und ohne zusätzliche PRG-Endung geschrieben.


### XE+ / XE- ###
Schaltet das Ausblenden der Endungen ein bzw. aus. Ist es eingeschaltet,
verlieren Dateien auf FAT mit der Endung PRG/SEQ/USR/REL ihre Endung und
bekommen den Dateityp, den die Endung angibt: Aus APPLICATION.PRG wird
eine PRG-Datei „APPLICATION“, aus „README.SEQ“ eine SEQ-Datei „README“.
Die Einstellung lässt sich mit XW im EEPROM speichern. Standard ist
eingeschaltet (+); bis Version 1.3.1 war es ausgeschaltet. Ist es
ausgeschaltet, erscheint eine im Modus 0 als NAME.SEQ geschriebene
SEQ-Datei als PRG-Datei „NAME.SEQ“.


### XInum ###
Schaltet die Anzeige von Disk-Images um. Bei num = 0 erscheint die Datei
mit ihrem normalen Typ im Directory, bei 1 erscheinen alle einbindbaren
Dateien als Verzeichnis (DIR), lassen sich aber weiterhin auch als Datei
ansprechen, und bei 2 erscheinen sie doppelt: einmal mit ihrem normalen
Typ und einmal als Verzeichnis. Standard ist 0; mit XW lässt sich die
Einstellung dauerhaft speichern.

1 oder 2 kann bei Software nützlich sein, die für CMD-Geräte geschrieben
wurde und Disk-Images von sich aus nicht als einbindbar erkennt. Wegen
Einschränkungen des Befehls CD in seiner jetzigen Form kann solche
Software aber auch mit dieser Einstellung noch am Einbinden eines
Disk-Images scheitern.


### X\*+ / X\*-  ###
Schaltet den *-Vergleich wie bei der 1581 ein bzw. aus. Ist er
eingeschaltet, werden Zeichen nach einem * mit dem Ende des Dateinamens
verglichen; ist er ausgeschaltet, werden alle Zeichen nach einem *
ignoriert. Die Einstellung lässt sich mit XW im EEPROM speichern,
Standard ist eingeschaltet (+).


###XDdrv=val ###
Laufwerke einrichten. Auf Geräten mit ATA oder mehreren Laufwerkstypen
lassen sich damit Laufwerke einschalten oder umsortieren. drv ist der
Laufwerksplatz (0-7), val einer dieser Werte:

                0: ATA-Gerät Master
                1: ATA-Gerät Slave
                4: erstes SD/MMC-Gerät
                5: zweites SD/MMC-Gerät
                6: (reserviert)
               15: kein Gerät

Wählen lassen sich nur Geräte, die die jeweilige Hardware unterstützt;
für nicht unterstützte Gerätetypen gibt es einen Fehler. Ein Gerät kann
auch nicht auf mehreren Laufwerksplätzen liegen. ATA-Geräte lassen sich
damit zwar umsortieren, davon wird aber dringend abgeraten; nimm dafür
die Master/Slave-Jumper der ATA-Geräte. Um die Laufwerkseinrichtung
zurückzusetzen, setze alle Plätze auf „kein Gerät“. Der Wert lässt sich
mit XW dauerhaft im EEPROM speichern.


### XD? ###

Zeigt die aktuelle Laufwerkseinrichtung. Beispiel:
`03,D:00=04:01=00:02=01,10,01`. Die Spur gibt die aktuelle Geräteadresse
an, der Sektor weitere Statusinformationen zur Laufwerkseinrichtung.

### XM+ / XM- ###
Schaltet das LCD-Menü ein bzw. aus (nur auf manchen Geräten). Ist es
ausgeschaltet, können die Signalleitungen der Tasten zum Lesen der
Geräteadresse von DIP-Schaltern verwendet werden. Der Befehl speichert die
Einstellung automatisch im EEPROM und startet das Gerät neu, damit sie
gilt. Standard ist eingeschaltet (+).


### X ###
X ohne weitere Zeichen meldet den aktuellen Stand aller erweiterten
Einstellungen über den Fehlerkanal, ähnlich wie DolphinDOS. Beispiel:
"03,J-:C152:E01+:B+:*+,08,00". Die Spur gibt die aktuelle Geräteadresse
an.


### XS:name ###

Richtet eine Swap-Liste ein. Zeilen, die mit einem Semikolon (`;`)
beginnen, sind Kommentare und werden übersprungen.


### XS ###
Schaltet die Swap-Liste ab.


### XR:name ###
Legt die Datei für die dateibasierte M-R-Emulation fest.


### XR ###
Schaltet die dateibasierte M-R-Emulation ab.

Siehe „M-R, M-W, M-E“ oben. Die Einstellung lässt sich mit XW dauerhaft
im EEPROM speichern.


### XW ###
Einstellungen im EEPROM speichern

Dieser Befehl speichert die aktuellen Einstellungen im EEPROM. Sie werden
bei jedem Reset des AVR automatisch gelesen, deine Änderungen bleiben also
auch nach dem Ausschalten erhalten.

Gespeichert werden der Endungsmodus, die Laufwerkseinrichtung und die
aktuelle Geräteadresse. Hast du die Geräteadresse per Software geändert,
startet NODISKEMU mit dieser Adresse, außer du hast die Adress-Jumper (falls
vorhanden) inzwischen anders gesteckt als beim Speichern. Man kann sich
das so vorstellen, dass eine bestimmte Jumperstellung eine andere Adresse
bedeutet, falls dir das logisch genug erscheint.

Ist eine NODISKEMU.CFG aktiv, schreibt XW außerdem die neue Adresse des
angesprochenen Geräts in diese Datei, siehe „Mehrere Laufwerke“.

Die Rangfolge „Hardware schlägt Software schlägt Hardware“ wurde gewählt,
damit du NODISKEMU auch dann noch erreichst, wenn es per Software auf eine
Adresse eingestellt ist, die schon ein anderes Gerät am Bus belegt, ohne
dass du dieses Gerät zum Umstellen abbauen musst (z. B. bei einem C128D).

### X? ###
Erweiterte Versionsabfrage


Dieser Befehl liefert die erweiterte Versionskennung: die Version, den
beim Übersetzen eingestellten Prozessortyp und die Endung der
Konfigurationsdatei (entspricht meist dem Kurznamen der Hardware, für die
NODISKEMU übersetzt wurde).


Versionsnummern
---------------

Releases haben eine gerade Nebenversionsnummer (1.2.0, 1.4.0, ...). Eine
ungerade Nebenversionsnummer kennzeichnet eine Vorabversion der nächsten
geraden: 1.3.0, 1.3.1, 1.3.2, ... sind Release-Kandidaten für 1.4.0.

Der Bootloader übernimmt eine Firmware-Datei von der Karte nur, wenn sie
eine passende Versionsnummer trägt. Ein Release trägt seine eigene
Versionsnummer, ein Release-Kandidat (und jeder andere Vorab-Build) die
Version 0. Beim Start vergleicht der Bootloader die Datei auf der Karte
mit der Firmware im Flash:

- Ein Release wird installiert, wenn es neuer ist als die Firmware im
  Flash oder wenn im Flash eine Firmware mit Version 0 steckt.
- Eine Firmware mit Version 0 wird immer installiert, wenn sie sich von
  der Firmware im Flash unterscheidet.

Du kannst also jederzeit von einem Release zu einem Release-Kandidaten und
zurück wechseln. Das ist auch der Weg zurück zu einem älteren Release,
nur mit einer SD-Karte:

1. Leg einen Release-Kandidaten auf die Karte und schalte das Gerät ein:
   Er wird installiert, weil er Version 0 hat.
2. Lösch ihn von der Karte, leg das ältere Release auf die Karte und
   schalte das Gerät wieder ein: Es wird installiert, weil im Flash jetzt
   Version 0 steckt.
3. Lösch die Firmware-Datei von der Karte.

Lösch die Firmware-Datei nach jedem Update von der Karte: Ein
Release-Kandidat, der auf der Karte bleibt, wird beim nächsten Start
wieder installiert, sobald eine andere Firmware im Flash steckt.


Fertige Binärdateien
--------------------

Die Entwicklungsquellen werden einmal täglich für alle unterstützten
Hardware-Varianten übersetzt, wenn sich etwas geändert hat. Diese
Binärdateien gibt es unter http://petsd.net/nightlies.php?lang=en,
zusammen mit einer Anleitung zum Update.


Hinweise zum Übersetzen
-----------------------
NODISKEMU braucht avr-libc in Version 1.8.x.

NODISKEMU lässt sich in mehreren Konfigurationen übersetzen, gesteuert
über Konfigurationsdateien. Standardmäßig sucht das Makefile eine Datei
namens „config“; einen anderen Namen gibst du auf der Kommandozeile mit
„make CONFIG=dateiname[,dateiname...]“ an, z. B.:

        make CONFIG=configs/config-petSD+

Die AVRDUDE-Einstellungen gehen standardmäßig vom Programmer Atmel ISP
mkII aus. Verwendest du einen anderen, musst du die Einstellungen in
`scripts/avr/variables.mk` ändern, Abschnitt *Programming Options
(avrdude)*.

Um die Fuses erstmals zu setzen oder zu berichtigen (nur einmal nötig),
rufst du das Ziel fuses des Makefiles auf, z. B.:

        make CONFIG=configs/config-petSD+ fuses

Zum Programmieren der Firmware rufst du das Ziel program auf, z. B.:

        make CONFIG=configs/config-petSD+ program

Den Quellen liegt eine Beispielkonfiguration „config-example“ bei, dazu
gekürzte Dateien passend zu den Release-Binärdateien. Willst du NODISKEMU
für eigene Hardware übersetzen, musst du womöglich auch arch-config.h
anpassen, um die Port-Belegung zu ändern.


LCD- und OLED-Displays auf der Platine
--------------------------------------

Dieselbe Firmware unterstützt HD44780-kompatible Zeichen-LCDs und
WS0010-Zeichen-OLEDs am vorhandenen 4-Bit-Displayanschluss. Der
Displaytyp muss nicht eingestellt werden. Die Initialisierung stellt nach
einem Reset des Prozessors die Bus-Ausrichtung wieder her, auch nach
einer unterbrochenen Byte-Übertragung. Vor dem ersten Befehl wartet sie
500 ms, bis die Versorgung des Displays stabil ist.

Der Befehl der WS0010 zum Einschalten und für den Zeichenmodus ist auf
einem HD44780 auch eine gültige Cursorbewegung; das folgende Löschen des
Displays stellt dessen Adresse und Verschiebung wieder her. Das Verhalten
des Controllers deckt `testcode/lcd-init/test_init.py` ab; echte
Displaymodule müssen noch an der Hardware geprüft werden.


Copyright
---------

Copyright (C) 2007-2026  Ingo Korb <ingo@akana.de>

Copyright (C) 2015-2026 Nils Eilers <nils.eilers@gmx.de>

NODISKEMU ist ein Fork von sd2iec von Ingo Korb (und anderen),
http://sd2iec.de

Teile beruhen auf Code von anderen, Einzelheiten in den Kommentaren in
main.c.

- JiffyDos-Senden nach Code von M. Kiesel
- FAT-LFN-Unterstützung und viele andere Ideen und viel Code von Jim Brain
- Unterstützung des Final-Cartridge-III-Schnellladers von Thomas Giesel
- IEEE-488-Unterstützung von Nils Eilers

Freie Software AUSSCHLIESSLICH unter der GPL Version 2, Einzelheiten in
den Kommentaren in main.c und in COPYING.


Abkündigungen
-------------
Folgende Funktionen werden oder könnten künftig entfernt werden:

- Partitionsunterstützung

#### M2I-Unterstützung ####
M2I ist überflüssig, seit P00 transparent unterstützt wird. Willst du
deine Software im M2I-Format weiter verwenden, wandle die Dateien ins
P00-Format um (z. B. mit m2itopc64.c) und stell dein Gerät auf den
Endungsmodus 2 (XE2). Mir sind keine M2I-Dateien für den PET bekannt,
das sollte also niemandem wehtun.

#### Partitionsunterstützung ####
Commodores Festplatten kannten keine Partitionen, Windows kommt mit
mehreren Partitionen auf einer SD-Karte nicht zurecht, und sie vertragen
sich nicht mit mehreren Laufwerken je Gerät.

Weiterlesen
-----------

- https://en.wikipedia.org/wiki/Commodore_DOS
- http://lmgtfy.com/?q=commodore+dos+floppy+manual+8050
