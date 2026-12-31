window.__krbI18nRegister('de', 'lessons', {
  "chapters": {
    "1": {
      "title": "Variablen, Konstanten & Versiegelung",
      "shortTitle": "01 • Variablen & Versiegelung"
    },
    "2": {
      "title": "Typsystem & Laufzeitverträge",
      "shortTitle": "02 • Typen & Verträge"
    },
    "3": {
      "title": "Operatoren & Kontrollfluss",
      "shortTitle": "03 • Kontrollfluss"
    },
    "4": {
      "title": "Sammlungen & Verschachtelte Mutationen",
      "shortTitle": "04 • Sammlungen"
    },
    "5": {
      "title": "Ausnahmen & Fehlertoleranz",
      "shortTitle": "05 • Ausnahmen"
    },
    "6": {
      "title": "Funktionen, Closures & Hooks",
      "shortTitle": "06 • Funktionen & Hooks"
    },
    "7": {
      "title": "Objektorientierte Programmierung",
      "shortTitle": "07 • Klassen & OOP"
    },
    "8": {
      "title": "Module & Standardbibliotheken",
      "shortTitle": "08 • Module & Std"
    }
  },
  "lessons": {
    "1": {
      "title": "Konsolenausgabe & Feder-Kommentare",
      "summary": "Steuere Zeilenumbrüche zwischen paste und pasteLn und dokumentiere Code mit ~~-Kommentaren.",
      "body": "<p>Jede Anweisung in Kuroba endet mit <code>;</code>. Zwei eingebaute Anweisungen schreiben auf die Standardausgabe:</p>\n      <ul>\n        <li><code>paste(val)</code> gibt ohne Zeilenumbruch aus, sodass die nächste Ausgabe in derselben Zeile fortgesetzt wird.</li>\n        <li><code>pasteLn(val)</code> gibt aus und schließt die Zeile mit einem Zeilenumbruch ab.</li>\n      </ul>\n      <p>Einzeilige Kommentare beginnen mit <code>~~</code>, und mehrzeilige Blockkommentare verwenden <code>~~{{ ... }}</code>:</p>\n      <pre><code class=\"language-kuroba\">~~ Build one line from two calls:\npaste(\"Mode: \");\npasteLn(\"Turbo\"); ~~ Outputs \"Mode: Turbo\"</code></pre>\n      <p><strong>Aufgabe:</strong> Schreibe ein Skript, das <strong>zwei exakte Zeilen</strong> ausgibt:</p>\n      <pre><code>Booting: OK\nCore Online</code></pre>\n      <p><em>Einschränkung:</em> Setze die erste Zeile mithilfe von sowohl <code>paste(...)</code> als auch <code>pasteLn(...)</code> zusammen.</p>",
      "hint": "Gib \"Booting: \" ohne Zeilenumbruch aus, schließe diese Zeile dann mit \"OK\" ab und gib schließlich \"Core Online\" in einer eigenen Zeile aus.",
      "checks": [
        "Kombiniert paste(...) und pasteLn(...) in deinem Skript",
        "Die Konsolenausgabe entspricht dem zweizeiligen Boot-Banner"
      ]
    },
    "2": {
      "title": "Feder-String-Interpolation",
      "summary": "Formatiere berechnete Ausdrücke direkt innerhalb von Strings ohne manuelle Verkettung.",
      "body": "<p>Durch das Voranstellen von <code>~</code> vor ein String-Literal wird es zu einer interpolierten Vorlage, in der jeder Ausdruck innerhalb von <code>{...}</code> direkt ausgewertet wird:</p>\n      <pre><code class=\"language-kuroba\">ivar item = \"Potion\";\nivar qty = 3;\nivar unitCost = 25;\npasteLn(~\"{qty}x {item} = {qty * unitCost}g\");\n~~ 3x Potion = 75g</code></pre>\n      <p><strong>Aufgabe:</strong> Deklariere <code>pilot = \"Raven\"</code>, <code>sector = 9</code>, <code>baseFuel = 90</code> und <code>reserveFuel = 45</code>. Erstelle mittels String-Interpolation eine Variable namens <code>beacon</code>, die Pilot, Sektor und den gesamten Treibstoff-Prozentsatz anzeigt:</p>\n      <pre><code>[Sector 9] Raven - Fuel: 135%</code></pre>\n      <p>Gib <code>beacon</code> in der Konsole aus.</p>",
      "hint": "Du kannst Rechenausdrücke direkt innerhalb von {...} in einem ~\"...\"-String-Literal auswerten.",
      "checks": [
        "Verwendet Feder-String-Interpolation",
        "Berechnet die Treibstoffsumme dynamisch innerhalb von beacon",
        "Gibt die formatierte beacon-Zeile aus"
      ]
    },
    "3": {
      "title": "Veränderlichkeit vs. Unveränderlichkeit",
      "summary": "Wähle das passende Deklarations-Schlüsselwort für veränderliche Werte versus unveränderliche Invarianten.",
      "body": "<p>Kuroba trennt veränderlichen Zustand von festen Invarianten:</p>\n      <pre><code class=\"language-kuroba\">ivar hp = 100;       ~~ Mutable: can be reassigned\niconst MAX_HP = 100; ~~ Constant: locked forever</code></pre>\n      <p>Der Versuch, eine <code>iconst</code>-Bindung zu ändern, löst sofort einen Laufzeitfehler <code>[TypeError]</code> aus.</p>\n      <p><strong>Aufgabe:</strong> Schreibe ein kleines Physik-Snippet, das folgende Regeln erfüllt:</p>\n      <ul>\n        <li><code>GRAVITY</code> muss eine unveränderliche Konstante mit dem Wert <code>10</code> sein.</li>\n        <li><code>velocity</code> muss eine veränderliche Variable sein, die bei <code>25</code> startet und dann um das <strong>Doppelte</strong> von <code>GRAVITY</code> erhöht wird (sodass sie <code>45</code> erreicht).</li>\n      </ul>",
      "hint": "Deklariere GRAVITY mit iconst und velocity mit ivar, und aktualisiere velocity anschließend durch Addieren von GRAVITY * 2.",
      "checks": [
        "GRAVITY ist als Konstante mit dem Wert 10 gesperrt",
        "velocity ist veränderlich und erreicht 45"
      ]
    },
    "4": {
      "title": "Parallele & Broadcast-Deklarationen",
      "summary": "Verdichte ausführliche Variablendeklarationen zu Mehrfachdeklarationen und Wert-Broadcasts.",
      "body": "<p>Mehrere Bezeichner in einer einzelnen Deklaration können entweder passende kommagetrennte Werte erhalten oder sich einen einzelnen Broadcast-Ausdruck teilen:</p>\n      <pre><code class=\"language-kuroba\">ivar min, max = 1, 99;       ~~ Distinct values\nivar north, south, east = 0; ~~ Broadcasts 0 to all three</code></pre>\n      <p><strong>Aufgabe:</strong> Deklariere mit <strong>höchstens 2 Deklarationsanweisungen insgesamt</strong> (einmal <code>ivar</code> und einmal <code>iconst</code>):</p>\n      <ul>\n        <li>Die veränderlichen Variablen <code>cols</code> (<code>80</code>) und <code>rows</code> (<code>24</code>).</li>\n        <li>Die unveränderlichen Konstanten <code>BORDER_TOP</code>, <code>BORDER_BOTTOM</code> und <code>BORDER_SIDE</code>, alle mit dem Wert <code>1</code>.</li>\n      </ul>",
      "hint": "Gruppiere die beiden veränderlichen Dimensionen in einer ivar-Anweisung und weise den drei iconst-Randkonstanten in einer zweiten Anweisung per Broadcast den Wert 1 zu.",
      "checks": [
        "Verwendet höchstens einmal das Schlüsselwort ivar und einmal iconst",
        "cols == 80 und rows == 24 bleiben veränderlich",
        "Alle drei Randkonstanten sind gleich 1 und gesperrt"
      ]
    },
    "5": {
      "title": "Versiegelter Zustand & Einmal-Entsperrung",
      "summary": "Ändere geschützten Zustand sicher über explizite Entsperrfenster und manuelles Wiederverriegeln.",
      "body": "<p>Eine <code>isealed</code>-Variable weist Schreibzugriffe ab, bis du mit <code>unlock</code> eine einzelne Mutation autorisierst. Sobald eine Zuweisung erfolgt, wird sie <strong>automatisch wieder versiegelt</strong>:</p>\n      <pre><code class=\"language-kuroba\">isealed stage = 1;\nstage.unlock;\nstage = 2;    ~~ Succeeds, and 'stage' is immediately sealed again!\n\nstage.unlock;\nstage.lock;   ~~ Cancels an unlock manually without writing</code></pre>\n      <p><strong>Aufgabe:</strong> Implementiere eine Schlüsselrotations-Sequenz:</p>\n      <ul>\n        <li>Deklariere die versiegelten Variablen <code>accessCode = 100</code> und <code>backupCode = 777</code>.</li>\n        <li>Rotiere <code>accessCode</code> zweimal: zuerst auf <code>200</code>, dann auf <code>950</code>, und stelle sicher, dass sie am Ende versiegelt ist.</li>\n        <li>Entsperre <code>backupCode</code> und brich die Entsperrung anschließend manuell ab, ohne den Wert zu ändern, sodass er bei <code>777</code> bleibt und gesperrt ist.</li>\n      </ul>",
      "hint": "Denke daran, dass die automatische Wiederversiegelung nach der ersten Zuweisung an accessCode greift, sodass ein zweiter Schreibzugriff ein eigenes unlock benötigt. Verwende lock, um ein ungenutztes unlock abzubrechen.",
      "checks": [
        "Verwendet unlock und manuelles lock",
        "accessCode erreicht 950 und endet versiegelt",
        "backupCode ist weiterhin 777 und endet versiegelt"
      ]
    },
    "6": {
      "title": "Atomare Vertauschungen & Scope-Hygiene",
      "summary": "Rotiere drei Variablen mittels In-Place-Vertauschungen und entferne sensible temporäre Zugangsdaten aus dem Speicher.",
      "body": "<p>Der native Tauschoperator <code>&lt;-&gt;</code> tauscht zwei Ziele atomar aus, ohne eine temporäre Variable anzulegen, während <code>kill</code> eine veränderliche Variable vollständig aus dem Gültigkeitsbereich entfernt:</p>\n      <pre><code class=\"language-kuroba\">ivar x = 1;\nivar y = 2;\nx &lt;-&gt; y;\n\nivar otp = \"9912\";\nkill otp; ~~ Referencing 'otp' afterwards raises ReferenceError</code></pre>\n      <p><strong>Aufgabe:</strong> Beginne mit der Deklaration von <code>gold = \"BronzeRunner\"</code>, <code>silver = \"GoldRunner\"</code>, <code>bronze = \"SilverRunner\"</code> und <code>leakedSession = \"SESSION_SECRET_99\"</code>. Bringe danach <strong>ausschließlich mit <code>&lt;-&gt;</code>-Vertauschungen</strong> (keine <code>=</code>-Neuzuweisungen nach der Deklaration!) jeden Läufer in die passende Variable und entferne <code>leakedSession</code> aus dem Gültigkeitsbereich.</p>",
      "hint": "Zwei Vertauschungen reichen aus, um einen 3er-Zyklus zu rotieren! Tausche zuerst gold mit silver und schau dir dann an, was in silver und bronze steht.",
      "checks": [
        "Verwendet <->-Vertauschungen zum Rotieren des Podiums",
        "Keine =-Neuzuweisungen nach den anfänglichen ivar-Deklarationen",
        "gold, silver und bronze enthalten ihre jeweils passenden Läufer",
        "leakedSession wurde aus dem Speicher entfernt"
      ]
    },
    "7": {
      "title": "Luftschleusen-Handshake-Protokoll",
      "summary": "Boss-Aufgabe: Koordiniere Konstanten, versiegelten Luftschleusen-Zustand, Zugangsdaten-Löschung und Telemetrie-Formatierung.",
      "body": "<p><strong>Boss-Szenario:</strong> Schreibe die Andocksequenz für die Raumstation <code>STATION_ID</code> (eine unveränderliche Konstante mit dem Wert <code>\"ORB-4\"</code>):</p>\n      <ul>\n        <li>Deklariere zwei invertierte Klemmen: <code>innerClamp = \"DEPRESSURIZED\"</code> und <code>outerClamp = \"PRESSURIZED\"</code>, und tausche ihre Zustände direkt in-place.</li>\n        <li>Deklariere die versiegelte Variable <code>airlockLog = \"IDLE\"</code>.</li>\n        <li>Berechne eine temporäre veränderliche Variable <code>handshakeKey = 320 + 84</code>, verwende sie per Interpolation, um <code>airlockLog</code> auf <code>\"ORB-4|PRESSURIZED|404\"</code> zu aktualisieren, und <strong>zerstöre</strong> <code>handshakeKey</code> danach aus dem Speicher.</li>\n        <li>Gib <code>airlockLog</code> in der Konsole aus.</li>\n      </ul>",
      "hint": "Deklariere STATION_ID mit iconst, tausche die Klemmen mit <->, entsperre airlockLog vor dem Schreiben des interpolierten Strings, lösche handshakeKey mit kill und rufe pasteLn(airlockLog) auf.",
      "checks": [
        "STATION_ID ist eine unveränderliche Konstante mit dem Wert \"ORB-4\"",
        "Klemmen wurden in-place vertauscht",
        "airlockLog ist mit dem formatierten Handshake-String wieder versiegelt",
        "Temporärer handshakeKey wurde zerstört",
        "Konsole gibt \"ORB-4|PRESSURIZED|404\" aus"
      ]
    },
    "8": {
      "title": "Typverträge & Automatische Konvertierung",
      "summary": "Wandle uneinheitliche String-/Zahleneingaben in stark typisierte Variablen um, die ihren Typ bei jeder Neuzuweisung durchsetzen.",
      "body": "<p>Das Anhängen von <code>~Type</code> (<code>Int</code>, <code>Float</code>, <code>String</code>, <code>Bool</code>) an eine Variable konvertiert eingehende Werte automatisch und hält diesen Vertrag bei jeder künftigen Zuweisung aktiv:</p>\n      <pre><code class=\"language-kuroba\">ivar~Int retries = \"3\";    ~~ Stored as Int 3\nretries = 4.9;             ~~ Truncated to Int 4\nivar~Bool online = \"TRUE\"; ~~ Stored as Bool TRUE</code></pre>\n      <p><strong>Aufgabe:</strong> Beginne mit den rohen Konfigurationswerten <code>rawPlayers = \"12\"</code>, <code>rawTick = \"62.5\"</code> und <code>rawRanked = 1</code>. Deklariere typisierte Vertragsvariablen <code>maxPlayers</code> (<code>Int</code>), <code>tickRate</code> (<code>Float</code>) und <code>rankedMode</code> (<code>Bool</code>), initialisiert aus diesen Roheingaben, und erhöhe <code>maxPlayers</code> anschließend um <code>4</code>.</p>",
      "hint": "Hänge ~Int, ~Float und ~Bool an, wenn du maxPlayers, tickRate und rankedMode aus den Rohvariablen deklarierst.",
      "checks": [
        "maxPlayers erzwingt bei künftigen Neuzuweisungen einen Int-Vertrag",
        "maxPlayers hat den Wert 16",
        "tickRate ist Float 62.5 und rankedMode ist Bool TRUE"
      ]
    },
    "9": {
      "title": "Strikte Non-Nullable-Verträge",
      "summary": "Härte kritische Variablen ab, sodass NULL zur Laufzeit abgewiesen wird statt sich still weiterzuverbreiten.",
      "body": "<p>Eine normale typisierte Variable wie <code>ivar~String host</code> erlaubt weiterhin <code>NULL</code>. Das Einschließen des Typs in Klammern <code>~(Type)</code> erzwingt einen <strong>strikten Non-Nullable-Vertrag</strong>:</p>\n      <pre><code class=\"language-kuroba\">ivar~String optionalTag = NULL;  ~~ OK (nullable)\nivar~(String) primaryHost = \"db.local\";\n~~ primaryHost = NULL;           ~~ [TypeError]!</code></pre>\n      <p><strong>Aufgabe:</strong> Deklariere eine Datenbankkonfiguration mit:</p>\n      <ul>\n        <li>Non-nullable <code>dbHost</code> mit dem Wert <code>\"127.0.0.1\"</code>.</li>\n        <li>Non-nullable <code>dbPort</code>, aus <code>\"5432\"</code> in einen <code>Int</code> konvertiert.</li>\n        <li>Nullable <code>String</code>-Variable <code>dbPassword</code>, initialisiert mit <code>NULL</code>.</li>\n      </ul>",
      "hint": "Verwende ~(String) und ~(Int) für die beiden Pflichtparameter und nullable ~String für dbPassword.",
      "checks": [
        "dbHost == \"127.0.0.1\", dbPort == 5432 (Int) und dbPassword ist NULL",
        "Sowohl dbHost als auch dbPort weisen NULL-Zuweisungen zur Laufzeit ab"
      ]
    },
    "10": {
      "title": "Präfix-Casting im laufenden Ausdruck",
      "summary": "Konvertiere Operanden innerhalb arithmetischer Ausdrücke, ohne die ursprünglichen Variablen zu verändern.",
      "body": "<p>Wenn in Kuroba eine Seite von <code>+</code> ein <code>String</code> ist, führt <code>+</code> eine String-Verkettung durch (<code>\"10\" + 5</code> &rarr; <code>\"105\"</code>). Um numerisch zu rechnen, ohne die Quellvariablen zu verändern, caste einzelne Ausdrücke mit <code>[Type]</code>:</p>\n      <pre><code class=\"language-kuroba\">ivar a = \"8\";\nivar b = \"2.5\";\nivar prod = [Int]a * [Float]b; ~~ 20.0 (a is still \"8\")</code></pre>\n      <p><strong>Aufgabe:</strong> Deklariere drei <code>String</code>-Variablen: <code>subtotal = \"250\"</code>, <code>shipping = \"50\"</code> und <code>discount = \"12.5\"</code>. Berechne mithilfe von Präfix-Casts im Ausdruck <code>grandTotal</code> als <code>subtotal + shipping - discount</code> (<code>Float</code> <code>287.5</code>), während alle drei Quellvariablen <code>String</code>s bleiben.</p>",
      "hint": "Caste jede String-Variable innerhalb des Ausdrucks vor dem Addieren und Subtrahieren nach Float.",
      "checks": [
        "subtotal, shipping und discount bleiben unveränderte Strings",
        "grandTotal ist Float 287.5"
      ]
    },
    "11": {
      "title": "Dynamische Umtypisierung In-Place",
      "summary": "Migriere eine aktive Variable im laufenden Betrieb von einem durchgesetzten Typvertrag zu einem anderen.",
      "body": "<p>Was, wenn eine Variable als numerischer Code beginnt und später zu einer formatierten Bezeichnung werden soll? Ein Präfix am Zuweisungsziel selbst ändert den Vertrag der Variable direkt in-place:</p>\n      <pre><code class=\"language-kuroba\">ivar~Int slot = 1;\n[String]slot = \"ARCHIVED\"; ~~ 'slot' now enforces ~String!</code></pre>\n      <p><strong>Aufgabe:</strong> Deklariere <code>signal</code> mit einem <code>Int</code>-Vertrag, initialisiert mit <code>404</code>. Verdopple seinen numerischen Wert (<code>808</code>) und wandle <code>signal</code> dann in-place um, sodass sein Vertrag zu <code>String</code> wird und den Wert <code>\"ERR-808\"</code> enthält.</p>",
      "hint": "Verdopple zuerst signal und stelle dann dem Zuweisungsziel [String] voran, sodass signal von ~Int auf ~String wechselt.",
      "checks": [
        "signal ist jetzt String \"ERR-808\"",
        "signal erzwingt bei nachfolgenden Zuweisungen jetzt einen String-Vertrag"
      ]
    },
    "12": {
      "title": "Laufzeit-Introspektion mit is",
      "summary": "Prüfe Laufzeittypen, Nullwerte und Sperrzustände von Variablen, ohne einen Absturz auszulösen.",
      "body": "<p>Der <code>is</code>-Operator prüft den Laufzeittyp eines Werts oder den Sperrzustand einer Variable und liefert <code>TRUE</code> oder <code>FALSE</code>:</p>\n      <pre><code class=\"language-kuroba\">pasteLn(3.14 is Float);    ~~ TRUE\npasteLn(NULL is NULL);     ~~ TRUE\npasteLn(MY_CONST is lock); ~~ TRUE</code></pre>\n      <p><strong>Aufgabe:</strong> Deklariere <code>latency = 14.2</code>, <code>fallbackIp = NULL</code>, versiegelt <code>API_SECRET = \"k9-secret\"</code> und veränderlich <code>tempBuffer = 0</code>. Berechne dann einen booleschen Wert <code>auditPassed</code> mithilfe von <code>is</code>-Prüfungen, die alle vier Bedingungen gleichzeitig verifizieren: <code>latency</code> ist ein <code>Float</code>, <code>fallbackIp</code> ist <code>NULL</code>, <code>API_SECRET</code> ist gesperrt und <code>tempBuffer</code> ist entsperrt.</p>",
      "hint": "Kombiniere die vier is-Ausdrücke (is Float, is NULL, is lock, is unlock) mit &&.",
      "checks": [
        "Verwendet is Float, is NULL, is lock und is unlock",
        "API_SECRET ist gesperrt und auditPassed ist TRUE"
      ]
    },
    "13": {
      "title": "Flug-Blackbox-Validator",
      "summary": "Boss-Aufgabe: Konvertiere rohe Telemetrie, erzwinge Non-Null-Sicherheit, typisiere Statuscodes um und versiegle die Blackbox.",
      "body": "<p><strong>Boss-Szenario:</strong> Verarbeite rohe Flugzeugtelemetrie von Grund auf:</p>\n      <ul>\n        <li>Beginne mit den Roh-Strings <code>rawFlight = \"KR-77\"</code>, <code>rawAlt = \"10400\"</code>, <code>rawClimb = \"250.5\"</code>.</li>\n        <li>Erstelle einen strikten <strong>Non-Nullable</strong>-String <code>flightCode</code> aus <code>rawFlight</code>.</li>\n        <li>Berechne eine typisierte <code>Float</code>-Variable <code>targetAltitude</code>, die der numerischen Summe aus <code>rawAlt</code> und <code>rawClimb</code> entspricht (<code>10650.5</code>).</li>\n        <li>Starte <code>statusReg</code> als typisierten <code>Int</code> mit dem Wert <code>1</code>; wenn <code>targetAltitude &gt; 10000</code>, typisiere <code>statusReg</code> in-place in einen <code>String</code> mit dem Wert <code>\"CRUISE\"</code> um.</li>\n        <li>Deklariere die versiegelte Variable <code>blackboxSeal = \"EMPTY\"</code>, aktualisiere sie auf <code>\"KR-77@10650.5:CRUISE\"</code> (sodass sie versiegelt endet) und gib sie aus.</li>\n      </ul>",
      "hint": "Erzwinge ~(String) bei flightCode, caste rawAlt und rawClimb zu Float, typisiere statusReg mit [String] um und entsperre blackboxSeal vor dem Schreiben.",
      "checks": [
        "flightCode ist non-nullable und gleich \"KR-77\"",
        "targetAltitude ist Float 10650.5 und statusReg wurde zu String \"CRUISE\" umtypisiert",
        "blackboxSeal ist gleich \"KR-77@10650.5:CRUISE\" und gesperrt",
        "Gibt die versiegelte Blackbox-Zusammenfassung aus"
      ]
    },
    "14": {
      "title": "Uhrzeit-Arithmetik & Verbundoperatoren",
      "summary": "Nutze Ganzzahldivision, Modulo % und Verbundoperatoren, um Rohsekunden in Uhrzeit-Bestandteile umzuwandeln.",
      "body": "<p>Die Ganzzahldivision <code>/</code> zwischen zwei <code>Int</code>-Werten schneidet Richtung Null ab, und <code>%</code> liefert den Rest. Verbundoperatoren (<code>+=</code>, <code>-=</code>, <code>*=</code>, <code>/=</code>, <code>%=</code>) sowie <code>++</code> / <code>--</code> verändern Variablen kompakt:</p>\n      <pre><code class=\"language-kuroba\">ivar total = 130;\nivar dozens = total / 12;   ~~ 10\nivar leftover = total % 12; ~~ 10</code></pre>\n      <p><strong>Aufgabe:</strong> Initialisiere <code>totalSeconds = 3665</code>, addiere eine <code>62</code>-Sekunden-Strafe, ziehe <code>1</code> Bonussekunde ab (sodass <code>3726</code> erreicht wird) und zerlege <code>totalSeconds</code> anschließend in die Ganzzahlvariablen <code>hours</code>, <code>minutes</code> (<code>0..59</code>) und <code>seconds</code> (<code>0..59</code>).</p>",
      "hint": "1 Stunde hat 3600 Sekunden. Ermittle hours mit / 3600 und teile dann den Rest % 3600 in minutes und seconds auf.",
      "checks": [
        "totalSeconds auf 3726 aktualisiert",
        "Korrekt zerlegt: hours == 1, minutes == 2, seconds == 6"
      ]
    },
    "15": {
      "title": "Boolesche Präzedenz & Zugriffsregeln",
      "summary": "Übersetze praxisnahe Autorisierungsregeln in präzise boolesche Logik.",
      "body": "<p>Logisches NOT <code>!</code> bindet am stärksten, gefolgt von <code>&amp;&amp;</code> (UND) und schließlich <code>||</code> (ODER). Verwende immer Klammern, wenn du eine ODER-Bedingung innerhalb einer UND-Regel gruppierst:</p>\n      <pre><code class=\"language-kuroba\">~~ Wrong: a && b || c  means (a && b) || c\n~~ Right: a && (b || c)</code></pre>\n      <p><strong>Aufgabe:</strong> Implementiere <code>canDeploy(ivar testsGreen, ivar isHotfix, ivar hasApproval, ivar freezeActive)</code> mit einem <code>Bool</code>-Rückgabewert:</p>\n      <ul>\n        <li>Wenn <code>freezeActive</code> wahr ist, ist ein Deployment <strong>nur</strong> erlaubt, wenn sowohl <code>isHotfix</code> als auch <code>hasApproval</code> wahr sind.</li>\n        <li>Andernfalls erfordert ein Deployment, dass <code>testsGreen</code> wahr ist UND mindestens eines von <code>hasApproval</code> oder <code>isHotfix</code> wahr ist.</li>\n      </ul>",
      "hint": "Behandle zuerst freezeActive (gib isHotfix && hasApproval zurück), gib andernfalls testsGreen && (hasApproval || isHotfix) zurück.",
      "checks": [
        "Normales Zeitfenster: erfordert testsGreen und (hasApproval oder isHotfix)",
        "Freeze-Zeitfenster: blockiert normale Deployments, erlaubt genehmigte Hotfixes"
      ]
    },
    "16": {
      "title": "Mehrweg-Bedingungen (if / elif / else)",
      "summary": "Ordne Schwellenwertprüfungen in kaskadierenden if / elif / else-Ketten sorgfältig an.",
      "body": "<p>In einer <code>if ... elif ... else ... end</code>-Kette führt Kuroba den <strong>ersten</strong> Zweig aus, dessen Bedingung wahr ist, und überspringt alle übrigen:</p>\n      <pre><code class=\"language-kuroba\">if (ms &lt; 20) then\n    tier = \"Ultra\";\nelif (ms &lt; 60) then\n    tier = \"Good\";\nelse\n    tier = \"Lag\";\nend</code></pre>\n      <p><strong>Aufgabe:</strong> Implementiere <code>shippingFee(ivar weightKg)</code> entsprechend dieser progressiven Tariftabelle:</p>\n      <ul>\n        <li><code>weightKg &lt;= 0</code> &rarr; <code>0</code></li>\n        <li><code>0 &lt; weightKg &lt;= 2</code> &rarr; <code>5</code></li>\n        <li><code>2 &lt; weightKg &lt;= 10</code> &rarr; <code>12</code></li>\n        <li>Über <code>10</code> kg &rarr; <code>25</code></li>\n      </ul>",
      "hint": "Prüfe zuerst die kleinsten Obergrenzen (<= 0, dann <= 2, dann <= 10, dann else).",
      "checks": [
        "Behandelt Gewichte von null/negativ -> 0",
        "Gibt 5 für (0..2], 12 für (2..10] und 25 über 10 zurück"
      ]
    },
    "17": {
      "title": "Pattern Matching mit switch / case",
      "summary": "Verteile Opcodes sauber mit switch und fange unbekannte Eingaben mit dem ~-Fallback ab.",
      "body": "<p><code>switch</code> wertet einen Ausdruck einmal aus und gleicht ihn gegen <code>case</code>-Blöcke ab, wobei auf <code>case ~ then</code> zurückgegriffen wird, wenn nichts anderes passt:</p>\n      <pre><code class=\"language-kuroba\">switch grade then\n    case \"A\" then bonus = 100; break; end\n    case \"B\" then bonus = 50; break; end\n    case ~ then bonus = 0; end\nend</code></pre>\n      <p><strong>Aufgabe:</strong> Schreibe eine Funktion <code>execOpcode(ivar op, ivar a, ivar b)</code> mit einem <code>switch</code>-Block über <code>op</code>:</p>\n      <ul>\n        <li><code>\"ADD\"</code> &rarr; <code>a + b</code></li>\n        <li><code>\"SUB\"</code> &rarr; <code>a - b</code></li>\n        <li><code>\"MUL\"</code> &rarr; <code>a * b</code></li>\n        <li>Jeder andere Opcode &rarr; <code>-1</code></li>\n      </ul>",
      "hint": "Gleiche jeden Opcode-String innerhalb von switch op then ab und verwende case ~ then für unbekannte Opcodes.",
      "checks": [
        "Verwendet switch und Fallback case ~",
        "Wertet ADD, SUB, MUL und unbekannte Opcodes korrekt aus"
      ]
    },
    "18": {
      "title": "Mehrwert-switch & partielle Platzhalter",
      "summary": "Prüfe mehrere Koordinaten gleichzeitig mit switch x, y, partiellen Platzhaltern ~ und universellem case ~.",
      "body": "<p>Ein einziger <code>switch</code>-Block kann bis zu <strong>16 kommagetrennte Werte</strong> gleichzeitig prüfen. Nutze <code>~</code> an beliebiger Stelle als partiellen Platzhalter (ignorierter Wert) und ein alleinstehendes <code>case ~ then</code> als universellen Fallback:</p>\n      <pre><code class=\"language-kuroba\">switch x, y then\n    case 0, 0 then return \"origin\"; end\n    case 0, ~ then return \"y-axis\"; end\n    case ~, 0 then return \"x-axis\"; end\n    case ~ then return \"other\"; end\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Schreibe eine Funktion <code>classifyPoint(x, y)</code> mit Mehrwert-<code>switch x, y</code>, die Folgendes zurückgibt:</p>\n      <ul>\n        <li><code>\"origin\"</code>, wenn <code>x == 0</code> und <code>y == 0</code>,</li>\n        <li><code>\"y-axis\"</code>, wenn <code>x == 0</code> und <code>y</code> ein beliebiger anderer Wert ist,</li>\n        <li><code>\"x-axis\"</code>, wenn <code>y == 0</code> und <code>x</code> ein beliebiger anderer Wert ist,</li>\n        <li><code>\"field\"</code> für alle anderen Punkte über <code>case ~ then</code>.</li>\n      </ul>",
      "hint": "Verwende switch x, y then mit case 0, 0, case 0, ~, case ~, 0 und case ~ then.",
      "checks": [
        "Verwendet Mehrwert-switch mit partiellen Platzhaltern ~",
        "Klassifiziert (0,0), (0,5), (3,0) und (4,7) korrekt"
      ]
    },
    "19": {
      "title": "Iterative Konvergenz (while & do ... while)",
      "summary": "Simuliere schrittweise Prozesse, deren Iterationsanzahl im Voraus nicht bekannt ist.",
      "body": "<p>Verwende <code>while (cond) then ... end</code>, wenn eine Schleife null- oder mehrmals laufen kann, und <code>do then ... while (cond);</code>, wenn der Rumpf mindestens einmal ausgeführt werden muss:</p>\n      <pre><code class=\"language-kuroba\">ivar n = 100;\nwhile (n &gt; 1) then\n    n /= 2;\nend</code></pre>\n      <p><strong>Aufgabe:</strong> Implementiere den Collatz-Schrittzähler <code>collatzSteps(ivar n)</code>: Solange <code>n &gt; 1</code> gilt, teile gerades <code>n</code> durch <code>2</code> oder ersetze ungerades <code>n</code> durch <code>n * 3 + 1</code>. Gib zurück, wie viele Schritte bis zum Erreichen von <code>1</code> benötigt wurden (<code>1</code> braucht <code>0</code> Schritte; <code>6</code> braucht <code>8</code> Schritte).</p>",
      "hint": "Prüfe die Parität mit n % 2 == 0 innerhalb einer while (n > 1)-Schleife und erhöhe bei jeder Iteration einen Schrittzähler.",
      "checks": [
        "collatzSteps(1) == 0, collatzSteps(6) == 8, collatzSteps(27) == 111"
      ]
    },
    "20": {
      "title": "Schleifensteuerung mit for, skip & break",
      "summary": "Filtere verrauschte Sequenzen sauber mit skip; und stoppe bei Notfall-Schwellenwerten mit break;.",
      "body": "<p>Innerhalb von <code>for</code>- und <code>while</code>-Schleifen springt <code>skip;</code> sofort zur nächsten Iteration, während <code>break;</code> die Schleife vollständig verlässt:</p>\n      <pre><code class=\"language-kuroba\">for (ivar i = 0; i &lt; 10; i++) then\n    if (i == 4) then skip; end\n    if (i == 8) then break; end\nend</code></pre>\n      <p><strong>Aufgabe:</strong> Schreibe <code>scanReactor(ivar limit)</code>, das Ganzzahlen <code>tick</code> von <code>1</code> bis <code>limit</code> (inklusive) in <code>energy = 0</code> aufsummiert:</p>\n      <ul>\n        <li>Überspringe Kalibrierungs-Ticks, die durch <code>4</code> teilbar sind, per <code>skip;</code>.</li>\n        <li>Addiere bei gültigen Ticks <code>tick * 5</code> zu <code>energy</code>.</li>\n        <li>Sobald <code>energy</code> strikt größer als <code>100</code> ist, brich sofort mit <code>break;</code> ab und gib <code>energy</code> zurück.</li>\n      </ul>",
      "hint": "Prüfe zuerst die Teilbarkeit durch 4 (skip;), addiere dann tick * 5 zu energy und prüfe, ob energy > 100 für break;.",
      "checks": [
        "Verwendet for, skip; und break;",
        "scanReactor(5) == 55 und scanReactor(20) stoppt vorzeitig bei 120"
      ]
    },
    "21": {
      "title": "Dungeon-Wellen-Punktezähler",
      "summary": "Boss-Aufgabe: Kombiniere Schleifen, Pattern Matching, skip und vorzeitigen Abbruch.",
      "body": "<p><strong>Boss-Szenario:</strong> Implementiere <code>scoreDungeon(ivar waves, ivar cursedWave)</code>, das die Wellen <code>1</code> bis <code>waves</code> simuliert:</p>\n      <ul>\n        <li>Starte mit <code>hp = 100</code> und <code>gold = 0</code>.</li>\n        <li>Wenn die aktuelle Wellennummer gleich <code>cursedWave</code> ist, überspringe diese Welle vollständig!</li>\n        <li>Klassifiziere die Welle anhand von <code>w % 4</code> mithilfe von <code>switch</code>:\n          <ul>\n            <li><code>0</code> (Boss-Welle): kostet <code>35</code> HP und bringt <code>50</code> Gold.</li>\n            <li><code>2</code> (Fallen-Welle): kostet <code>20</code> HP und bringt <code>10</code> Gold.</li>\n            <li>Alle anderen Wellen: kosten <code>5</code> HP und bringen <code>15</code> Gold.</li>\n          </ul>\n        </li>\n        <li>Wenn <code>hp &lt;= 0</code> nach dem Wellenschaden gilt, verlasse die Schleife sofort, ohne das Gold dieser Welle gutzuschreiben, und gib das bisher verdiente <code>gold</code> zurück.</li>\n      </ul>",
      "hint": "Ziehe den Wellenschaden von hp ab und prüfe hp <= 0 für break, BEVOR du die Goldbelohnung dieser Welle addierst.",
      "checks": [
        "Verwendet switch / case ~ und skip",
        "Überlebt 8 Wellen, wenn Welle 4 übersprungen wird -> 130 Gold",
        "Stoppt vor der Goldgutschrift bei tödlicher Welle (12 Wellen, kein Skip -> 130 Gold)"
      ]
    },
    "22": {
      "title": "Dynamische Listen",
      "summary": "Bearbeite 0-indizierte Arrays mit .push(), .pop(), .peek() und .count().",
      "body": "<p>Listen wachsen und schrumpfen dynamisch:</p>\n      <pre><code class=\"language-kuroba\">ivar bag = [\"Torch\", \"Rope\"];\nbag.push(\"Key\");       ~~ Appends at end\nivar top = bag.peek(); ~~ Reads \"Key\" without removing\nivar out = bag.pop();  ~~ Removes and returns \"Key\"</code></pre>\n      <p><strong>Aufgabe:</strong> Schreibe <code>rotateLeft(ivar items)</code>: Wenn <code>items</code> 2 oder mehr Elemente enthält, entferne das erste Element (<code>items.pop(0)</code>), hänge es hinten an und gib <code>items</code> zurück. Erstelle anschließend <code>belt = [\"Sword\", \"Potion\", \"Bomb\", \"Map\"]</code> und rufe <code>rotateLeft(belt)</code> auf.</p>",
      "hint": "Prüfe items.count() >= 2, entnimm dann Index 0 mit items.pop(0) und hänge es mit items.push(...) hinten an.",
      "checks": [
        "Rotiert belt -> [\"Potion\", \"Bomb\", \"Map\", \"Sword\"]",
        "Behandelt leere und einelementige Listen sicher ohne Absturz"
      ]
    },
    "23": {
      "title": "LIFO-Stacks vs. FIFO-Queues",
      "summary": "Wähle zwischen ~Stack- und ~Queue-Verträgen, um die Entnahmereihenfolge bei .pop() und .peek() zu steuern.",
      "body": "<p>Eine Sammlung, die als <code>ivar~Stack</code> deklariert wird, entnimmt vom <strong>Ende</strong> (Last-In, First-Out), während <code>ivar~Queue</code> vom <strong>Anfang</strong> entnimmt (First-In, First-Out):</p>\n      <pre><code class=\"language-kuroba\">ivar~Stack s = [1, 2, 3];\ns.pop(); ~~ 3\n\nivar~Queue q = [1, 2, 3];\nq.pop(); ~~ 1</code></pre>\n      <p><strong>Aufgabe:</strong> Erstelle eine Drucker-Warteschlange &amp; Undo-Historie:</p>\n      <ul>\n        <li>Deklariere einen FIFO-<code>spooler</code> mit <code>[\"Spec.pdf\", \"Diagram.png\", \"Invoice.txt\"]</code> und einen leeren LIFO-<code>undoStack</code>.</li>\n        <li>Entnimm den ersten Auftrag aus <code>spooler</code> in <code>firstPrinted</code> und lege ihn auf <code>undoStack</code>.</li>\n        <li>Entnimm den zweiten Auftrag aus <code>spooler</code> und lege ihn auf <code>undoStack</code>.</li>\n        <li>Mache den zuletzt abgeschlossenen Auftrag rückgängig, indem du ihn von <code>undoStack</code> in <code>lastUndone</code> entnimmst.</li>\n      </ul>",
      "hint": "Verwende ~Queue für spooler (FIFO) und ~Stack für undoStack (LIFO).",
      "checks": [
        "firstPrinted == \"Spec.pdf\" und spooler.peek() == \"Invoice.txt\"",
        "lastUndone == \"Diagram.png\" und undoStack enthält noch \"Spec.pdf\""
      ]
    },
    "24": {
      "title": "Assoziative Tabellen & Dynamische Schlüssel",
      "summary": "Zähle Häufigkeiten und baue Nachschlagetabellen mit Table-Literalen und eckiger [key]-Indizierung.",
      "body": "<p>Tabellen speichern Schlüssel-Wert-Paare. Verwende <code>tbl.field</code>, wenn der Schlüssel ein bekannter Bezeichner ist, und <code>tbl[keyExpr]</code>, wenn der Schlüssel aus einer Variable stammt! Das Lesen eines fehlenden Schlüssels liefert <code>NULL</code>:</p>\n      <pre><code class=\"language-kuroba\">ivar counts = {};\nivar word = \"oak\";\nif (counts[word] is NULL) then\n    counts[word] = 1;\nelse\n    counts[word] += 1;\nend</code></pre>\n      <p><strong>Aufgabe:</strong> Schreibe <code>tallyVotes(ivar ballots)</code>, das eine Häufigkeits-<code>Table</code> zurückgibt, die jeden Kandidatennamen auf seine Stimmenanzahl abbildet. Speichere danach <code>tallyVotes([\"Aoi\", \"Kenji\", \"Aoi\", \"Ren\", \"Aoi\", \"Kenji\"])</code> in <code>tally</code>.</p>",
      "hint": "Iteriere über ballots; wenn res[name] is NULL gilt, initialisiere es mit 1, andernfalls erhöhe res[name] += 1.",
      "checks": [
        "Gibt eine genaue Häufigkeits-Table über alle Kandidaten zurück",
        "Funktioniert mit beliebigen Eingabelisten"
      ]
    },
    "25": {
      "title": "Einheitliche Iteration (for ... in)",
      "summary": "Durchlaufe indizierte Listen und Schlüssel-Wert-Tabellen sauber mit 1-Variablen- und 2-Variablen-for-in-Schleifen.",
      "body": "<p><code>for (... in ...)</code> funktioniert einheitlich für Listen und Tabellen:</p>\n      <pre><code class=\"language-kuroba\">for (ivar idx, val in myList) then ... end\nfor (ivar key, val in myTable) then ... end</code></pre>\n      <p><strong>Aufgabe:</strong> Deklariere <code>stock = { potion: 4, elixir: 0, arrow: 20, brokenShard: 3, map: 0 }</code> und <code>unitPrices = { potion: 25, elixir: 100, arrow: 2, map: 15 }</code>. Iteriere über <code>stock</code> mithilfe einer Schlüssel-Wert-<code>for ... in</code>-Schleife, um Folgendes zu berechnen:</p>\n      <ul>\n        <li><code>inventoryValue</code>: Gesamtwert in Gold (<code>qty * price</code>, wobei fehlende Preiseinträge als <code>0</code> behandelt werden).</li>\n        <li><code>outOfStockCount</code>: wie viele Einträge in <code>stock</code> die Menge <code>0</code> haben.</li>\n      </ul>",
      "hint": "Iteriere mit for (ivar item, qty in stock) then: zähle qty == 0 und prüfe !(unitPrices[item] is NULL), bevor du qty * unitPrices[item] multiplizierst.",
      "checks": [
        "Verwendet eine Schlüssel-Wert-for (... in ...)-Schleife",
        "inventoryValue == 140 und outOfStockCount == 2"
      ]
    },
    "26": {
      "title": "Verschachtelte Strukturen & In-Place-Umkehrung",
      "summary": "Kehre eine Liste in-place mit <-> um und aktualisiere tief verschachtelte Matrix-/Tabellenzellen.",
      "body": "<p>Verkettete Indizierungen wie <code>grid[r][c]</code> oder <code>squad[i].stats.atk</code> können direkt gelesen und geändert werden. Wenn du indizierte Plätze mit <code>&lt;-&gt;</code> tauscht, verwende einfache Indexvariablen wie <code>arr[left] &lt;-&gt; arr[right];</code>:</p>\n      <pre><code class=\"language-kuroba\">ivar i = 0;\nivar j = 2;\nrow[i] &lt;-&gt; row[j];</code></pre>\n      <p><strong>Aufgabe:</strong></p>\n      <ul>\n        <li>Erstelle eine 3x3-Matrix <code>board = [[1, 0, 1], [0, 0, 0], [1, 0, 1]]</code> und ändere ihre mittlere Zelle auf <code>9</code>.</li>\n        <li>Schreibe <code>reverseInPlace(ivar list)</code>, das jede <code>List</code> in-place mithilfe von <code>&lt;-&gt;</code> umkehrt (und dieselbe Listeninstanz zurückgibt).</li>\n      </ul>",
      "hint": "Verwende zwei Zeiger left = 0 und right = list.count() - 1; solange left < right gilt, tausche list[left] <-> list[right] und bewege beide Zeiger weiter.",
      "checks": [
        "Verwendet <->, um Listenelemente in-place zu tauschen",
        "Die mittlere Zelle von board ist 9",
        "reverseInPlace mutiert dieselbe List-Instanz korrekt"
      ]
    },
    "27": {
      "title": "Matchmaking-Warteschlange & Team-Rangliste",
      "summary": "Boss-Herausforderung: Ziehe Spieler aus einer FIFO-Warteschlange, berechne Team-Wertungen und sortiere die Teams absteigend.",
      "body": "<p><strong>Boss-Szenario:</strong> Sechs Spieler warten in einer FIFO-Matchmaking-Warteschlange <code>lobby</code>: <code>Kenji (1200)</code>, <code>Aoi (1350)</code>, <code>Ren (1600)</code>, <code>Sora (1500)</code>, <code>Mika (1100)</code>, <code>Taro (1750)</code> (jeder Eintrag als <code>{ name, mmr }</code>):</p>\n      <ol>\n        <li>Leere <code>lobby</code> jeweils zwei Spieler auf einmal in <code>teams</code> und füge <code>{ label: ~\"{p1.name}&amp;{p2.name}\", rating: p1.mmr + p2.mmr }</code> hinzu.</li>\n        <li>Sortiere <code>teams</code> in <strong>absteigender</strong> Reihenfolge nach <code>rating</code> direkt im Speicher (in-place) mit <code>&lt;-&gt;</code> (denke daran, Indexvariablen wie <code>ivar next = j + 1;</code> vor der Indizierung in <code>&lt;-&gt;</code> zu speichern).</li>\n        <li>Gib das <code>label</code> des erstplatzierten Duos aus.</li>\n      </ol>",
      "hint": "Solange lobby.count() >= 2 gilt, entnimm zwei Spieler und füge ihre Duo-Tabelle in teams ein. Sortiere teams anschließend absteigend mit verschachtelten Schleifen und teams[j] <-> teams[next].",
      "checks": [
        "lobby wurde vollständig geleert und 3 Teams wurden gebildet",
        "teams sind absteigend sortiert: Ren&Sora (3100), Mika&Taro (2850), Kenji&Aoi (2550)",
        "Gibt das erstplatzierte Duo \"Ren&Sora\" aus"
      ]
    },
    "28": {
      "title": "Fehlerbehandlung mit try / catch",
      "summary": "Halte Batch-Pipelines am Laufen, wenn einzelne Datensätze Laufzeitfehler auslösen.",
      "body": "<p>Laufzeitfehler in Kuroba lassen sich mit <code>try ... catch (ivar err) then ... end</code> abfangen, wobei <code>err</code> eine <code>Table</code> mit <code>eName</code> (Fehlerklasse) und <code>eContext</code> (Diagnosemeldung) ist:</p>\n      <pre><code class=\"language-kuroba\">try\n    ivar v = myList[999];\ncatch (ivar err) then\n    pasteLn(~\"Caught {err.eName}\"); ~~ Caught IndexError\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Deklariere eine leere Liste <code>faultLog</code> und schreibe <code>batchAverage(ivar batches)</code>, wobei jedes Element die Form <code>{ sum, count }</code> hat. Summiere <code>b.sum / b.count</code> über alle gültigen Batches; sobald ein Batch durch Null teilt, fange den Fehler ab, füge <code>err.eName</code> an <code>faultLog</code> an und mache weiter! Führe die Funktion mit <code>[{ sum: 100, count: 4 }, { sum: 50, count: 0 }, { sum: 90, count: 3 }, { sum: 10, count: 0 }]</code> aus und speichere das Ergebnis in <code>totalAvg</code>.</p>",
      "hint": "Platziere try / catch INNERHALB der Schleife über batches, damit ein fehlerhaftes Element die restlichen Einträge nicht abbricht.",
      "checks": [
        "totalAvg summiert gültige Batches (25 + 30 = 55)",
        "faultLog hat beide \"MathError\"-Fehler protokolliert"
      ]
    },
    "29": {
      "title": "Garantierte Bereinigung mit finally",
      "summary": "Stelle sicher, dass Mutexe und Zähler selbst bei einem Absturz zuverlässig zurückgesetzt werden.",
      "body": "<p>Ein <code>finally</code>-Block wird immer ausgeführt – unabhängig davon, ob der <code>try</code>-Block regulär endet oder eine Ausnahme auslöst:</p>\n      <pre><code class=\"language-kuroba\">try\n    riskyCall();\ncatch (ivar e) then\n    handle(e);\nfinally\n    cleanup(); ~~ Always runs\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Deklariere die globalen Variablen <code>mutexHeld = FALSE</code> und <code>completedRuns = 0</code> und schreibe <code>withLock(ivar divisor)</code> mit <code>try / catch / finally</code>:</p>\n      <ul>\n        <li>Setze beim Eintritt <code>mutexHeld = TRUE</code> und berechne <code>120 / divisor</code> (gib <code>0</code> zurück, wenn ein Fehler abgefangen wird).</li>\n        <li>Setze in <code>finally</code> immer <code>mutexHeld = FALSE</code> zurück und erhöhe <code>completedRuns++</code>.</li>\n        <li>Rufe am Ende deines Skripts <code>withLock(4)</code> und <code>withLock(0)</code> auf.</li>\n      </ul>",
      "hint": "Speichere das Ergebnis in einer lokalen Variablen innerhalb von try/catch, setze mutexHeld zurück und erhöhe completedRuns in finally, und gib das Ergebnis nach end zurück.",
      "checks": [
        "Verwendet try, catch und finally",
        "withLock(4) == 30, withLock(0) == 0, und mutexHeld wird immer freigegeben"
      ]
    },
    "30": {
      "title": "Domänenvalidierung mit throw",
      "summary": "Weise ungültige Eingaben mit aussagekräftigen throw-Meldungen ab, bevor der Zustand beschädigt wird.",
      "body": "<p><code>throw &lt;expr&gt;;</code> löst eine benutzerdefinierte Ausnahme aus, deren Meldung in <code>err.eContext</code> landet:</p>\n      <pre><code class=\"language-kuroba\">if (port &lt; 1 || port &gt; 65535) then\n    throw \"Port out of range\";\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Implementiere <code>registerUser(ivar username, ivar age)</code>:</p>\n      <ul>\n        <li>Wenn <code>username</code> gleich <code>NULL</code> oder <code>\"\"</code> ist, wirf <code>\"Missing username\"</code>.</li>\n        <li>Wenn <code>age &lt; 13</code> gilt, wirf <code>\"Underage\"</code>.</li>\n        <li>Gib andernfalls <code>{ user: username, age: age, verified: TRUE }</code> zurück.</li>\n      </ul>",
      "hint": "Prüfe zuerst (username is NULL) || username == \"\" und anschließend age < 13.",
      "checks": [
        "Gültige Eingaben liefern { user, age, verified: TRUE } zurück",
        "Wirft die exakten Meldungen bei NULL/leerem Benutzernamen und age < 13"
      ]
    },
    "31": {
      "title": "Atomarer Treuhand-Tresor",
      "summary": "Boss-Herausforderung: Schütze ein versiegeltes Treuhandguthaben mit Rollback-Sicherheit und Audit-Protokoll.",
      "body": "<p><strong>Boss-Szenario:</strong> Deklariere die versiegelte Variable <code>escrowVault = 1000</code> sowie eine leere Liste <code>txHistory</code> und implementiere anschließend <code>settleEscrow(ivar amount, ivar feeDivisor)</code>:</p>\n      <ul>\n        <li>Innerhalb von <code>try</code>: Falls <code>amount &lt;= 0</code>, wirf <code>\"Invalid escrow\"</code>; berechne die ganzzahlige Gebühr <code>fee = amount / feeDivisor</code>; falls <code>amount + fee &gt; escrowVault</code>, wirf <code>\"Escrow depleted\"</code>.</li>\n        <li>Bei gültiger Transaktion entsperre <code>escrowVault</code>, ziehe <code>amount + fee</code> ab und füge <code>\"OK\"</code> zu <code>txHistory</code> hinzu; bei jedem Fehler im <code>catch</code>-Block füge <code>err.eName</code> zu <code>txHistory</code> hinzu, ohne <code>escrowVault</code> zu verändern.</li>\n        <li>Stelle in <code>finally</code> immer sicher, dass <code>escrowVault</code> gesperrt ist.</li>\n        <li>Führe vier Aufrufe aus: <code>(200, 10)</code>, <code>(100, 0)</code>, <code>(900, 10)</code> und <code>(-5, 2)</code>.</li>\n      </ul>",
      "hint": "Berechne fee und prüfe die Deckung, BEVOR du escrowVault entsperrst, und rufe escrowVault.lock; in finally auf.",
      "checks": [
        "escrowVault hat den Wert 780 und bleibt versiegelt",
        "txHistory hat [\"OK\", \"MathError\", \"Exception\", \"Exception\"] protokolliert"
      ]
    },
    "32": {
      "title": "Typisierte Signaturen & Standardargumente",
      "summary": "Entwirf flexible Funktionen mit typkonvertierten Parametern und sinnvollen Standardwerten.",
      "body": "<p>Benannte Funktionen verwenden <code>function name(...) then ... end</code>. Parameter unterstützen Typverträge (<code>ivar~Int</code>) und optionale literale Standardwerte:</p>\n      <pre><code class=\"language-kuroba\">function padScore(ivar~String label, ivar~Int pts = 100) then\n    return ~\"{label}:{pts}\";\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Schreibe <code>craftPotion(herb, potency, multiplier)</code>:</p>\n      <ul>\n        <li><code>herb</code> muss ein <strong>nicht-nullbarer</strong> <code>String</code> sein.</li>\n        <li><code>potency</code> und <code>multiplier</code> konvertieren Eingaben in <code>Int</code> und haben die Standardwerte <code>25</code> und <code>1</code>.</li>\n        <li>Gib <code>~\"{herb}+{potency * multiplier}\"</code> zurück.</li>\n      </ul>",
      "hint": "Verwende das nicht-nullbare ~(String) für den ersten Parameter sowie ~Int mit =-Standardwerten für den zweiten und dritten.",
      "checks": [
        "Unterstützt 1, 2 oder 3 Argumente und konvertiert numerische Zeichenketten",
        "Weist NULL für den nicht-nullbaren Parameter herb ab"
      ]
    },
    "33": {
      "title": "Tilde-Lambdas & lexikalische Closures",
      "summary": "Erstelle zustandsbehaftete Funktionsfabriken mit anonymen function ~(...)-Closures.",
      "body": "<p>Anonyme Lambdas verwenden <code>function ~(...) then ... end</code> und erfassen umgebende lokale Variablen in einer privaten Closure-Umgebung:</p>\n      <pre><code class=\"language-kuroba\">function makeScaler(ivar k) then\n    return function ~(ivar x) then return x * k; end;\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Schreibe <code>makeRateLimiter(ivar maxCalls)</code>, die ein 0-Argument-Lambda zurückgibt, das bei den ersten <code>maxCalls</code> Aufrufen <code>TRUE</code> und danach <code>FALSE</code> liefert – mit isoliertem Zustand pro Limiter.</p>",
      "hint": "Halte einen lokalen Zähler für die verbleibenden Aufrufe in makeRateLimiter; dekrementiere ihn im zurückgegebenen Lambda, solange er > 0 ist.",
      "checks": [
        "Verwendet die Tilde-Lambda-Syntax",
        "Erzwingt unabhängige Aufrufkontingente pro Closure-Instanz"
      ]
    },
    "34": {
      "title": "Erstklassige Funktionskonvertierung",
      "summary": "Normalisiere gemischte statische Werte und dynamische Callbacks zu einheitlichen aufrufbaren 0-Argument-Providern.",
      "body": "<p>Wird ein Wert an <code>ivar~Function</code> zugewiesen (oder mit <code>[Function]expr</code> gecastet), bleiben bestehende Funktionen unverändert, während jeder Nicht-Funktionswert automatisch in eine <strong>0-Argument-Getter-Funktion</strong> verpackt wird, die diesen Wert zurückgibt!</p>\n      <pre><code class=\"language-kuroba\">ivar~Function src = 500; ~~ Becomes function ~() -> 500\npasteLn(src());          ~~ 500</code></pre>\n      <p><strong>Herausforderung:</strong> Schreibe <code>readConfig(source, fallback)</code>, wobei beide Parameter <em>entweder</em> eine 0-Argument-Funktion ODER einen Rohwert akzeptieren (mit <code>\"DEFAULT\"</code> als Standardwert für <code>fallback</code>). Rufe <code>source()</code> auf; falls das Ergebnis <code>NULL</code> ist, gib stattdessen <code>fallback()</code> zurück.</p>",
      "hint": "Annotiere beide Parameter mit ~Function, sodass im Funktionsrumpf sowohl source() als auch fallback() garantiert aufrufbar sind.",
      "checks": [
        "Funktioniert nahtlos mit Roh-Literalen, Lambdas und NULL-Fallbacks"
      ]
    },
    "35": {
      "title": "Null-Funktions-Semantik",
      "summary": "Erkenne No-Op-Callbacks sauber anhand von Kurobas einheitlichen Null-Funktions-Regeln.",
      "body": "<p>Jede <strong>0-Argument-Funktion</strong>, die keinen Wert zurückgibt (leerer Rumpf, <code>return;</code>, <code>return NULL;</code> oder <code>ivar~Function cb = NULL;</code>), ergibt sowohl bei <code>cb is NULL</code> als auch bei <code>cb == NULL</code> den Wert <code>TRUE</code> und erfüllt gleichzeitig <code>cb is Function</code>!</p>\n      <pre><code class=\"language-kuroba\">function emptyHook() then end\npasteLn(emptyHook is Function); ~~ TRUE\npasteLn(emptyHook is NULL);     ~~ TRUE</code></pre>\n      <p><strong>Herausforderung:</strong> Schreibe <code>countActiveHooks(ivar hooks)</code>, die eine <code>List</code> mit gemischten Werten entgegennimmt und zurückgibt, wie viele Einträge <strong>aufrufbare Funktionen sind, die KEINE Null-Funktionen sind</strong>.</p>",
      "hint": "Prüfe für jedes Element h in hooks sowohl (h is Function) als auch !(h is NULL).",
      "checks": [
        "Unterscheidet aktive Callbacks von NULL, No-Op-0-Argument-Funktionen und Nicht-Funktionen"
      ]
    },
    "36": {
      "title": "Lambdas mit iconst & isealed schützen",
      "summary": "Schütze kritische Funktionsreferenzen vor unbefugtem Überschreiben.",
      "body": "<p>Benannte Funktionen sind immer veränderlich (<code>function f()</code>). Wenn ein API-Callback manipulationssicher sein oder eine explizite Autorisierung für Änderungen erfordern soll, binde ein Tilde-Lambda an <code>iconst</code> oder <code>isealed</code>:</p>\n      <pre><code class=\"language-kuroba\">iconst~Function verifySig = function ~(ivar s) then return s != \"\"; end;\nisealed~Function router = function ~() then return \"v1\"; end;</code></pre>\n      <p><strong>Herausforderung:</strong> Deklariere zwei Lambda-Bindungen:</p>\n      <ul>\n        <li><code>coreChecksum</code>: ein <strong>unveränderliches</strong> Lambda, das <code>(a, b)</code> entgegennimmt und <code>a * 31 + b</code> zurückgibt.</li>\n        <li><code>pricingRule</code>: ein <strong>versiegeltes</strong> Lambda, das zunächst <code>p</code> unverändert zurückgibt, dann autorisiert und einmalig rotiert wird, sodass <code>pricingRule(p)</code> den Wert <code>p - 10</code> liefert (und am Ende wieder versiegelt ist!).</li>\n      </ul>",
      "hint": "Verwende iconst~Function für coreChecksum und isealed~Function für pricingRule; entsperre pricingRule, bevor du es ersetzt.",
      "checks": [
        "coreChecksum ist dauerhaft gesperrt und berechnet a * 31 + b",
        "pricingRule(50) == 40 und ist wieder versiegelt"
      ]
    },
    "37": {
      "title": "Laufzeit-Abfangen (hook & orig)",
      "summary": "Umhülle eine bestehende Funktion nicht-invasiv, um Eingaben zu begrenzen und Ergebnisse über orig(...) zu prüfen.",
      "body": "<p><code>hook target(...) then ... end</code> fängt Aufrufe einer bestehenden Funktion ab, ohne deren Quellcode anzutasten. Innerhalb des Hook-Rumpfes ruft <code>orig(...)</code> die vorherige Implementierung auf:</p>\n      <pre><code class=\"language-kuroba\">hook sendPacket(ivar payload) then\n    if (payload == \"\") then return FALSE; end\n    return orig(payload);\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Definiere zunächst eine einfache Funktion <code>computeBonus(ivar level)</code>, die <code>level * 10</code> zurückgibt. Hänge dann einen <code>hook</code> an <code>computeBonus</code>, der <code>level</code> auf <code>[0, 10]</code> begrenzt, bevor er an <code>orig(level)</code> delegiert, und pauschal <code>+5</code> auf das Ergebnis addiert!</p>",
      "hint": "Passe level innerhalb von hook computeBonus(ivar level) an und gib dann orig(level) + 5; zurück.",
      "checks": [
        "Definiert computeBonus mit level * 10 und umhüllt es mit hook + orig(...)",
        "Begrenzt Eingaben und addiert +5: (-3 -> 5, 4 -> 45, 99 -> 105)"
      ]
    },
    "38": {
      "title": "Kooperative Nebenläufigkeit (async, await, yield)",
      "summary": "Starte nebenläufige Fibers mit async function, verschachtle die Ausführung mit yield und warte per await.",
      "body": "<p>Das Voranstellen von <code>async</code> bewirkt, dass der Funktionsaufruf eine <code>Task</code> zurückgibt, die in Kurobas kooperativer Event-Loop geplant wird:</p>\n      <ul>\n        <li><code>yield;</code> pausiert die aktuelle Fiber und gibt die Kontrolle an die nächste bereite Task ab.</li>\n        <li><code>await task</code> wartet auf den Abschluss einer <code>Task</code> und liefert ihren Wert — oder wirft ihren Fehler direkt in <code>try / catch</code>.</li>\n      </ul>\n      <pre><code class=\"language-kuroba\">async function compute(ivar n) then\n    yield;\n    return n * 2;\nend\nivar t = compute(21); ~~ t is Task\nivar res = await t;   ~~ 42</code></pre>\n      <p><strong>Herausforderung:</strong></p>\n      <ol>\n        <li>Deklariere eine globale Liste <code>ivar~List trace = [];</code>.</li>\n        <li>Schreibe eine <code>async function pulse(ivar tag)</code>, die <code>~\"{tag}1\"</code> in <code>trace</code> einfügt, <code>yield;</code> aufruft, <code>~\"{tag}2\"</code> in <code>trace</code> einfügt und <code>tag</code> zurückgibt.</li>\n        <li>Schreibe eine <code>async function runPair()</code>, die <code>pulse(\"A\")</code> und <code>pulse(\"B\")</code> gleichzeitig startet, beide mit <code>await</code> abwartet und <code>~\"{rA}+{rB}\"</code> zurückgibt.</li>\n      </ol>",
      "hint": "Starte beide Tasks vor dem await: ivar tA = pulse(\"A\"); ivar tB = pulse(\"B\"); und dann ivar rA = await tA; ivar rB = await tB;.",
      "checks": [
        "Verwendet async function, yield und await",
        "Verschachtelt A und B kooperativ in trace und gibt \"A+B\" zurück"
      ]
    },
    "39": {
      "title": "Authentifiziertes Webhook-Gateway",
      "summary": "Boss-Herausforderung: Kombiniere ~Function-Konvertierung, versiegelte Lambdas und Laufzeit-Hooks.",
      "body": "<p><strong>Boss-Szenario:</strong> Baue eine API-Gateway-Pipeline:</p>\n      <ol>\n        <li>Deklariere <code>deniedCount = 0</code> sowie eine konvertierte <code>Function</code>-Variable <code>secretProvider</code>, initialisiert mit <code>\"KEY-9\"</code>.</li>\n        <li>Deklariere ein versiegeltes Lambda <code>handleRequest(token, amount)</code>, das <code>amount * 2</code> zurückgibt, wenn <code>token == secretProvider()</code> gilt, und sonst <code>-1</code>.</li>\n        <li>Entsperre <code>handleRequest</code> und hänge einen <code>hook</code> an, der an <code>orig(token, amount)</code> delegiert, <code>deniedCount</code> immer dann erhöht, wenn das Ergebnis <code>-1</code> ist, und das Ergebnis zurückgibt (wobei <code>handleRequest</code> danach wieder versiegelt ist!).</li>\n      </ol>",
      "hint": "Verwende ivar~Function für secretProvider, isealed~Function für handleRequest und entsperre handleRequest unmittelbar vor dem Einhängen des Hooks.",
      "checks": [
        "secretProvider ist eine 0-Argument-Funktion, die \"KEY-9\" zurückgibt",
        "handleRequest ist nach dem Einhängen des Hooks wieder versiegelt",
        "Verarbeitet gültige Tokens und erhöht deniedCount bei ungültigen Tokens"
      ]
    },
    "40": {
      "title": "Klassen & Konstruktoren im C#-Stil",
      "summary": "Modelliere zustandsbehaftete Objekte mit typisierten Feldern, this-Referenzen und Instanziierung ohne new.",
      "body": "<p>Ein Klassenkonstruktor trägt exakt denselben Namen wie seine Klasse und wird direkt ohne <code>new</code> aufgerufen:</p>\n      <pre><code class=\"language-kuroba\">class Timer then\n    public ivar~Int remaining = 0;\n    function Timer(ivar~Int sec) then\n        this.remaining = sec;\n    end\nend\nivar t = Timer(60);</code></pre>\n      <p><strong>Herausforderung:</strong> Implementiere <code>class Wallet</code>:</p>\n      <ul>\n        <li>Typisierte öffentliche Felder <code>owner</code> (<code>String</code>) und <code>credits</code> (<code>Int</code>), initialisiert durch den Konstruktor <code>Wallet(owner, credits)</code>.</li>\n        <li>Methode <code>transferTo(otherWallet, amount)</code>: Wenn <code>amount &gt; 0 &amp;&amp; this.credits &gt;= amount</code> gilt, übertrage <code>amount</code> auf <code>otherWallet.credits</code> und gib <code>TRUE</code> zurück; lasse die Kontostände andernfalls unverändert und gib <code>FALSE</code> zurück.</li>\n      </ul>",
      "hint": "Ändere innerhalb von transferTo im gültigen Fall sowohl this.credits -= amount als auch otherWallet.credits += amount.",
      "checks": [
        "Überträgt gültige Beträge und lehnt Überziehungen oder nicht-positive Beträge ab"
      ]
    },
    "41": {
      "title": "Sichtbarkeit & Vererbungsgrenzen",
      "summary": "Wähle zwischen public, protected, private, isolated und exclusive, um exakte Zugriffsverträge durchzusetzen.",
      "body": "<p>Jeder Sichtbarkeitsmodifizierer steuert, <strong>wer lesen/schreiben darf</strong> UND <strong>ob Unterklassen das Feld erben</strong>:</p>\n      <ul>\n        <li><code>public</code>: Extern + Unterklassen.</li>\n        <li><code>protected</code>: Extern verborgen, vererbt &amp; in Unterklassen lesbar.</li>\n        <li><code>private</code>: Nur innerhalb der deklarierenden Klasse selbst lesbar.</li>\n        <li><code>isolated</code>: Privat UND in Kindinstanzen nicht vorhanden.</li>\n        <li><code>exclusive</code>: Öffentlich auf Instanzen der deklarierenden Klasse, aber in Kindinstanzen nicht vorhanden.</li>\n      </ul>\n      <p><strong>Herausforderung:</strong> Erstelle <code>class Account</code> und die Unterklasse <code>class VipAccount from Account</code>:</p>\n      <ul>\n        <li><code>Account</code> besitzt <code>id = \"ACC-1\"</code> (extern zugänglich), <code>tierMultiplier = 3</code> (extern verborgen, für Unterklassen lesbar), <code>_masterSalt = \"s3cr3t\"</code> (strikt privat für <code>Account</code>) sowie die Methode <code>checkSalt(s)</code>, die <code>s == this._masterSalt</code> zurückgibt.</li>\n        <li><code>VipAccount</code> ergänzt die Methode <code>calcBonus(pts)</code>, die <code>pts * this.tierMultiplier</code> zurückgibt.</li>\n      </ul>",
      "hint": "Verwende public für id, protected für tierMultiplier und private für _masterSalt.",
      "checks": [
        "id ist public und VipAccount.calcBonus(10) == 30 über das protected-Feld tierMultiplier",
        "Externer Zugriff auf tierMultiplier und _masterSalt wird abgewiesen"
      ]
    },
    "42": {
      "title": "Geteilter Klassenzustand & Fabriken",
      "summary": "Verwalte globale Instanzregister und statische Hilfsmethoden mit shared direkt auf der Klasse.",
      "body": "<p><code>shared</code>-Member liegen direkt auf dem Klassenobjekt (<code>ClassName.member</code>) statt in einzelnen Instanztabellen:</p>\n      <pre><code class=\"language-kuroba\">class Ticket then\n    shared ivar nextNum = 100;\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Implementiere <code>class ConnectionPool</code>:</p>\n      <ul>\n        <li><code>shared ivar~Int activeCount = 0;</code> und <code>shared iconst~Int MAX_POOL = 2;</code>.</li>\n        <li>Konstruktor <code>ConnectionPool()</code>: Falls <code>activeCount &gt;= MAX_POOL</code>, wirf <code>\"Pool exhausted\"</code>; erhöhe andernfalls <code>activeCount</code> und setze <code>this.open = TRUE</code>.</li>\n        <li>Methode <code>close()</code>: Wenn <code>this.open</code> wahr ist, setze <code>this.open = FALSE</code> und dekrementiere <code>activeCount</code> (doppeltes Schließen muss ein sicherer No-Op sein!).</li>\n      </ul>",
      "hint": "Schütze close() mit if (this.open) then ... end, damit ein doppelter Aufruf von close() activeCount nicht zweimal verringert.",
      "checks": [
        "Erlaubt 2 aktive Verbindungen und wirft \"Pool exhausted\" bei einer 3."
      ]
    },
    "43": {
      "title": "Berechnete & validierte Eigenschaften (get / set)",
      "summary": "Biete eine saubere Eigenschaftssyntax mit privaten Invarianten und abgeleiteten Berechnungen.",
      "body": "<p><code>get name then ... end</code> und <code>set name(ivar v) then ... end</code> erlauben Aufrufern das Lesen/Schreiben von <code>obj.name</code>, während im Hintergrund eigene Logik ausgeführt wird:</p>\n      <pre><code class=\"language-kuroba\">class Circle then\n    public ivar r = 5;\n    get diameter then return this.r * 2; end\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Implementiere <code>class HealthBar(maxHp)</code> mit privatem <code>_hp</code> und öffentlichem <code>maxHp</code> (beide auf <code>maxHp</code> initialisiert):</p>\n      <ul>\n        <li><code>get hp</code> gibt <code>this._hp</code> zurück; <code>set hp(v)</code> begrenzt <code>v</code> auf den Bereich <code>[0, this.maxHp]</code>.</li>\n        <li>Der schreibgeschützte berechnete Getter <code>isDead</code> liefert <code>TRUE</code>, wenn <code>this._hp == 0</code> gilt, sonst <code>FALSE</code>.</li>\n      </ul>",
      "hint": "Begrenze v in set hp(ivar~Int v) auf 0 bis this.maxHp und ergänze get isDead then return this._hp == 0; end.",
      "checks": [
        "Begrenzt hp auf [0, maxHp] und aktualisiert den berechneten Getter isDead"
      ]
    },
    "44": {
      "title": "Vererbung & polymorpher Dispatch",
      "summary": "Verkette Oberklassen-Konstruktoren mit base(...) und überschreibe Methoden sauber in Unterklassen.",
      "body": "<p>Unterklassen deklarieren <code>class Sub from Super then</code>, initialisieren geerbten Zustand über <code>base(...)</code> und überschreiben Methoden, während <code>instance is Super</code> weiterhin zutrifft.</p>\n      <p><strong>Herausforderung:</strong> Definiere die Basisklasse <code>Employee(name, basePay)</code>, deren Methode <code>monthlyPay()</code> den Wert <code>this.basePay</code> zurückgibt, sowie die Unterklasse <code>Engineer from Employee</code>:</p>\n      <ul>\n        <li>Konstruktor <code>Engineer(name, basePay, commits)</code>, der <code>base(name, basePay)</code> verkettet und <code>this.commits = commits</code> speichert.</li>\n        <li>Überschreibe <code>monthlyPay()</code>, sodass <code>this.basePay + this.commits * 50</code> zurückgegeben wird.</li>\n      </ul>",
      "hint": "Rufe base(name, basePay); innerhalb von function Engineer(...) auf und überschreibe function monthlyPay().",
      "checks": [
        "Eine Engineer-Instanz erfüllt sowohl is Engineer als auch is Employee"
      ]
    },
    "45": {
      "title": "Schnittstellen & Zustands-Enums",
      "summary": "Kombiniere 0-indizierte Enum-Zustandsmaschinen mit polymorphen Schnittstellenverträgen.",
      "body": "<p><code>enum</code> erzeugt eine unveränderliche, 0-indizierte Menge benannter Zustände, und <code>interface</code> + <code>as</code> versieht Klassen mit überprüfbaren Verhaltensverträgen:</p>\n      <pre><code class=\"language-kuroba\">enum Phase then WARMUP, LIVE, ENDED end ~~ 0, 1, 2\ninterface IPlugin then function run(); end\nclass Logger as IPlugin then ... end</code></pre>\n      <p><strong>Herausforderung:</strong></p>\n      <ul>\n        <li>Deklariere <code>enum OrderState then PENDING, PAID, SHIPPED end</code>.</li>\n        <li>Deklariere <code>interface IBillable then function totalCents(); end</code>.</li>\n        <li>Implementiere <code>class Order as IBillable</code> mit Startzustand <code>OrderState.PENDING</code>, Konstruktor <code>Order(cents)</code>, <code>totalCents()</code> zur Rückgabe des Betrags und <code>advance()</code> für den Übergang <code>PENDING &rarr; PAID &rarr; SHIPPED</code> (bei <code>SHIPPED</code> gekappt).</li>\n      </ul>",
      "hint": "Da Enum-Werte 0, 1, 2 sind, kann advance() einfach this.state erhöhen, solange this.state < OrderState.SHIPPED gilt.",
      "checks": [
        "OrderState-Mitglieder sind 0, 1, 2 und erfüllen is OrderState",
        "Order erfüllt is IBillable und wechselt PENDING -> PAID -> SHIPPED -> SHIPPED"
      ]
    },
    "46": {
      "title": "toString() & Operatorüberladung",
      "summary": "Verleihe eigenen Wertobjekten native Semantik für Arithmetik, Vergleiche und Zeichenkettenformatierung.",
      "body": "<p>Klassen können <code>operator +</code>, <code>-</code>, <code>*</code>, <code>/</code>, <code>%</code>, <code>==</code>, <code>&lt;</code>, <code>&gt;</code>, den unären <code>operator -()</code> sowie <code>function toString()</code> überladen:</p>\n      <pre><code class=\"language-kuroba\">class Meter then\n    public ivar~Int m = 0;\n    function Meter(ivar~Int m) then this.m = m; end\n    operator +(ivar o) then return Meter(this.m + o.m); end\n    operator &lt;(ivar o) then return this.m &lt; o.m; end\n    function toString() then return ~\"{this.m}m\"; end\nend</code></pre>\n      <p><strong>Herausforderung:</strong> Implementiere <code>class Money(cents)</code> zur Darstellung von Währungsbeträgen in ganzzahligen Cent:</p>\n      <ul>\n        <li>Überlade <code>+</code> und <code>-</code> (zwischen zwei <code>Money</code>-Objekten), <code>*</code> (Multiplikation von <code>Money * Int</code>), <code>==</code> und <code>&lt;</code>.</li>\n        <li>Implementiere <code>toString()</code>, sodass <code>250</code> als <code>\"$2.50\"</code> und <code>1005</code> als <code>\"$10.05\"</code> formatiert wird (einstellige Cent mit führender Null auffüllen!).</li>\n      </ul>",
      "hint": "Berechne dollars = this.cents / 100 und rem = this.cents % 100; falls rem < 10, formatiere eine führende 0 vor rem.",
      "checks": [
        "Unterstützt +, -, *, +=, ==, !=, <, >= zwischen Money-Instanzen",
        "toString() füllt einstellige Cent mit Null auf ($10.05) und formatiert zweistellige Cent ($2.50)"
      ]
    },
    "47": {
      "title": "Kampfschild & Vektor-Telemetrie",
      "summary": "Boss-Herausforderung: Vereine Vererbung, Schnittstellen, Operatorüberladung, Accessoren und Klassenmethoden-Hooks.",
      "body": "<p><strong>Boss-Szenario:</strong> Entwickle ein Arena-Kampfeinheiten-System von Grund auf:</p>\n      <ol>\n        <li><code>class Vec2(x, y)</code> mit <code>operator +</code>, <code>operator ==</code> und <code>toString()</code>, das <code>~\"({this.x},{this.y})\"</code> zurückgibt.</li>\n        <li><code>interface ITargetable then function hit(ivar~Int dmg); end</code>.</li>\n        <li><code>class Unit as ITargetable</code> mit öffentlichem <code>pos</code>, geschütztem <code>_hp</code>, Getter <code>get hp</code>, <code>move(deltaVec)</code> zum Addieren von <code>deltaVec</code> auf <code>this.pos</code> sowie <code>hit(dmg)</code>, das <code>dmg</code> abzieht (bei <code>0</code> gekappt) und <code>this._hp</code> zurückgibt.</li>\n        <li>Unterklasse <code>Mech from Unit</code> mit Konstruktor <code>Mech(startPos, hp)</code> und <code>toString()</code>, das <code>~\"Mech@{this.pos}[{this.hp}]\"</code> zurückgibt.</li>\n        <li>Hänge <code>hook Mech.hit(dmg)</code> an, der pauschal <code>10</code> Rüstungsschaden absorbiert (Minimum <code>0</code>), bevor <code>orig(...)</code> aufgerufen wird.</li>\n      </ol>",
      "hint": "Stelle sicher, dass Mech von Unit erbt, toString() überschreibt und hook Mech.hit dmg um 10 verringert (gekappt >= 0), bevor orig(reduced) aufgerufen wird.",
      "checks": [
        "Mech erfüllt is Mech, is Unit und is ITargetable",
        "Bewegung nutzt Vec2 operator+, der Rüstungs-Hook absorbiert 10 dmg und toString() formatiert den Zustand"
      ]
    },
    "48": {
      "title": "Namensräume & selektive Submodul-Importe (import)",
      "summary": "Definiere Namensräume mit Submodulen und importiere Stammcode sowie ausgewählte Submodule sauber in den Gültigkeitsbereich.",
      "body": "<p>Verwende <code>import Pkg;</code>, um die Stamm-Member eines Moduls und alle seine Submodule direkt in den Gültigkeitsbereich zu binden, oder <code>import Pkg ~Sub;</code> / <code>import Pkg ~(Sub1, Sub2);</code>, um nur die Stamm-Member plus die ausgewählten Submodule zu binden:</p>\n      <pre><code class=\"language-kuroba\">import Std ~Math;\nimport Std ~(Path, Json);</code></pre>\n      <p><strong>Herausforderung:</strong> Importiere <code>Math</code> aus <code>Std</code> und <code>Path</code> aus <code>Std</code>. Definiere einen <code>namespace BillingMod</code> mit <code>iconst tax = 15;</code> und <code>function roundCents(ivar v)</code>, die <code>Math.round(v)</code> zurückgibt, sowie ein Submodul <code>namespace BillingMod ~Check</code> mit <code>function isCsv(ivar f)</code>, die <code>Path.extname(f) == \".csv\"</code> zurückgibt. Führe <code>import BillingMod ~Check;</code> aus und berechne anschließend <code>finalBill = roundCents(Math.sqrt(200) * 10) + tax + [Int](Check.isCsv(\"report.csv\"))</code> (<code>157</code>).</p>",
      "hint": "Definiere namespace BillingMod then ... end und namespace BillingMod ~Check then ... end, und führe dann import BillingMod ~Check; aus (macht tax/roundCents im Stamm + Check verfügbar).",
      "checks": [
        "Verwendet selektiven Submodul-Import für BillingMod",
        "finalBill berechnet 141 + 15 + 1 = 157"
      ]
    },
    "49": {
      "title": "Numerische & Text-Pipelines (Std.Math, Std.String)",
      "summary": "Kombiniere Math-Geometrie und -Begrenzung mit String-Parsing und -Normalisierung.",
      "body": "<p><code>Std.Math</code> stellt <code>abs</code>, <code>min</code>, <code>max</code>, <code>clamp</code>, <code>floor</code>, <code>ceil</code>, <code>round</code>, <code>sqrt</code>, <code>lerp</code> und <code>dist</code> bereit. <code>Std.String</code> stellt <code>trim</code>, <code>upper</code>, <code>lower</code>, <code>split</code>, <code>join</code>, <code>replace</code>, <code>contains</code>, <code>startsWith</code>, <code>endsWith</code>, <code>count</code> und <code>slice</code> bereit.</p>\n      <p><strong>Herausforderung:</strong> Importiere <code>Math</code> und <code>String</code> aus <code>Std</code> und schreibe <code>normalizeSlug(ivar rawTitle, ivar~Int maxLen)</code>:</p>\n      <ol>\n        <li>Entferne führende und nachfolgende Leerzeichen, wandle in Kleinbuchstaben um und ersetze Leerzeichen durch Bindestriche <code>\"-\"</code>.</li>\n        <li>Begrenze <code>maxLen</code> über <code>Math.clamp</code> auf <code>[4, 32]</code>; falls der Slug länger als dieses Limit ist, kürze ihn mit <code>String.slice</code>.</li>\n      </ol>",
      "hint": "Verkette String.trim -> String.lower -> String.replace(..., \" \", \"-\"), begrenze maxLen zwischen 4 und 32 und kürze mit slice, falls String.count(s) > limit gilt.",
      "checks": [
        "Normalisiert und kürzt auf die begrenzte Länge (\"tour-of-kuroba\")",
        "Hebt zu kleine maxLen-Werte auf 4 an und lässt kurze Slugs unverändert"
      ]
    },
    "50": {
      "title": "Dateirotation & Zeitstempel (Std.IO, Std.Time)",
      "summary": "Speichere formatierte Protokolle im Dateisystem, lies sie wieder ein und bereinige leere Archive.",
      "body": "<p><code>Std.IO</code> bietet synchrone Dateipersistenz (<code>filePaste</code>, <code>filePasteLn</code>, <code>fileAppend</code>, <code>fileCopy</code>, <code>fileExists</code>, <code>fileKill</code>), und <code>Std.Time.format(ms)</code> formatiert Millisekunden als <code>\"MM:SS\"</code>.</p>\n      <p><strong>Herausforderung:</strong> Importiere <code>Time</code>, <code>IO</code> und <code>String</code> aus <code>Std</code> und schreibe <code>archiveEvents(ivar path, ivar events)</code>, wobei jedes Element in <code>events</code> die Form <code>{ ms, tag }</code> hat:</p>\n      <ul>\n        <li>Wenn <code>events.count() == 0</code> gilt, lösche <code>path</code> mit <code>IO.File.kill</code> und gib <code>\"\"</code> zurück.</li>\n        <li>Schreibe andernfalls die Einträge im Format <code>\"[MM:SS] TAG\"</code> (mit <code>tag</code> in Großbuchstaben), verbunden durch <code>\" | \"</code>, nach <code>path</code> und gib die über <code>IO.File.copy(path)</code> wieder eingelesene Zeichenkette zurück.</li>\n      </ul>",
      "hint": "Behandle zuerst events.count() == 0 mit IO.File.kill(path); baue andernfalls eine Liste aus \"[MM:SS] TAG\"-Einträgen, verbinde sie mit \" | \", speichere mit IO.File.paste und gib IO.File.copy(path) zurück.",
      "checks": [
        "Schreibt formatierte Protokolleinträge auf die Festplatte und bereinigt bei leerer Ereignisliste"
      ]
    },
    "51": {
      "title": "Seeded ProcGen & JSON-Persistenz (Std)",
      "summary": "Erzeuge reproduzierbare Beutetabellen mit Random.seed und serialisiere Zustände mit Json.",
      "body": "<p><code>Std.Random</code> entkoppelt deterministischen Spielzufall von <code>Math</code>, während <code>Std.Json</code> strukturierte Daten parst, validiert, formatiert und speichert:</p>\n      <pre><code class=\"language-kuroba\">import Std ~Random;\nimport Std ~Json;\nRandom.seed(99);\nJson.isValid(\"{\"ok\":true}\"); ~~ TRUE</code></pre>\n      <p><strong>Herausforderung:</strong> Importiere <code>Random</code> aus <code>Std</code> und <code>Json</code> aus <code>Std</code> und schreibe <code>loadOrGenerateLoot(ivar rawJson, ivar seedVal)</code>:</p>\n      <ul>\n        <li>Wenn <code>rawJson</code> nicht null und gültiges JSON ist (<code>Json.isValid</code>), gib <code>Json.parse(rawJson)</code> zurück.</li>\n        <li>Initialisiere andernfalls den PRNG mit <code>seedVal</code>, mische <code>[\"Ruby\", \"Sapphire\", \"Emerald\", \"Topaz\"]</code> direkt im Speicher (in-place), würfle <code>gold = Random.int(50, 150)</code> und gib <code>Json.stringify({ gold: gold, firstGem: deck[0] })</code> zurück.</li>\n      </ul>",
      "hint": "Prüfe zuerst !(rawJson is NULL) && Json.isValid(rawJson); setze andernfalls den Seed, mische die 4-Edelstein-Liste, würfle gold und wandle per stringify um.",
      "checks": [
        "Parst gültiges JSON in eine Table und nutzt bei ungültigem/NULL-JSON den Fallback"
      ]
    },
    "52": {
      "title": "Großes Finale: Die Dungeon-Engine des Raben",
      "summary": "Endboss (52/52): Entwirf eine vollständige, speicherbare RPG-Inventar-Engine nach Spezifikation!",
      "body": "<p><strong>Endboss-Spezifikation:</strong> Kombiniere OOP, Operatorüberladung, versiegelte Sicherheit, Ausnahmen und Standardbibliotheken zu einer funktionsfähigen Speicher-Engine:</p>\n      <ol>\n        <li>Deklariere die versiegelte globale Variable <code>lastVaultDigest = \"NONE\"</code> und importiere <code>Path</code> sowie <code>Json</code> aus <code>Std</code>.</li>\n        <li><strong>Wertklasse <code>Shard(element, power)</code></strong>:\n          <ul>\n            <li>Typisierte Felder <code>element</code> (<code>String</code>) und <code>power</code> (<code>Int</code>).</li>\n            <li><code>operator +</code>: Eine Fusion gleicher Elemente gewährt einen <strong>+10 Synergie-Bonus</strong> (<code>Shard(this.element, this.power + other.power + 10)</code>); unterschiedliche Elemente kombinieren sich als <code>Shard(~\"{this.element}/{other.element}\", this.power + other.power)</code>.</li>\n            <li><code>operator ==</code> vergleicht beide Felder, und <code>toString()</code> gibt <code>~\"{this.element}:{this.power}\"</code> zurück.</li>\n          </ul>\n        </li>\n        <li><strong>Tresor-Export <code>exportVault(rawPath, shards, bonusFn = 0)</code></strong>:\n          <ul>\n            <li>Wenn <code>shards</code> leer ist, wirf <code>\"Empty vault\"</code>.</li>\n            <li>Verschmilz alle Shards von links nach rechts mit <code>+</code> und addiere anschließend <code>bonusFn()</code> (akzeptiert über <code>~Function</code> entweder eine Zahl oder eine 0-Argument-Funktion!) zu <code>fused.power</code>.</li>\n            <li>Extrahiere den Dateinamen über <code>Path.basename(rawPath)</code>, speichere <code>[String]fused</code> in <code>lastVaultDigest</code> (danach wieder versiegelt!), schreibe <code>{ core: lastVaultDigest, power: fused.power }</code> mit <code>Json.write</code> und gib <code>Json.read(fileName)</code> zurück.</li>\n          </ul>\n        </li>\n      </ol>",
      "hint": "Starte mit fused = shards[0] und durchlaufe 1..shards.count()-1 mit fused = fused + shards[i]. Annotiere bonusFn als ivar~Function bonusFn = 0, damit bonusFn() einheitlich funktioniert, und entsperre lastVaultDigest vor dem Schreiben.",
      "checks": [
        "Shard operator+ gewährt +10 Synergie bei gleichen Elementen und kombiniert unterschiedliche Elemente",
        "exportVault wirft \"Empty vault\" bei einer leeren Liste",
        "Speichert JSON, konvertiert bonusFn und versiegelt lastVaultDigest wieder"
      ]
    },
    "53": {
      "title": "Gezähltes & unendliches Versiegeln (.unlock(n) / .lock(~))",
      "summary": "Erlaube N Schreibvorgänge mit unlock(n), stapel Sperren mit lock(n) oder nutze unendlichen Zugriff mit ~.",
      "body": "<p>Übergib eine Zahl in Klammern nach <code>unlock</code> oder <code>lock</code>, um Schreibvorgänge oder Sperrebenen zu steuern:</p><ul><li><code>x.unlock(n);</code> erlaubt <code>n</code> Schreibvorgänge vor automatischem Wiederversiegeln.</li><li><code>x.lock(n);</code> stapelt <code>n</code> Sperrebenen (aufgehoben durch <code>n</code> Unlocks oder <code>unlock(n)</code>).</li><li><code>x.unlock(~);</code> erlaubt unendliche Schreibvorgänge bis <code>x.lock;</code>; <code>x.lock(~);</code> widersteht endlichen Unlocks bis <code>x.unlock(~);</code>.</li></ul><p><strong>Aufgabe:</strong></p><ul><li>Deklariere <code>isealed score = 0;</code> und nutze <code>score.unlock(2);</code>, um erst <code>10</code> und dann <code>25</code> zuzuweisen (muss danach gesperrt sein).</li><li>Deklariere <code>isealed vault = 1;</code>, wende <code>vault.unlock(~);</code> an, setze sie auf <code>2</code> und <code>9</code> und sperre sie wieder mit <code>vault.lock;</code>.</li></ul>",
      "hint": "Nutze score.unlock(2); gefolgt von zwei Zuweisungen. Für vault erlaubt vault.unlock(~); beliebig viele Schreibvorgänge bis vault.lock;.",
      "checks": [
        "Verwendet gezähltes unlock(2) und unendliches unlock(~)",
        "score endet bei 25 und ist gesperrt",
        "vault endet bei 9 und ist gesperrt"
      ]
    },
    "54": {
      "title": "First-Class Range & begrenzte Variablen",
      "summary": "Erstelle inklusive Intervalle (0..100, 0..~), prüfe Zugehörigkeit mit in und begrenze Zahlenvariablen.",
      "body": "<p><code>Range</code> ist ein First-Class-Typ für inklusive Intervalle mit <code>~</code> für offene Grenzen (<code>.min</code> und <code>.max</code> liefern <code>NULL</code>, wenn offen):</p><pre><code class=\"language-kuroba\">ivar~Range zone = 0..100;\nivar~Range openHi = 10..~;\npasteLn(42 in zone);     ~~ TRUE\npasteLn(openHi.max);     ~~ NULL\n\nivar~Int[zone] hp = 80;  ~~ Wirft RangeError außerhalb von 0..100</code></pre><p><strong>Aufgabe:</strong></p><ul><li>Deklariere <code>ivar~Range safe = 1..50;</code> und <code>ivar~Range high = 51..~;</code>.</li><li>Deklariere <code>ivar~Bool inSafe = 25 in safe;</code> und <code>ivar~Bool inHigh = 80 in high;</code>.</li><li>Deklariere eine begrenzte Variable <code>ivar~Int[safe] level = 10;</code> und setze sie auf <code>40</code>.</li></ul>",
      "hint": "Nutze ivar~Int[safe] level = 10; und danach level = 40;.",
      "checks": [
        "Verwendet Range-Literale (..), in und die Grenze [safe]",
        "Zugehörigkeitsprüfungen und offene Grenze .max == NULL",
        "level ist 40 und innerhalb von safe"
      ]
    },
    "55": {
      "title": "Verkettete Vergleiche & Ternär-Operator (? :)",
      "summary": "Verkette Vergleiche wie in Python (1 <= x < 10) und wähle Werte inline mit cond ? a : b.",
      "body": "<p>Kuroba unterstützt verkettete Vergleiche (mittlere Operanden werden genau einmal ausgewertet) sowie den rechtsassoziativen Ternär-Operator:</p><pre><code class=\"language-kuroba\">ivar temp = 22;\nivar ok = 18 <= temp <= 25;                    ~~ TRUE\nivar label = temp >= 30 ? \"Hot\" : temp >= 18 ? \"Mild\" : \"Cold\";</code></pre><p><strong>Aufgabe:</strong> Gegeben <code>ivar score = 85;</code>:</p><ul><li>Berechne <code>ivar~Bool passing = 60 <= score <= 100;</code> mit einem verketteten Vergleich.</li><li>Berechne <code>ivar~String rank</code> mit verketteten Ternären: <code>\"S\"</code> bei <code>score >= 90</code>, <code>\"A\"</code> bei <code>score >= 80</code>, sonst <code>\"B\"</code>.</li></ul>",
      "hint": "Schreibe 60 <= score <= 100 für passing und score >= 90 ? \"S\" : score >= 80 ? \"A\" : \"B\" für rank.",
      "checks": [
        "Verwendet verketteten Vergleich und Ternär ? :",
        "passing ist TRUE und rank ist \"A\""
      ]
    },
    "56": {
      "title": "Null-Coalescing (??, ??=) & Optional Chaining (?.)",
      "summary": "Definiere NULL-Fallbacks ohne 0 oder FALSE zu überschreiben und navigiere sicher mit ?.",
      "body": "<p>Drei Operatoren machen den Umgang mit <code>NULL</code> kompakt und sicher:</p><ul><li><code>a ?? b</code> liefert <code>a</code>, außer es ist strikt <code>NULL</code> (erhält <code>0</code>, <code>\"\"</code> und <code>FALSE</code>).</li><li><code>x ??= b</code> weist <code>b</code> nur zu, wenn <code>x</code> <code>NULL</code> ist.</li><li><code>obj?.prop</code>, <code>list?.[0]</code> und <code>fn?.()</code> brechen bei <code>NULL</code> sicher zu <code>NULL</code> ab.</li></ul><p><strong>Aufgabe:</strong></p><ul><li>Deklariere <code>ivar player = NULL;</code> und <code>ivar dmg = player?.weapon?.damage ?? 5;</code>.</li><li>Deklariere <code>ivar zero = 0 ?? 99;</code> (muss <code>0</code> bleiben).</li><li>Deklariere <code>ivar tag = NULL;</code>, wende <code>tag ??= \"guest\";</code> und dann <code>tag ??= \"other\";</code> an (muss <code>\"guest\"</code> bleiben).</li></ul>",
      "hint": "player?.weapon?.damage ergibt NULL, daher liefert ?? 5 den Wert 5. tag ??= \"other\" wird übersprungen, da tag nicht mehr NULL ist.",
      "checks": [
        "Verwendet ?., ?? und ??=",
        "dmg ist 5, zero bleibt 0 und tag ist \"guest\""
      ]
    },
    "57": {
      "title": "Schleifen-else & Endlos-Range-Schleifen (0..~)",
      "summary": "Führe Fallback-Code aus, wenn eine Schleife ohne break endet, und iteriere offene Bereiche bis break.",
      "body": "<p>Jede <code>for</code>-, <code>for ... in</code>- oder <code>while</code>-Schleife unterstützt einen <code>else</code>-Block, der <strong>nur läuft, wenn kein <code>break;</code> ausgeführt wurde</strong>. Zudem kannst du über <code>0..~</code> als Endloszähler bis <code>break;</code> iterieren:</p><pre><code class=\"language-kuroba\">for (ivar n in 0..~) then\n    if (n == 4) then break; end\nend</code></pre><p><strong>Aufgabe:</strong></p><ul><li>Durchlaufe <code>for (ivar i in 1..5)</code> auf der Suche nach <code>99</code>: setze im <code>else</code>-Block <code>status = \"missing\";</code>.</li><li>Durchlaufe <code>for (ivar n in 1..~)</code>, summiere <code>sum += n</code> und brich ab, sobald <code>n == 4</code> (<code>sum</code> muss <code>10</code> sein).</li></ul>",
      "hint": "Addiere n in der zweiten Schleife zu sum, BEVOR du if (n == 4) then break; end prüfst.",
      "checks": [
        "Verwendet for ... else und offenen Bereich ..~",
        "status ist \"missing\" und sum ist 10"
      ]
    },
    "58": {
      "title": "Destrukturierung von List, Table & Instanzen",
      "summary": "Entpacke Elemente und Eigenschaften mit [...], {...}, Platzhalter ~, Umbenennung as, Defaults und ..rest.",
      "body": "<p>Destrukturierungsdeklarationen entpacken Listen, Tabellen und Klasseninstanzen in einer Zeile (mit <code>ivar</code>, <code>iconst</code> oder <code>isealed</code>):</p><pre><code class=\"language-kuroba\">ivar [~, second, ..tail] = [10, 20, 30, 40];\nivar { name as heroName, hp = 100, pos as [x, y] } = player;</code></pre><p><strong>Aufgabe:</strong></p><ul><li>Entpacke aus <code>ivar nums = [10, 20, 30, 40];</code> die Variablen <code>[~, second, ..rest]</code>.</li><li>Entpacke aus <code>ivar user = {\"name\": \"Kuro\", \"pos\": [3, 7]};</code> das Muster <code>{ name as alias, role = \"player\", pos as [px, py] }</code>.</li></ul>",
      "hint": "Nutze ivar [~, second, ..rest] = nums; und ivar { name as alias, role = \"player\", pos as [px, py] } = user;.",
      "checks": [
        "Verwendet ~, ..rest und as bei der Destrukturierung",
        "Listen-Destrukturierung liefert second=20 und rest.count()==2",
        "Verschachtelte Tabellen-Destrukturierung liefert alias, role, px und py"
      ]
    },
    "59": {
      "title": "Funktionen mit Mehrfachrückgabe (return a, b;)",
      "summary": "Gib mehrere kommagetrennte Werte zurück und entpacke sie direkt in Variablen.",
      "body": "<p>Funktionen (einschließlich <code>async function</code>) können mehrere Werte mit <code>return a, b;</code> zurückgeben:</p><ul><li><code>ivar x, y = getPos();</code> entpackt jeden Wert der Reihe nach.</li><li><code>ivar first = getPos();</code> übernimmt nur den ersten Wert.</li><li>Mehr Variablen als Rückgabewerte kopieren den letzten Wert (mit Laufzeit-Warnung).</li></ul><p><strong>Aufgabe:</strong></p><ul><li>Schreibe <code>function divmod(ivar a, ivar b)</code> mit <code>return a / b, a % b;</code>.</li><li>Entpacke <code>ivar q, r = divmod(17, 5);</code> und erfasse <code>ivar onlyQ = divmod(17, 5);</code>.</li></ul>",
      "hint": "Nutze return a / b, a % b; in divmod, dann ivar q, r = divmod(17, 5);.",
      "checks": [
        "Verwendet Mehrfachrückgabe mit Komma",
        "q == 3, r == 2 und onlyQ == 3"
      ]
    },
    "60": {
      "title": "Einzeilige Guards & for (iconst ...) Filterung",
      "summary": "Schreibe kompakte einzeilige Guards ohne then/end, schreibgeschützte Schleifenvariablen und skip-Filter.",
      "body": "<p>Einzelanweisungs-Guards können auf <strong>einer Zeile</strong> ohne <code>then</code>/<code>end</code> stehen. Komplexe Bedingungen benötigen Klammern, einfache Flags nicht:</p><pre><code class=\"language-kuroba\">if (score &lt; 0) return 0;\nif !active skip;</code></pre><p>In <code>for ... in</code>-Schleifen und Comprehensions deklarierst du schreibgeschützte Variablen mit <code>iconst</code> und filterst mit <code>skip</code>.</p><p><strong>Aufgabe:</strong> Schreibe <code>filterPositiveDoubles(ivar nums)</code> mit <code>if (nums == NULL) return [];</code> und <code>for (iconst n in nums)</code> + <code>skip</code>, um nur Zahlen <code>&gt; 0</code> zu verdoppeln.</p>",
      "hint": "Beginne mit if (nums == NULL) return []; und dann return for (iconst n in nums) then if (n > 0) then n * 2 else skip; end end;",
      "checks": [
        "Nutzt einen einzeiligen if-Guard ohne then/end",
        "Nutzt for (iconst ...) mit skip-Filterung",
        "Behandelt NULL und filtert/verdoppelt positive Werte"
      ]
    },
    "61": {
      "title": "Moderne List- & Table-Methoden + Shorthand",
      "summary": "Sortiere und bearbeite Listen mit sort/splice/slice, verwalte Table-Schlüssel und nutze { key } Shorthand.",
      "body": "<p>Listen unterstützen <code>.sort()</code>, <code>.reverse()</code>, <code>.splice(start, deleteCount?, ...items)</code>, <code>.shift()</code>, <code>.removeAt(i)</code>, <code>.slice(a, b)</code> und <code>.indexOf(val)</code>.</p><p>Tables unterstützen <code>.keys()</code>, <code>.values()</code>, <code>.delete(key)</code>, <code>.clear()</code> und <strong>Shorthand</strong> (<code>{ name, score }</code>).</p><p><strong>Aufgabe:</strong> Schreibe <code>normalizeScores(ivar scores, ivar owner)</code>: sortiere <code>scores</code>, entferne das kleinste Element mit <code>.shift()</code>, füge <code>100</code> an Index <code>0</code> mit <code>.splice(0, 0, 100)</code> ein, erstelle <code>{ owner, scores, temp: TRUE }</code>, lösche <code>\"temp\"</code> und gib die Table zurück.</p>",
      "hint": "Rufe scores.sort(); scores.shift(); scores.splice(0, 0, 100); auf, dann ivar report = { owner, scores, temp: TRUE }; report.delete(\"temp\"); return report;",
      "checks": [
        "Nutzt .sort(), .shift(), .splice() und .delete()",
        "Gibt die normalisierte report-Table mit 2 Schlüsseln zurück"
      ]
    },
    "62": {
      "title": "Dynamische Standardparameter-Ausdrücke",
      "summary": "Werte beliebige Standardausdrücke aus: negative Zahlen, Floats, frische Collections und frühere Parameter.",
      "body": "<p>Standardparameter akzeptieren <strong>beliebige Ausdrücke</strong> (negative Zahlen, Floats, frische <code>[]</code>/<code>{}</code> pro Aufruf oder Bezüge auf frühere Parameter). Explizites <code>NULL</code> bleibt <code>NULL</code>.</p><p><strong>Aufgabe:</strong> Schreibe <code>createHero(ivar power = 10, ivar crit = power * 1.5, ivar loot = [])</code>, füge <code>\"Coin\"</code> zu <code>loot</code> hinzu und gib <code>{ power, crit, loot }</code> zurück.</p>",
      "hint": "Deklariere die Standardausdrücke in der Signatur, rufe loot.push(\"Coin\"); auf und return { power, crit, loot };.",
      "checks": [
        "Nutzt Standardausdrücke mit power und frischem []",
        "Wertet Standards bei jedem Aufruf frisch ohne geteilte Mutation aus"
      ]
    },
    "63": {
      "title": "Verzeichnisse, Zeitspannen & Text-Helfer",
      "summary": "Verwalte Ordner mit Std.IO.Dir, konvertiere Zeitspannen mit Std.Time.convert und formatiere mit Std.String.",
      "body": "<p><code>Std.IO</code> ist in <code>Std.IO.File</code> und <code>Std.IO.Dir</code> aufgeteilt. <code>Std.Time</code> konvertiert Zeitspannen (<code>\"1h30m\"</code>) via <code>Time.toSeconds</code> / <code>Time.toMs</code>, und <code>Std.String</code> bietet <code>padStart</code>, <code>padEnd</code> und <code>isBlank</code>.</p><p><strong>Aufgabe:</strong> Importiere <code>File</code> &amp; <code>Dir</code> aus <code>Std.IO</code> sowie <code>Time</code> &amp; <code>String</code> aus <code>Std</code>. Schreibe <code>formatSession(ivar id, ivar ttl)</code>: gib <code>\"INVALID\"</code> zurück bei <code>String.isBlank(ttl)</code>, sonst <code>~\"{padded}:{[Int]secs}s\"</code> mit <code>padStart</code> (4 Nullen) und <code>Time.toSeconds</code>.</p>",
      "hint": "Prüfe if (String.isBlank(ttl)) return \"INVALID\"; dann String.padStart([String]id, 4, \"0\") und Time.toSeconds(ttl).",
      "checks": [
        "Nutzt String.isBlank, String.padStart und Time.toSeconds",
        "Formatiert Sessions und lehnt leere TTLs ab"
      ]
    },
    "64": {
      "title": "Native .kdat-Persistenz (Std.Data.Kdat)",
      "summary": "Speichere und lade strukturierte Daten im nativen CRC32-Binärformat .kdat mit Zeile-1-Metadaten.",
      "body": "<p><code>Std.Data.Kdat</code> ist Kurobas natives Datenformat mit kompaktem <strong>CRC32-Binärmodus</strong> (<code>Kdat.write</code>), lesbarem Textmodus (<code>Kdat.writeTxt</code>) und sofortigem Metadaten-Leser (<code>Kdat.meta(path)</code>).</p><p><strong>Aufgabe:</strong> Importiere <code>Kdat</code> aus <code>Std.Data</code> und schreibe <code>saveAndInspect(ivar path, ivar payload, ivar tag)</code>, das <code>payload</code> mit Metadaten <code>tag</code> via <code>Kdat.write</code> speichert und <code>{ meta: Kdat.meta(path), data: Kdat.read(path) }</code> zurückgibt.</p>",
      "hint": "Rufe Kdat.write(path, payload, tag); auf und dann return { meta: Kdat.meta(path), data: Kdat.read(path) };.",
      "checks": [
        "Nutzt Kdat.write, Kdat.meta und Kdat.read",
        "Führt Binär-CRC32-.kdat-Roundtrip durch und liest Metadaten"
      ]
    }
  }
});
