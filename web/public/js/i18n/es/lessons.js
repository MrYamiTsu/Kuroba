window.__krbI18nRegister('es', 'lessons', {
  "chapters": {
    "1": {
      "title": "Variables, Constantes y Sellado",
      "shortTitle": "01 • Variables y Sellado"
    },
    "2": {
      "title": "Sistema de Tipos y Contratos en Tiempo de Ejecución",
      "shortTitle": "02 • Tipos y Contratos"
    },
    "3": {
      "title": "Operadores y Flujo de Control",
      "shortTitle": "03 • Flujo de Control"
    },
    "4": {
      "title": "Colecciones y Mutaciones Anidadas",
      "shortTitle": "04 • Colecciones"
    },
    "5": {
      "title": "Excepciones y Tolerancia a Fallos",
      "shortTitle": "05 • Excepciones"
    },
    "6": {
      "title": "Funciones, Clausuras y Hooks",
      "shortTitle": "06 • Funciones y Hooks"
    },
    "7": {
      "title": "Programación Orientada a Objetos",
      "shortTitle": "07 • Clases y POO"
    },
    "8": {
      "title": "Módulos y Bibliotecas Estándar",
      "shortTitle": "08 • Módulos y Std"
    }
  },
  "lessons": {
    "1": {
      "title": "Salida por Consola y Comentarios Pluma",
      "summary": "Controla los saltos de línea entre paste y pasteLn, y documenta el código con comentarios ~~.",
      "body": "<p>Cada sentencia en Kuroba termina con <code>;</code>. Dos sentencias integradas escriben en la salida estándar:</p>\n      <ul>\n        <li><code>paste(val)</code> imprime sin añadir un salto de línea, por lo que la siguiente impresión continúa en la misma línea.</li>\n        <li><code>pasteLn(val)</code> imprime y termina la línea con un salto de línea.</li>\n      </ul>\n      <p>Los comentarios de una sola línea comienzan con <code>~~</code>, y los comentarios de bloque multilínea usan <code>~~{{ ... }}</code>:</p>\n      <pre><code class=\"language-kuroba\">~~ Build one line from two calls:\npaste(\"Mode: \");\npasteLn(\"Turbo\"); ~~ Outputs \"Mode: Turbo\"</code></pre>\n      <p><strong>Desafío:</strong> Escribe un script que imprima <strong>dos líneas exactas</strong>:</p>\n      <pre><code>Booting: OK\nCore Online</code></pre>\n      <p><em>Restricción:</em> Construye la primera línea usando tanto <code>paste(...)</code> como <code>pasteLn(...)</code>.</p>",
      "hint": "Imprime \"Booting: \" sin salto de línea, luego termina esa línea con \"OK\", y después imprime \"Core Online\" en su propia línea.",
      "checks": [
        "Combina paste(...) y pasteLn(...) en tu script",
        "La salida de consola coincide con el banner de arranque de dos líneas"
      ]
    },
    "2": {
      "title": "Interpolación de Cadenas Pluma",
      "summary": "Formatea expresiones calculadas directamente dentro de cadenas sin concatenación manual.",
      "body": "<p>Antepón <code>~</code> a un literal de cadena para convertirlo en una plantilla interpolada donde cualquier expresión dentro de <code>{...}</code> se evalúa en línea:</p>\n      <pre><code class=\"language-kuroba\">ivar item = \"Potion\";\nivar qty = 3;\nivar unitCost = 25;\npasteLn(~\"{qty}x {item} = {qty * unitCost}g\");\n~~ 3x Potion = 75g</code></pre>\n      <p><strong>Desafío:</strong> Declara <code>pilot = \"Raven\"</code>, <code>sector = 9</code>, <code>baseFuel = 90</code> y <code>reserveFuel = 45</code>. Usando interpolación de cadenas, construye una variable llamada <code>beacon</code> que muestre el piloto, el sector y el porcentaje de combustible combinado:</p>\n      <pre><code>[Sector 9] Raven - Fuel: 135%</code></pre>\n      <p>Imprime <code>beacon</code> en la consola.</p>",
      "hint": "Puedes evaluar aritmética directamente dentro de {...} en un literal de cadena ~\"...\".",
      "checks": [
        "Usa interpolación de cadenas pluma",
        "Calcula la suma de combustible dinámicamente dentro de beacon",
        "Imprime la línea formateada de beacon"
      ]
    },
    "3": {
      "title": "Mutabilidad vs. Inmutabilidad",
      "summary": "Elige la palabra clave de enlace adecuada para valores que evolucionan frente a invariantes que nunca deben cambiar.",
      "body": "<p>Kuroba separa el estado mutable de las invariantes fijas:</p>\n      <pre><code class=\"language-kuroba\">ivar hp = 100;       ~~ Mutable: can be reassigned\niconst MAX_HP = 100; ~~ Constant: locked forever</code></pre>\n      <p>Intentar modificar un enlace <code>iconst</code> dispara inmediatamente un <code>[TypeError]</code> en tiempo de ejecución.</p>\n      <p><strong>Desafío:</strong> Escribe un pequeño fragmento de física que cumpla estas reglas:</p>\n      <ul>\n        <li><code>GRAVITY</code> debe ser una constante inmutable igual a <code>10</code>.</li>\n        <li><code>velocity</code> debe ser una variable mutable que comience en <code>25</code> y luego aumente en <strong>el doble</strong> de <code>GRAVITY</code> (alcanzando <code>45</code>).</li>\n      </ul>",
      "hint": "Declara GRAVITY con iconst y velocity con ivar, luego actualiza velocity sumando GRAVITY * 2.",
      "checks": [
        "GRAVITY está bloqueada como constante con valor 10",
        "velocity es mutable y alcanza 45"
      ]
    },
    "4": {
      "title": "Declaraciones Paralelas y por Difusión",
      "summary": "Condensa configuraciones extensas de variables en declaraciones de múltiples objetivos y difusión de valores.",
      "body": "<p>Varios identificadores en una misma declaración pueden recibir valores correspondientes separados por comas o compartir una única expresión difundida:</p>\n      <pre><code class=\"language-kuroba\">ivar min, max = 1, 99;       ~~ Distinct values\nivar north, south, east = 0; ~~ Broadcasts 0 to all three</code></pre>\n      <p><strong>Desafío:</strong> Usando <strong>como máximo 2 sentencias de declaración en total</strong> (una <code>ivar</code> y una <code>iconst</code>), declara:</p>\n      <ul>\n        <li>Variables mutables <code>cols</code> (<code>80</code>) y <code>rows</code> (<code>24</code>).</li>\n        <li>Constantes inmutables <code>BORDER_TOP</code>, <code>BORDER_BOTTOM</code> y <code>BORDER_SIDE</code> todas iguales a <code>1</code>.</li>\n      </ul>",
      "hint": "Agrupa las dos dimensiones mutables en una sola sentencia ivar, y difunde 1 entre las tres constantes iconst de borde en una segunda sentencia.",
      "checks": [
        "Usa como máximo una palabra clave ivar y una iconst",
        "cols == 80 y rows == 24 siguen siendo mutables",
        "Las tres constantes de borde equivalen a 1 y están bloqueadas"
      ]
    },
    "5": {
      "title": "Estado Sellado y Desbloqueo de Un Solo Uso",
      "summary": "Muta estado protegido de forma segura mediante ventanas de desbloqueo explícitas y rebloqueo manual.",
      "body": "<p>Una variable <code>isealed</code> rechaza escrituras hasta que autorizas una única mutación con <code>unlock</code>. En cuanto ocurre una asignación, se <strong>vuelve a sellar automáticamente</strong>:</p>\n      <pre><code class=\"language-kuroba\">isealed stage = 1;\nstage.unlock;\nstage = 2;    ~~ Succeeds, and 'stage' is immediately sealed again!\n\nstage.unlock;\nstage.lock;   ~~ Cancels an unlock manually without writing</code></pre>\n      <p><strong>Desafío:</strong> Implementa una secuencia de rotación de claves:</p>\n      <ul>\n        <li>Declara las variables selladas <code>accessCode = 100</code> y <code>backupCode = 777</code>.</li>\n        <li>Rota <code>accessCode</code> dos veces: primero a <code>200</code>, luego a <code>950</code>, asegurándote de que termine sellada.</li>\n        <li>Desbloquea <code>backupCode</code> y luego cancela el desbloqueo manualmente sin modificar su valor para que permanezca en <code>777</code> y bloqueada.</li>\n      </ul>",
      "hint": "Recuerda que el resellado automático se activa tras la primera asignación a accessCode, así que la segunda escritura necesita su propio unlock. Usa lock para cancelar un desbloqueo sin usar.",
      "checks": [
        "Usa unlock y lock manual",
        "accessCode alcanza 950 y termina sellada",
        "backupCode sigue en 777 y termina sellada"
      ]
    },
    "6": {
      "title": "Intercambios Atómicos e Higiene de Ámbito",
      "summary": "Rota tres variables usando intercambios in situ y purga credenciales temporales sensibles de la memoria.",
      "body": "<p>El operador nativo de intercambio <code>&lt;-&gt;</code> permuta dos objetivos de forma atómica sin reservar una variable temporal, mientras que <code>kill</code> elimina por completo una variable mutable del ámbito:</p>\n      <pre><code class=\"language-kuroba\">ivar x = 1;\nivar y = 2;\nx &lt;-&gt; y;\n\nivar otp = \"9912\";\nkill otp; ~~ Referencing 'otp' afterwards raises ReferenceError</code></pre>\n      <p><strong>Desafío:</strong> Comienza declarando <code>gold = \"BronzeRunner\"</code>, <code>silver = \"GoldRunner\"</code>, <code>bronze = \"SilverRunner\"</code> y <code>leakedSession = \"SESSION_SECRET_99\"</code>. Luego, usando <strong>solo intercambios <code>&lt;-&gt;</code></strong> (¡sin reasignaciones con <code>=</code> después de la declaración!), coloca a cada corredor en su variable correspondiente y destruye <code>leakedSession</code> del ámbito.</p>",
      "hint": "¡Dos intercambios bastan para rotar un ciclo de 3! Prueba intercambiar primero gold con silver, y luego observa qué contienen silver y bronze.",
      "checks": [
        "Usa intercambios <-> para rotar el podio",
        "Sin reasignaciones con = tras las declaraciones ivar iniciales",
        "gold, silver y bronze contienen a sus corredores correspondientes",
        "leakedSession ha sido purgada de la memoria"
      ]
    },
    "7": {
      "title": "Protocolo de Enlace de Esclusa",
      "summary": "Desafío Jefe: Orquesta constantes, estado sellado de esclusa, destrucción de credenciales y formato de telemetría.",
      "body": "<p><strong>Escenario Jefe:</strong> Escribe la secuencia de acoplamiento para la estación orbital <code>STATION_ID</code> (una constante inmutable igual a <code>\"ORB-4\"</code>):</p>\n      <ul>\n        <li>Declara dos abrazaderas invertidas: <code>innerClamp = \"DEPRESSURIZED\"</code> y <code>outerClamp = \"PRESSURIZED\"</code>, luego intercambia sus estados in situ.</li>\n        <li>Declara la variable sellada <code>airlockLog = \"IDLE\"</code>.</li>\n        <li>Calcula una variable mutable temporal <code>handshakeKey = 320 + 84</code>, úsala para actualizar <code>airlockLog</code> a <code>\"ORB-4|PRESSURIZED|404\"</code> mediante interpolación y <strong>destruye</strong> <code>handshakeKey</code> de la memoria después.</li>\n        <li>Imprime <code>airlockLog</code> en la consola.</li>\n      </ul>",
      "hint": "Declara STATION_ID como iconst, intercambia las abrazaderas con <->, desbloquea airlockLog antes de escribir la cadena interpolada, elimina handshakeKey con kill y ejecuta pasteLn(airlockLog).",
      "checks": [
        "STATION_ID es una constante inmutable igual a \"ORB-4\"",
        "Las abrazaderas se intercambiaron in situ",
        "airlockLog queda resellada con la cadena de enlace formateada",
        "La variable temporal handshakeKey fue destruida",
        "La consola imprime \"ORB-4|PRESSURIZED|404\""
      ]
    },
    "8": {
      "title": "Tipado por Contrato y Coerción Automática",
      "summary": "Convierte entradas desordenadas de texto/números en variables fuertemente tipadas que hacen cumplir su tipo en cada reasignación.",
      "body": "<p>Adjuntar <code>~Type</code> (<code>Int</code>, <code>Float</code>, <code>String</code>, <code>Bool</code>) a una variable convierte automáticamente los valores entrantes y mantiene activo ese contrato en cada asignación futura:</p>\n      <pre><code class=\"language-kuroba\">ivar~Int retries = \"3\";    ~~ Stored as Int 3\nretries = 4.9;             ~~ Truncated to Int 4\nivar~Bool online = \"TRUE\"; ~~ Stored as Bool TRUE</code></pre>\n      <p><strong>Desafío:</strong> Parte de los valores de configuración en bruto <code>rawPlayers = \"12\"</code>, <code>rawTick = \"62.5\"</code> y <code>rawRanked = 1</code>. Declara variables con contrato de tipo <code>maxPlayers</code> (<code>Int</code>), <code>tickRate</code> (<code>Float</code>) y <code>rankedMode</code> (<code>Bool</code>) inicializadas desde esas entradas en bruto, y luego incrementa <code>maxPlayers</code> en <code>4</code>.</p>",
      "hint": "Adjunta ~Int, ~Float y ~Bool al declarar maxPlayers, tickRate y rankedMode a partir de las variables en bruto.",
      "checks": [
        "maxPlayers impone un contrato Int en futuras reasignaciones",
        "maxPlayers es igual a 16",
        "tickRate es Float 62.5 y rankedMode es Bool TRUE"
      ]
    },
    "9": {
      "title": "Contratos Estrictos No Nulables",
      "summary": "Refuerza variables críticas para que NULL sea rechazado en tiempo de ejecución en lugar de propagarse silenciosamente.",
      "body": "<p>Una variable tipada normal como <code>ivar~String host</code> aún permite <code>NULL</code>. Envolver el tipo entre paréntesis <code>~(Type)</code> impone un <strong>contrato estricto no nulable</strong>:</p>\n      <pre><code class=\"language-kuroba\">ivar~String optionalTag = NULL;  ~~ OK (nullable)\nivar~(String) primaryHost = \"db.local\";\n~~ primaryHost = NULL;           ~~ [TypeError]!</code></pre>\n      <p><strong>Desafío:</strong> Declara una configuración de base de datos con:</p>\n      <ul>\n        <li><code>dbHost</code> no nulable igual a <code>\"127.0.0.1\"</code>.</li>\n        <li><code>dbPort</code> no nulable convertido desde <code>\"5432\"</code> a un <code>Int</code>.</li>\n        <li>Variable <code>String</code> nulable <code>dbPassword</code> inicializada en <code>NULL</code>.</li>\n      </ul>",
      "hint": "Usa ~(String) y ~(Int) para los dos parámetros obligatorios, y ~String nulable para dbPassword.",
      "checks": [
        "dbHost == \"127.0.0.1\", dbPort == 5432 (Int) y dbPassword es NULL",
        "Tanto dbHost como dbPort rechazan asignaciones de NULL en tiempo de ejecución"
      ]
    },
    "10": {
      "title": "Conversión Prefija al Vuelo",
      "summary": "Convierte operandos dentro de expresiones aritméticas sin alterar las variables originales.",
      "body": "<p>En Kuroba, si cualquiera de los lados de <code>+</code> es un <code>String</code>, <code>+</code> realiza concatenación de cadenas (<code>\"10\" + 5</code> &rarr; <code>\"105\"</code>). Para calcular numéricamente sin mutar las variables originales, convierte expresiones individuales con <code>[Type]</code>:</p>\n      <pre><code class=\"language-kuroba\">ivar a = \"8\";\nivar b = \"2.5\";\nivar prod = [Int]a * [Float]b; ~~ 20.0 (a is still \"8\")</code></pre>\n      <p><strong>Desafío:</strong> Declara tres variables <code>String</code>: <code>subtotal = \"250\"</code>, <code>shipping = \"50\"</code> y <code>discount = \"12.5\"</code>. Usando conversiones prefijas dentro de la expresión, calcula <code>grandTotal</code> como <code>subtotal + shipping - discount</code> (<code>Float</code> <code>287.5</code>) manteniendo las tres variables originales como <code>String</code>.</p>",
      "hint": "Convierte cada variable String dentro de la expresión a Float antes de sumar y restar.",
      "checks": [
        "subtotal, shipping y discount permanecen intactas como String",
        "grandTotal es Float 287.5"
      ]
    },
    "11": {
      "title": "Retipado Dinámico In Situ",
      "summary": "Migra una variable activa de un contrato de tipo estricto a otro en plena ejecución.",
      "body": "<p>¿Qué pasa si una variable comienza como un código numérico y más tarde necesita convertirse en una etiqueta formateada? Anteponer el tipo al propio objetivo de asignación cambia el contrato de la variable in situ:</p>\n      <pre><code class=\"language-kuroba\">ivar~Int slot = 1;\n[String]slot = \"ARCHIVED\"; ~~ 'slot' now enforces ~String!</code></pre>\n      <p><strong>Desafío:</strong> Declara <code>signal</code> con un contrato <code>Int</code> inicializado en <code>404</code>. Duplica su valor numérico (<code>808</code>) y luego transforma <code>signal</code> in situ para que su contrato pase a ser <code>String</code> con el valor <code>\"ERR-808\"</code>.</p>",
      "hint": "Duplica primero signal y luego antepón [String] al objetivo de la asignación para que signal cambie de ~Int a ~String.",
      "checks": [
        "signal es ahora String \"ERR-808\"",
        "signal impone ahora un contrato String en asignaciones posteriores"
      ]
    },
    "12": {
      "title": "Introspección en Tiempo de Ejecución con is",
      "summary": "Inspecciona tipos en tiempo de ejecución, nulidad y estados de bloqueo de variables sin provocar fallos.",
      "body": "<p>El operador <code>is</code> comprueba el tipo en tiempo de ejecución de un valor o el estado de bloqueo de una variable, devolviendo <code>TRUE</code> o <code>FALSE</code>:</p>\n      <pre><code class=\"language-kuroba\">pasteLn(3.14 is Float);    ~~ TRUE\npasteLn(NULL is NULL);     ~~ TRUE\npasteLn(MY_CONST is lock); ~~ TRUE</code></pre>\n      <p><strong>Desafío:</strong> Declara <code>latency = 14.2</code>, <code>fallbackIp = NULL</code>, la variable sellada <code>API_SECRET = \"k9-secret\"</code> y la variable mutable <code>tempBuffer = 0</code>. Luego calcula un booleano <code>auditPassed</code> usando comprobaciones <code>is</code> que verifiquen las cuatro condiciones a la vez: <code>latency</code> es un <code>Float</code>, <code>fallbackIp</code> es <code>NULL</code>, <code>API_SECRET</code> está bloqueada y <code>tempBuffer</code> está desbloqueada.</p>",
      "hint": "Combina las cuatro expresiones is (is Float, is NULL, is lock, is unlock) con &&.",
      "checks": [
        "Usa is Float, is NULL, is lock e is unlock",
        "API_SECRET está bloqueada y auditPassed es TRUE"
      ]
    },
    "13": {
      "title": "Validador de Caja Negra de Vuelo",
      "summary": "Desafío Jefe: Coerciona telemetría en bruto, impone seguridad no nulable, retipa códigos de estado y sella la caja negra.",
      "body": "<p><strong>Escenario Jefe:</strong> Procesa telemetría de aeronave en bruto desde cero:</p>\n      <ul>\n        <li>Parte de las cadenas en bruto <code>rawFlight = \"KR-77\"</code>, <code>rawAlt = \"10400\"</code> y <code>rawClimb = \"250.5\"</code>.</li>\n        <li>Crea una cadena estricta <strong>no nulable</strong> <code>flightCode</code> a partir de <code>rawFlight</code>.</li>\n        <li>Calcula una variable tipada <code>Float</code> llamada <code>targetAltitude</code> igual a la suma numérica de <code>rawAlt</code> y <code>rawClimb</code> (<code>10650.5</code>).</li>\n        <li>Inicia <code>statusReg</code> como un <code>Int</code> tipado igual a <code>1</code>; cuando <code>targetAltitude &gt; 10000</code>, retipa <code>statusReg</code> in situ a un <code>String</code> con el valor <code>\"CRUISE\"</code>.</li>\n        <li>Declara la variable sellada <code>blackboxSeal = \"EMPTY\"</code>, actualízala a <code>\"KR-77@10650.5:CRUISE\"</code> (terminando sellada) e imprímela.</li>\n      </ul>",
      "hint": "Impón ~(String) en flightCode, convierte rawAlt y rawClimb a Float, retipa statusReg con [String] y desbloquea blackboxSeal antes de escribir.",
      "checks": [
        "flightCode es no nulable y equivale a \"KR-77\"",
        "targetAltitude es Float 10650.5 y statusReg fue retipada a String \"CRUISE\"",
        "blackboxSeal equivale a \"KR-77@10650.5:CRUISE\" y está bloqueada",
        "Imprime el resumen sellado de la caja negra"
      ]
    },
    "14": {
      "title": "Aritmética de Reloj y Operadores Compuestos",
      "summary": "Usa división entera, módulo % y actualizaciones compuestas para convertir segundos en bruto en partes de reloj.",
      "body": "<p>La división entera <code>/</code> entre dos <code>Int</code> trunca hacia cero, y <code>%</code> devuelve el resto. Los operadores compuestos (<code>+=</code>, <code>-=</code>, <code>*=</code>, <code>/=</code>, <code>%=</code>) y <code>++</code> / <code>--</code> mutan variables de forma concisa:</p>\n      <pre><code class=\"language-kuroba\">ivar total = 130;\nivar dozens = total / 12;   ~~ 10\nivar leftover = total % 12; ~~ 10</code></pre>\n      <p><strong>Desafío:</strong> Inicializa <code>totalSeconds = 3665</code>, suma una penalización de <code>62</code> segundos, resta <code>1</code> segundo de bonificación (llegando a <code>3726</code>) y luego descompón <code>totalSeconds</code> en las variables enteras <code>hours</code>, <code>minutes</code> (<code>0..59</code>) y <code>seconds</code> (<code>0..59</code>).</p>",
      "hint": "1 hora son 3600 segundos. Extrae hours con / 3600, y luego divide el resto % 3600 en minutos y segundos.",
      "checks": [
        "totalSeconds actualizado a 3726",
        "Descompuesto con precisión: hours == 1, minutes == 2, seconds == 6"
      ]
    },
    "15": {
      "title": "Precedencia Booleana y Reglas de Acceso",
      "summary": "Traduce reglas de autorización reales en lógica booleana precisa.",
      "body": "<p>El NOT lógico <code>!</code> tiene la mayor precedencia, seguido de <code>&amp;&amp;</code> (AND) y luego <code>||</code> (OR). Usa paréntesis siempre que agrupes una condición OR dentro de una regla AND:</p>\n      <pre><code class=\"language-kuroba\">~~ Wrong: a && b || c  means (a && b) || c\n~~ Right: a && (b || c)</code></pre>\n      <p><strong>Desafío:</strong> Implementa <code>canDeploy(ivar testsGreen, ivar isHotfix, ivar hasApproval, ivar freezeActive)</code> devolviendo un <code>Bool</code>:</p>\n      <ul>\n        <li>Cuando <code>freezeActive</code> es verdadero, el despliegue se permite <strong>solo</strong> si tanto <code>isHotfix</code> como <code>hasApproval</code> son verdaderos.</li>\n        <li>En caso contrario, el despliegue requiere que <code>testsGreen</code> sea verdadero Y al menos uno de <code>hasApproval</code> o <code>isHotfix</code>.</li>\n      </ul>",
      "hint": "Gestiona freezeActive primero (devolviendo isHotfix && hasApproval); de lo contrario devuelve testsGreen && (hasApproval || isHotfix).",
      "checks": [
        "Ventana normal: requiere testsGreen y (hasApproval o isHotfix)",
        "Ventana de congelación: bloquea despliegues normales y permite hotfixes aprobados"
      ]
    },
    "16": {
      "title": "Condicionales Multirrama (if / elif / else)",
      "summary": "Ordena con cuidado las comprobaciones de umbrales en cadenas if / elif / else en cascada.",
      "body": "<p>En una cadena <code>if ... elif ... else ... end</code>, Kuroba ejecuta la <strong>primera</strong> rama cuya condición sea verdadera y omite el resto:</p>\n      <pre><code class=\"language-kuroba\">if (ms &lt; 20) then\n    tier = \"Ultra\";\nelif (ms &lt; 60) then\n    tier = \"Good\";\nelse\n    tier = \"Lag\";\nend</code></pre>\n      <p><strong>Desafío:</strong> Implementa <code>shippingFee(ivar weightKg)</code> según esta tabla de tarifas progresivas:</p>\n      <ul>\n        <li><code>weightKg &lt;= 0</code> &rarr; <code>0</code></li>\n        <li><code>0 &lt; weightKg &lt;= 2</code> &rarr; <code>5</code></li>\n        <li><code>2 &lt; weightKg &lt;= 10</code> &rarr; <code>12</code></li>\n        <li>Por encima de <code>10</code> kg &rarr; <code>25</code></li>\n      </ul>",
      "hint": "Comprueba primero los límites superiores más pequeños (<= 0, luego <= 2, luego <= 10 y finalmente else).",
      "checks": [
        "Maneja pesos cero o negativos -> 0",
        "Devuelve 5 para (0..2], 12 para (2..10] y 25 por encima de 10"
      ]
    },
    "17": {
      "title": "Coincidencia de Patrones con switch / case",
      "summary": "Despacha códigos de operación limpiamente con switch y captura entradas desconocidas con el caso por defecto ~.",
      "body": "<p><code>switch</code> evalúa una expresión una sola vez y la compara contra bloques <code>case</code>, recurriendo a <code>case ~ then</code> cuando nada más coincide:</p>\n      <pre><code class=\"language-kuroba\">switch grade then\n    case \"A\" then bonus = 100; break; end\n    case \"B\" then bonus = 50; break; end\n    case ~ then bonus = 0; end\nend</code></pre>\n      <p><strong>Desafío:</strong> Escribe una función <code>execOpcode(ivar op, ivar a, ivar b)</code> usando un bloque <code>switch</code> sobre <code>op</code>:</p>\n      <ul>\n        <li><code>\"ADD\"</code> &rarr; <code>a + b</code></li>\n        <li><code>\"SUB\"</code> &rarr; <code>a - b</code></li>\n        <li><code>\"MUL\"</code> &rarr; <code>a * b</code></li>\n        <li>Cualquier otro código de operación &rarr; <code>-1</code></li>\n      </ul>",
      "hint": "Compara cada cadena de código de operación dentro de switch op then, y usa case ~ then para códigos desconocidos.",
      "checks": [
        "Usa switch y el caso por defecto case ~",
        "Evalúa ADD, SUB, MUL y códigos de operación desconocidos con precisión"
      ]
    },
    "18": {
      "title": "switch multivalor y comodines parciales",
      "summary": "Compara múltiples coordenadas a la vez con switch x, y, comodines parciales ~ y el respaldo universal case ~.",
      "body": "<p>Un solo bloque <code>switch</code> puede comparar hasta <strong>16 valores separados por comas</strong>. Usa <code>~</code> en cualquier posición como comodín parcial (valor ignorado) y un <code>case ~ then</code> solo como respaldo universal:</p>\n      <pre><code class=\"language-kuroba\">switch x, y then\n    case 0, 0 then return \"origin\"; end\n    case 0, ~ then return \"y-axis\"; end\n    case ~, 0 then return \"x-axis\"; end\n    case ~ then return \"other\"; end\nend</code></pre>\n      <p><strong>Desafío:</strong> Escribe una función <code>classifyPoint(x, y)</code> usando <code>switch x, y</code> que devuelva:</p>\n      <ul>\n        <li><code>\"origin\"</code> cuando <code>x == 0</code> y <code>y == 0</code>,</li>\n        <li><code>\"y-axis\"</code> cuando <code>x == 0</code> y <code>y</code> es cualquier otro valor,</li>\n        <li><code>\"x-axis\"</code> cuando <code>y == 0</code> y <code>x</code> es cualquier otro valor,</li>\n        <li><code>\"field\"</code> para todos los demás puntos mediante <code>case ~ then</code>.</li>\n      </ul>",
      "hint": "Usa switch x, y then con case 0, 0, case 0, ~, case ~, 0 y case ~ then.",
      "checks": [
        "Usa switch multivalor con comodines parciales ~",
        "Clasifica correctamente (0,0), (0,5), (3,0) y (4,7)"
      ]
    },
    "19": {
      "title": "Convergencia Iterativa (while y do ... while)",
      "summary": "Simula procesos paso a paso cuyo número de iteraciones no se conoce de antemano.",
      "body": "<p>Usa <code>while (cond) then ... end</code> cuando un bucle pueda ejecutarse cero o más veces, y <code>do then ... while (cond);</code> cuando el cuerpo deba ejecutarse al menos una vez:</p>\n      <pre><code class=\"language-kuroba\">ivar n = 100;\nwhile (n &gt; 1) then\n    n /= 2;\nend</code></pre>\n      <p><strong>Desafío:</strong> Implementa el contador de pasos de Collatz <code>collatzSteps(ivar n)</code>: mientras <code>n &gt; 1</code>, divide el <code>n</code> par entre <code>2</code> o reemplaza el <code>n</code> impar por <code>n * 3 + 1</code>. Devuelve cuántos pasos se necesitaron para llegar a <code>1</code> (<code>1</code> toma <code>0</code> pasos; <code>6</code> toma <code>8</code> pasos).</p>",
      "hint": "Comprueba la paridad con n % 2 == 0 dentro de un bucle while (n > 1) e incrementa un contador de pasos en cada iteración.",
      "checks": [
        "collatzSteps(1) == 0, collatzSteps(6) == 8, collatzSteps(27) == 111"
      ]
    },
    "20": {
      "title": "Control de Bucles con for, skip y break",
      "summary": "Filtra secuencias ruidosas limpiamente con skip; y detén la ejecución ante umbrales de emergencia con break;.",
      "body": "<p>Dentro de los bucles <code>for</code> y <code>while</code>, <code>skip;</code> avanza inmediatamente a la siguiente iteración, mientras que <code>break;</code> sale del bucle por completo:</p>\n      <pre><code class=\"language-kuroba\">for (ivar i = 0; i &lt; 10; i++) then\n    if (i == 4) then skip; end\n    if (i == 8) then break; end\nend</code></pre>\n      <p><strong>Desafío:</strong> Escribe <code>scanReactor(ivar limit)</code> recorriendo enteros <code>tick</code> desde <code>1</code> hasta <code>limit</code> (inclusive) acumulando en <code>energy = 0</code>:</p>\n      <ul>\n        <li>Omite los ticks de calibración divisibles por <code>4</code> mediante <code>skip;</code>.</li>\n        <li>Suma <code>tick * 5</code> a <code>energy</code> en los ticks válidos.</li>\n        <li>En cuanto <code>energy</code> supere estrictamente <code>100</code>, detente de inmediato con <code>break;</code> y devuelve <code>energy</code>.</li>\n      </ul>",
      "hint": "Comprueba primero la divisibilidad por 4 (skip;), luego suma tick * 5 a energy y comprueba si energy > 100 para hacer break;.",
      "checks": [
        "Usa for, skip; y break;",
        "scanReactor(5) == 55 y scanReactor(20) se detiene antes en 120"
      ]
    },
    "21": {
      "title": "Puntuador de Oleadas de Mazmorra",
      "summary": "Desafío Jefe: Combina bucles, coincidencia de patrones, skip y terminación temprana.",
      "body": "<p><strong>Escenario Jefe:</strong> Implementa <code>scoreDungeon(ivar waves, ivar cursedWave)</code> simulando las oleadas desde <code>1</code> hasta <code>waves</code>:</p>\n      <ul>\n        <li>Comienza con <code>hp = 100</code> y <code>gold = 0</code>.</li>\n        <li>Si el número de oleada actual es igual a <code>cursedWave</code>, ¡omite esa oleada por completo!</li>\n        <li>Clasifica la oleada según <code>w % 4</code> usando <code>switch</code>:\n          <ul>\n            <li><code>0</code> (Oleada jefe): cuesta <code>35</code> de HP y otorga <code>50</code> de oro.</li>\n            <li><code>2</code> (Oleada trampa): cuesta <code>20</code> de HP y otorga <code>10</code> de oro.</li>\n            <li>Todas las demás oleadas: cuestan <code>5</code> de HP y otorgan <code>15</code> de oro.</li>\n          </ul>\n        </li>\n        <li>Si <code>hp &lt;= 0</code> tras recibir el daño de la oleada, sal del bucle inmediatamente sin otorgar el oro de esa oleada y devuelve el <code>gold</code> ganado hasta entonces.</li>\n      </ul>",
      "hint": "Resta el daño de la oleada a hp y comprueba hp <= 0 para hacer break ANTES de sumar la recompensa de oro de esa oleada.",
      "checks": [
        "Usa switch / case ~ y skip",
        "Sobrevive a 8 oleadas al omitir la oleada 4 -> 130 de oro",
        "Se detiene antes de otorgar oro en la oleada fatal (12 oleadas, sin omisión -> 130 de oro)"
      ]
    },
    "22": {
      "title": "Listas Dinámicas",
      "summary": "Manipula arreglos indexados desde 0 con .push(), .pop(), .peek() y .count().",
      "body": "<p>Las listas crecen y se reducen dinámicamente:</p>\n      <pre><code class=\"language-kuroba\">ivar bag = [\"Torch\", \"Rope\"];\nbag.push(\"Key\");       ~~ Appends at end\nivar top = bag.peek(); ~~ Reads \"Key\" without removing\nivar out = bag.pop();  ~~ Removes and returns \"Key\"</code></pre>\n      <p><strong>Desafío:</strong> Escribe <code>rotateLeft(ivar items)</code>: si <code>items</code> tiene 2 o más elementos, elimina el primer elemento (<code>items.pop(0)</code>) y añádelo al final, devolviendo <code>items</code>. Luego crea <code>belt = [\"Sword\", \"Potion\", \"Bomb\", \"Map\"]</code> y llama a <code>rotateLeft(belt)</code>.</p>",
      "hint": "Comprueba items.count() >= 2, luego extrae el índice 0 con items.pop(0) y añádelo al final con items.push(...).",
      "checks": [
        "Rota belt -> [\"Potion\", \"Bomb\", \"Map\", \"Sword\"]",
        "Maneja con seguridad listas vacías y de un solo elemento sin fallar"
      ]
    },
    "23": {
      "title": "Pilas LIFO vs. Colas FIFO",
      "summary": "Elige contratos ~Stack vs ~Queue para controlar el orden de extracción en .pop() y .peek().",
      "body": "<p>Declarar una colección como <code>ivar~Stack</code> extrae desde el <strong>final</strong> (Último en Entrar, Primero en Salir), mientras que <code>ivar~Queue</code> extrae desde el <strong>principio</strong> (Primero en Entrar, Primero en Salir):</p>\n      <pre><code class=\"language-kuroba\">ivar~Stack s = [1, 2, 3];\ns.pop(); ~~ 3\n\nivar~Queue q = [1, 2, 3];\nq.pop(); ~~ 1</code></pre>\n      <p><strong>Desafío:</strong> Construye una cola de impresión e historial de deshacer:</p>\n      <ul>\n        <li>Declara una cola FIFO <code>spooler</code> con <code>[\"Spec.pdf\", \"Diagram.png\", \"Invoice.txt\"]</code> y una pila LIFO vacía <code>undoStack</code>.</li>\n        <li>Extrae el primer trabajo de <code>spooler</code> en <code>firstPrinted</code> y apílalo en <code>undoStack</code>.</li>\n        <li>Extrae el segundo trabajo de <code>spooler</code> y apílalo en <code>undoStack</code>.</li>\n        <li>Deshaz el trabajo completado más reciente extrayendo de <code>undoStack</code> en <code>lastUndone</code>.</li>\n      </ul>",
      "hint": "Usa ~Queue para spooler (FIFO) y ~Stack para undoStack (LIFO).",
      "checks": [
        "firstPrinted == \"Spec.pdf\" y spooler.peek() == \"Invoice.txt\"",
        "lastUndone == \"Diagram.png\" y undoStack aún conserva \"Spec.pdf\""
      ]
    },
    "24": {
      "title": "Tablas Asociativas y Claves Dinámicas",
      "summary": "Cuenta frecuencias y construye mapas de búsqueda usando literales Table e indexación con corchetes [key].",
      "body": "<p>Las tablas almacenan pares clave-valor. Usa <code>tbl.field</code> cuando la clave es un identificador conocido, y <code>tbl[keyExpr]</code> cuando la clave proviene de una variable. Leer una clave inexistente devuelve <code>NULL</code>:</p>\n      <pre><code class=\"language-kuroba\">ivar counts = {};\nivar word = \"oak\";\nif (counts[word] is NULL) then\n    counts[word] = 1;\nelse\n    counts[word] += 1;\nend</code></pre>\n      <p><strong>Desafío:</strong> Escribe <code>tallyVotes(ivar ballots)</code> devolviendo una <code>Table</code> de frecuencias que asocie cada nombre de candidato con su conteo de votos. Luego guarda <code>tallyVotes([\"Aoi\", \"Kenji\", \"Aoi\", \"Ren\", \"Aoi\", \"Kenji\"])</code> en <code>tally</code>.</p>",
      "hint": "Recorre ballots; si res[name] is NULL inicialízalo en 1, de lo contrario incrementa res[name] += 1.",
      "checks": [
        "Devuelve una Table de frecuencias precisa entre candidatos",
        "Funciona con listas de entrada arbitrarias"
      ]
    },
    "25": {
      "title": "Iteración Unificada (for ... in)",
      "summary": "Recorre listas indexadas y tablas clave-valor limpiamente con bucles for-in de 1 y 2 variables.",
      "body": "<p><code>for (... in ...)</code> funciona de manera uniforme sobre listas y tablas:</p>\n      <pre><code class=\"language-kuroba\">for (ivar idx, val in myList) then ... end\nfor (ivar key, val in myTable) then ... end</code></pre>\n      <p><strong>Desafío:</strong> Declara <code>stock = { potion: 4, elixir: 0, arrow: 20, brokenShard: 3, map: 0 }</code> y <code>unitPrices = { potion: 25, elixir: 100, arrow: 2, map: 15 }</code>. Itera sobre <code>stock</code> usando un bucle clave-valor <code>for ... in</code> para calcular:</p>\n      <ul>\n        <li><code>inventoryValue</code>: valor total en oro (<code>qty * price</code>, tratando los precios faltantes como <code>0</code>).</li>\n        <li><code>outOfStockCount</code>: cuántas entradas en <code>stock</code> tienen cantidad <code>0</code>.</li>\n      </ul>",
      "hint": "Itera con for (ivar item, qty in stock) then: cuenta cuando qty == 0 y comprueba !(unitPrices[item] is NULL) antes de multiplicar qty * unitPrices[item].",
      "checks": [
        "Usa un bucle clave-valor for (... in ...)",
        "inventoryValue == 140 y outOfStockCount == 2"
      ]
    },
    "26": {
      "title": "Estructuras Anidadas e Inversión In Situ",
      "summary": "Invierte una lista in situ con <-> y actualiza celdas profundamente anidadas en matrices/tablas.",
      "body": "<p>Los subíndices encadenados como <code>grid[r][c]</code> o <code>squad[i].stats.atk</code> pueden leerse y mutarse directamente. Al intercambiar posiciones indexadas con <code>&lt;-&gt;</code>, usa variables de índice simples como <code>arr[left] &lt;-&gt; arr[right];</code>:</p>\n      <pre><code class=\"language-kuroba\">ivar i = 0;\nivar j = 2;\nrow[i] &lt;-&gt; row[j];</code></pre>\n      <p><strong>Desafío:</strong></p>\n      <ul>\n        <li>Crea una matriz 3x3 <code>board = [[1, 0, 1], [0, 0, 0], [1, 0, 1]]</code> y muta su celda central a <code>9</code>.</li>\n        <li>Escribe <code>reverseInPlace(ivar list)</code> invirtiendo cualquier <code>List</code> in situ usando <code>&lt;-&gt;</code> (devolviendo la misma instancia de la lista).</li>\n      </ul>",
      "hint": "Usa dos punteros left = 0 y right = list.count() - 1; mientras left < right, intercambia list[left] <-> list[right] y avanza ambos punteros.",
      "checks": [
        "Usa <-> para intercambiar elementos de la lista in situ",
        "La celda central de board es 9",
        "reverseInPlace muta la misma instancia de List con precisión"
      ]
    },
    "27": {
      "title": "Cola de emparejamiento y clasificación de escuadrones",
      "summary": "Desafío de jefe: Extrae jugadores de una cola FIFO, calcula las puntuaciones de escuadrón y ordénalos de forma descendente.",
      "body": "<p><strong>Escenario de jefe:</strong> Seis jugadores esperan en una cola FIFO de emparejamiento <code>lobby</code>: <code>Kenji (1200)</code>, <code>Aoi (1350)</code>, <code>Ren (1600)</code>, <code>Sora (1500)</code>, <code>Mika (1100)</code>, <code>Taro (1750)</code> (cada entrada como <code>{ name, mmr }</code>):</p>\n      <ol>\n        <li>Vacía <code>lobby</code> de dos en dos jugadores en <code>teams</code>, añadiendo <code>{ label: ~\"{p1.name}&amp;{p2.name}\", rating: p1.mmr + p2.mmr }</code>.</li>\n        <li>Ordena <code>teams</code> en orden <strong>descendente</strong> por <code>rating</code> in situ usando <code>&lt;-&gt;</code> (recuerda guardar variables de índice como <code>ivar next = j + 1;</code> antes de indexar dentro de <code>&lt;-&gt;</code>).</li>\n        <li>Imprime el <code>label</code> del dúo clasificado en el puesto #1.</li>\n      </ol>",
      "hint": "Mientras lobby.count() >= 2, extrae dos jugadores y añade la tabla de su dúo a teams. Luego ordena teams de forma descendente con bucles anidados y teams[j] <-> teams[next].",
      "checks": [
        "lobby se vació por completo y se formaron 3 equipos",
        "teams está ordenado de forma descendente: Ren&Sora (3100), Mika&Taro (2850), Kenji&Aoi (2550)",
        "Imprime el dúo clasificado #1 \"Ren&Sora\""
      ]
    },
    "28": {
      "title": "Recuperación ante fallos con try / catch",
      "summary": "Mantén activos los pipelines por lotes cuando registros individuales provocan fallos en tiempo de ejecución.",
      "body": "<p>Los errores en tiempo de ejecución en Kuroba pueden interceptarse con <code>try ... catch (ivar err) then ... end</code>, donde <code>err</code> es una <code>Table</code> que contiene <code>eName</code> (clase de error) y <code>eContext</code> (mensaje de diagnóstico):</p>\n      <pre><code class=\"language-kuroba\">try\n    ivar v = myList[999];\ncatch (ivar err) then\n    pasteLn(~\"Caught {err.eName}\"); ~~ Caught IndexError\nend</code></pre>\n      <p><strong>Desafío:</strong> Declara una lista vacía <code>faultLog</code> y escribe <code>batchAverage(ivar batches)</code> donde cada elemento es <code>{ sum, count }</code>. Suma <code>b.sum / b.count</code> en todos los lotes válidos; cada vez que un lote divida por cero, captura el error, añade <code>err.eName</code> a <code>faultLog</code> ¡y continúa! Ejecútalo sobre <code>[{ sum: 100, count: 4 }, { sum: 50, count: 0 }, { sum: 90, count: 3 }, { sum: 10, count: 0 }]</code> y guarda el resultado en <code>totalAvg</code>.</p>",
      "hint": "Coloca try / catch DENTRO del bucle sobre batches para que un elemento fallido no aborte los elementos restantes.",
      "checks": [
        "totalAvg suma los lotes válidos (25 + 30 = 55)",
        "faultLog registró ambos fallos \"MathError\""
      ]
    },
    "29": {
      "title": "Limpieza garantizada con finally",
      "summary": "Asegura que los mutex y contadores siempre se restauren incluso cuando una operación falla.",
      "body": "<p>Un bloque <code>finally</code> se ejecuta tanto si el cuerpo de <code>try</code> termina normalmente como si lanza una excepción:</p>\n      <pre><code class=\"language-kuroba\">try\n    riskyCall();\ncatch (ivar e) then\n    handle(e);\nfinally\n    cleanup(); ~~ Always runs\nend</code></pre>\n      <p><strong>Desafío:</strong> Declara las variables globales <code>mutexHeld = FALSE</code> y <code>completedRuns = 0</code>, y escribe <code>withLock(ivar divisor)</code> usando <code>try / catch / finally</code>:</p>\n      <ul>\n        <li>Establece <code>mutexHeld = TRUE</code> al entrar y calcula <code>120 / divisor</code> (devolviendo <code>0</code> si se captura un error).</li>\n        <li>En <code>finally</code>, restablece siempre <code>mutexHeld = FALSE</code> e incrementa <code>completedRuns++</code>.</li>\n        <li>Llama a <code>withLock(4)</code> y <code>withLock(0)</code> al final de tu script.</li>\n      </ul>",
      "hint": "Guarda el resultado en una variable local dentro de try/catch, restablece mutexHeld e incrementa completedRuns en finally, y devuelve el resultado después de end.",
      "checks": [
        "Usa try, catch y finally",
        "withLock(4) == 30, withLock(0) == 0, y mutexHeld siempre queda liberado"
      ]
    },
    "30": {
      "title": "Validación de dominio con throw",
      "summary": "Rechaza entradas inválidas con mensajes descriptivos de throw antes de que el estado pueda corromperse.",
      "body": "<p><code>throw &lt;expr&gt;;</code> lanza una excepción de usuario cuyo mensaje llega a <code>err.eContext</code>:</p>\n      <pre><code class=\"language-kuroba\">if (port &lt; 1 || port &gt; 65535) then\n    throw \"Port out of range\";\nend</code></pre>\n      <p><strong>Desafío:</strong> Implementa <code>registerUser(ivar username, ivar age)</code>:</p>\n      <ul>\n        <li>Si <code>username</code> es <code>NULL</code> o <code>\"\"</code>, lanza <code>\"Missing username\"</code>.</li>\n        <li>Si <code>age &lt; 13</code>, lanza <code>\"Underage\"</code>.</li>\n        <li>De lo contrario, devuelve <code>{ user: username, age: age, verified: TRUE }</code>.</li>\n      </ul>",
      "hint": "Comprueba primero (username is NULL) || username == \"\", y luego comprueba age < 13.",
      "checks": [
        "Las entradas válidas devuelven { user, age, verified: TRUE }",
        "Lanza los mensajes exactos con username NULL/vacío y age < 13"
      ]
    },
    "31": {
      "title": "Bóveda de depósito atómica",
      "summary": "Desafío de jefe: Protege un saldo de depósito sellado con reversión segura y registro de auditoría.",
      "body": "<p><strong>Escenario de jefe:</strong> Declara la variable sellada <code>escrowVault = 1000</code> y la lista vacía <code>txHistory</code>, y luego construye <code>settleEscrow(ivar amount, ivar feeDivisor)</code>:</p>\n      <ul>\n        <li>Dentro de <code>try</code>: si <code>amount &lt;= 0</code> lanza <code>\"Invalid escrow\"</code>; calcula el entero <code>fee = amount / feeDivisor</code>; si <code>amount + fee &gt; escrowVault</code> lanza <code>\"Escrow depleted\"</code>.</li>\n        <li>Cuando sea válido, desbloquea y descuenta <code>amount + fee</code> de <code>escrowVault</code>, y añade <code>\"OK\"</code> a <code>txHistory</code>; ante cualquier error en <code>catch</code>, añade <code>err.eName</code> a <code>txHistory</code> sin alterar <code>escrowVault</code>.</li>\n        <li>En <code>finally</code>, asegúrate siempre de que <code>escrowVault</code> quede bloqueada.</li>\n        <li>Ejecuta cuatro llamadas: <code>(200, 10)</code>, <code>(100, 0)</code>, <code>(900, 10)</code> y <code>(-5, 2)</code>.</li>\n      </ul>",
      "hint": "Calcula fee y valida la suficiencia ANTES de desbloquear escrowVault, y llama a escrowVault.lock; dentro de finally.",
      "checks": [
        "escrowVault es igual a 780 y permanece sellada",
        "txHistory registró [\"OK\", \"MathError\", \"Exception\", \"Exception\"]"
      ]
    },
    "32": {
      "title": "Firmas tipadas y argumentos por defecto",
      "summary": "Diseña funciones flexibles con parámetros convertidos y valores por defecto sensatos.",
      "body": "<p>Las funciones con nombre usan <code>function name(...) then ... end</code>. Los parámetros aceptan contratos de tipo (<code>ivar~Int</code>) y literales opcionales por defecto:</p>\n      <pre><code class=\"language-kuroba\">function padScore(ivar~String label, ivar~Int pts = 100) then\n    return ~\"{label}:{pts}\";\nend</code></pre>\n      <p><strong>Desafío:</strong> Escribe <code>craftPotion(herb, potency, multiplier)</code>:</p>\n      <ul>\n        <li><code>herb</code> debe ser un <code>String</code> <strong>no nulo</strong>.</li>\n        <li><code>potency</code> y <code>multiplier</code> convierten las entradas a <code>Int</code> y tienen por defecto <code>25</code> y <code>1</code>.</li>\n        <li>Devuelve <code>~\"{herb}+{potency * multiplier}\"</code>.</li>\n      </ul>",
      "hint": "Usa ~(String) no nulo en el primer parámetro y ~Int con valores por defecto = en el segundo y el tercero.",
      "checks": [
        "Admite 1, 2 o 3 argumentos y convierte cadenas numéricas",
        "Rechaza NULL para el parámetro no nulo herb"
      ]
    },
    "33": {
      "title": "Lambdas con tilde y clausuras léxicas",
      "summary": "Construye fábricas de funciones con estado usando clausuras anónimas function ~(...).",
      "body": "<p>Las lambdas anónimas usan <code>function ~(...) then ... end</code> y capturan las variables locales circundantes en un entorno de clausura privado:</p>\n      <pre><code class=\"language-kuroba\">function makeScaler(ivar k) then\n    return function ~(ivar x) then return x * k; end;\nend</code></pre>\n      <p><strong>Desafío:</strong> Escribe <code>makeRateLimiter(ivar maxCalls)</code> que devuelva una lambda de 0 argumentos que retorne <code>TRUE</code> durante sus primeras <code>maxCalls</code> invocaciones y <code>FALSE</code> a partir de entonces, con estado aislado por cada limitador.</p>",
      "hint": "Mantén un contador local remaining dentro de makeRateLimiter; dentro de la lambda devuelta, decreméntalo mientras sea > 0.",
      "checks": [
        "Usa la sintaxis de lambda con tilde",
        "Aplica cuotas de llamadas independientes por cada instancia de clausura"
      ]
    },
    "34": {
      "title": "Coerción de funciones de primera clase",
      "summary": "Normaliza valores estáticos y callbacks dinámicos en proveedores invocables uniformes de 0 argumentos.",
      "body": "<p>Cuando se asigna un valor a <code>ivar~Function</code> (o se convierte con <code>[Function]expr</code>), las funciones existentes permanecen tal cual mientras que cualquier valor que no sea función se envuelve automáticamente en una <strong>función getter de 0 argumentos</strong> que devuelve ese valor.</p>\n      <pre><code class=\"language-kuroba\">ivar~Function src = 500; ~~ Becomes function ~() -> 500\npasteLn(src());          ~~ 500</code></pre>\n      <p><strong>Desafío:</strong> Escribe <code>readConfig(source, fallback)</code> donde ambos parámetros acepten <em>tanto</em> una función de 0 argumentos como un valor directo (con <code>fallback</code> por defecto en <code>\"DEFAULT\"</code>). Invoca <code>source()</code>; si devuelve <code>NULL</code>, devuelve <code>fallback()</code> en su lugar.</p>",
      "hint": "Anota ambos parámetros con ~Function para que dentro del cuerpo de la función tanto source() como fallback() sean invocables con garantía.",
      "checks": [
        "Funciona sin problemas con literales directos, lambdas y respaldos NULL"
      ]
    },
    "35": {
      "title": "Semántica de funciones nulas",
      "summary": "Detecta callbacks sin efecto de forma limpia usando las reglas unificadas de funciones nulas de Kuroba.",
      "body": "<p>Cualquier función de <strong>0 argumentos</strong> que no devuelva ningún valor (cuerpo vacío, <code>return;</code>, <code>return NULL;</code> o <code>ivar~Function cb = NULL;</code>) evalúa a <code>TRUE</code> tanto en <code>cb is NULL</code> como en <code>cb == NULL</code>, ¡sin dejar de satisfacer <code>cb is Function</code>!</p>\n      <pre><code class=\"language-kuroba\">function emptyHook() then end\npasteLn(emptyHook is Function); ~~ TRUE\npasteLn(emptyHook is NULL);     ~~ TRUE</code></pre>\n      <p><strong>Desafío:</strong> Escribe <code>countActiveHooks(ivar hooks)</code> que reciba una <code>List</code> de valores mixtos y devuelva cuántas entradas son <strong>Functions invocables que NO sean funciones nulas</strong>.</p>",
      "hint": "Para cada elemento h en hooks, comprueba tanto (h is Function) como !(h is NULL).",
      "checks": [
        "Distingue callbacks activos de NULL, funciones sin efecto de 0 argumentos y valores no función"
      ]
    },
    "36": {
      "title": "Protección de lambdas con iconst e isealed",
      "summary": "Protege referencias críticas a funciones frente a reemplazos no autorizados.",
      "body": "<p>Las funciones con nombre son siempre mutables (<code>function f()</code>), por lo que cuando un callback de API debe ser inmutable o requerir autorización explícita para cambiar, vincula una lambda con tilde a <code>iconst</code> o <code>isealed</code>:</p>\n      <pre><code class=\"language-kuroba\">iconst~Function verifySig = function ~(ivar s) then return s != \"\"; end;\nisealed~Function router = function ~() then return \"v1\"; end;</code></pre>\n      <p><strong>Desafío:</strong> Declara dos enlaces de lambda:</p>\n      <ul>\n        <li><code>coreChecksum</code>: una lambda <strong>inmutable</strong> que toma <code>(a, b)</code> y devuelve <code>a * 31 + b</code>.</li>\n        <li><code>pricingRule</code>: una lambda <strong>sellada</strong> que inicialmente devuelve <code>p</code> sin cambios, luego se autoriza y rota una vez para que <code>pricingRule(p)</code> devuelva <code>p - 10</code> (¡terminando sellada!).</li>\n      </ul>",
      "hint": "Usa iconst~Function para coreChecksum e isealed~Function para pricingRule, luego desbloquea pricingRule antes de reemplazarla.",
      "checks": [
        "coreChecksum está bloqueada permanentemente y calcula a * 31 + b",
        "pricingRule(50) == 40 y queda sellada de nuevo"
      ]
    },
    "37": {
      "title": "Intercepción en tiempo de ejecución (hook y orig)",
      "summary": "Envuelve una función existente de forma no invasiva para acotar entradas y auditar resultados mediante orig(...).",
      "body": "<p><code>hook target(...) then ... end</code> intercepta llamadas a una función existente sin tocar su código fuente. Dentro del cuerpo del hook, <code>orig(...)</code> invoca la implementación anterior:</p>\n      <pre><code class=\"language-kuroba\">hook sendPacket(ivar payload) then\n    if (payload == \"\") then return FALSE; end\n    return orig(payload);\nend</code></pre>\n      <p><strong>Desafío:</strong> Primero define una función normal <code>computeBonus(ivar level)</code> que devuelva <code>level * 10</code>. Luego adjunta un <code>hook</code> a <code>computeBonus</code> que acote <code>level</code> al rango <code>[0, 10]</code> antes de delegar en <code>orig(level)</code>, ¡y sume un <code>+5</code> fijo al resultado!</p>",
      "hint": "Ajusta level dentro de hook computeBonus(ivar level) y luego devuelve orig(level) + 5;.",
      "checks": [
        "Define computeBonus devolviendo level * 10 y la envuelve con hook + orig(...)",
        "Acota las entradas y suma +5: (-3 -> 5, 4 -> 45, 99 -> 105)"
      ]
    },
    "38": {
      "title": "Concurrencia cooperativa (async, await, yield)",
      "summary": "Lanza fibras concurrentes con async function, intercala la ejecución con yield y espera resultados con await.",
      "body": "<p>Anteponer <code>async</code> a una función hace que al llamarla devuelva una <code>Task</code> programada en el bucle de eventos cooperativo de Kuroba:</p>\n      <ul>\n        <li><code>yield;</code> pausa la fibra actual y cede el control a la siguiente tarea lista.</li>\n        <li><code>await task</code> espera a que una <code>Task</code> termine y devuelve su valor — o relanza su error dentro de <code>try / catch</code>.</li>\n      </ul>\n      <pre><code class=\"language-kuroba\">async function compute(ivar n) then\n    yield;\n    return n * 2;\nend\nivar t = compute(21); ~~ t is Task\nivar res = await t;   ~~ 42</code></pre>\n      <p><strong>Desafío:</strong></p>\n      <ol>\n        <li>Declara una lista global <code>ivar~List trace = [];</code>.</li>\n        <li>Escribe una <code>async function pulse(ivar tag)</code> que añada <code>~\"{tag}1\"</code> a <code>trace</code>, llame a <code>yield;</code>, añada <code>~\"{tag}2\"</code> a <code>trace</code> y devuelva <code>tag</code>.</li>\n        <li>Escribe una <code>async function runPair()</code> que lance <code>pulse(\"A\")</code> y <code>pulse(\"B\")</code> de forma concurrente, espere ambas con <code>await</code> y devuelva <code>~\"{rA}+{rB}\"</code>.</li>\n      </ol>",
      "hint": "Inicia ambas tareas antes de usar await: ivar tA = pulse(\"A\"); ivar tB = pulse(\"B\"); y luego ivar rA = await tA; ivar rB = await tB;.",
      "checks": [
        "Usa async function, yield y await",
        "Intercala A y B cooperativamente en trace y devuelve \"A+B\""
      ]
    },
    "39": {
      "title": "Pasarela de webhooks autenticada",
      "summary": "Desafío de jefe: Combina coerción ~Function, lambdas selladas y hooks en tiempo de ejecución.",
      "body": "<p><strong>Escenario de jefe:</strong> Construye un pipeline de pasarela API:</p>\n      <ol>\n        <li>Declara <code>deniedCount = 0</code> y una variable <code>Function</code> convertida <code>secretProvider</code> inicializada a partir de <code>\"KEY-9\"</code>.</li>\n        <li>Declara una lambda sellada <code>handleRequest(token, amount)</code> que devuelva <code>amount * 2</code> si <code>token == secretProvider()</code>, o <code>-1</code> en caso contrario.</li>\n        <li>Desbloquea <code>handleRequest</code> y adjunta un <code>hook</code> que delegue en <code>orig(token, amount)</code>, incremente <code>deniedCount</code> cada vez que el resultado sea <code>-1</code> y devuelva el resultado (¡dejando <code>handleRequest</code> sellada de nuevo!).</li>\n      </ol>",
      "hint": "Usa ivar~Function para secretProvider, isealed~Function para handleRequest y desbloquea handleRequest justo antes de enganchar el hook.",
      "checks": [
        "secretProvider es una Function de 0 argumentos que devuelve \"KEY-9\"",
        "handleRequest queda sellada de nuevo tras el hook",
        "Procesa tokens válidos e incrementa deniedCount con tokens inválidos"
      ]
    },
    "40": {
      "title": "Clases y constructores al estilo C#",
      "summary": "Modela objetos con estado mediante campos tipados, referencias this e instanciación sin new.",
      "body": "<p>Un constructor de clase tiene exactamente el mismo nombre que su clase y se invoca directamente sin <code>new</code>:</p>\n      <pre><code class=\"language-kuroba\">class Timer then\n    public ivar~Int remaining = 0;\n    function Timer(ivar~Int sec) then\n        this.remaining = sec;\n    end\nend\nivar t = Timer(60);</code></pre>\n      <p><strong>Desafío:</strong> Implementa <code>class Wallet</code>:</p>\n      <ul>\n        <li>Campos públicos tipados <code>owner</code> (<code>String</code>) y <code>credits</code> (<code>Int</code>) inicializados por el constructor <code>Wallet(owner, credits)</code>.</li>\n        <li>Método <code>transferTo(otherWallet, amount)</code>: si <code>amount &gt; 0 &amp;&amp; this.credits &gt;= amount</code>, mueve <code>amount</code> a <code>otherWallet.credits</code> y devuelve <code>TRUE</code>; de lo contrario deja los saldos intactos y devuelve <code>FALSE</code>.</li>\n      </ul>",
      "hint": "Dentro de transferTo, modifica tanto this.credits -= amount como otherWallet.credits += amount cuando sea válido.",
      "checks": [
        "Transfiere importes válidos y rechaza descubiertos o importes no positivos"
      ]
    },
    "41": {
      "title": "Visibilidad y límites de herencia",
      "summary": "Elige entre public, protected, private, isolated y exclusive para imponer contratos de acceso exactos.",
      "body": "<p>Cada modificador de visibilidad controla <strong>quién puede leer/escribir</strong> Y <strong>si las subclases heredan el campo</strong>:</p>\n      <ul>\n        <li><code>public</code>: Externo + subclases.</li>\n        <li><code>protected</code>: Oculto externamente, heredado y legible en subclases.</li>\n        <li><code>private</code>: Legible solo dentro de la propia clase que lo declara.</li>\n        <li><code>isolated</code>: Privado Y omitido de las instancias hijas.</li>\n        <li><code>exclusive</code>: Público en instancias de la clase declarante, pero omitido de las instancias hijas.</li>\n      </ul>\n      <p><strong>Desafío:</strong> Construye <code>class Account</code> y la subclase <code>class VipAccount from Account</code>:</p>\n      <ul>\n        <li><code>Account</code> tiene <code>id = \"ACC-1\"</code> (accesible externamente), <code>tierMultiplier = 3</code> (oculto externamente, legible por subclases), <code>_masterSalt = \"s3cr3t\"</code> (estrictamente privado en <code>Account</code>) y el método <code>checkSalt(s)</code> que devuelve <code>s == this._masterSalt</code>.</li>\n        <li><code>VipAccount</code> añade el método <code>calcBonus(pts)</code> que devuelve <code>pts * this.tierMultiplier</code>.</li>\n      </ul>",
      "hint": "Usa public para id, protected para tierMultiplier y private para _masterSalt.",
      "checks": [
        "id es público y VipAccount.calcBonus(10) == 30 mediante tierMultiplier protegido",
        "El acceso externo a tierMultiplier y _masterSalt es rechazado"
      ]
    },
    "42": {
      "title": "Estado compartido de clase y fábricas",
      "summary": "Lleva registros globales de instancias y utilidades estáticas en la propia clase con shared.",
      "body": "<p>Los miembros <code>shared</code> viven en el objeto de la clase (<code>ClassName.member</code>) en lugar de en las tablas de cada instancia:</p>\n      <pre><code class=\"language-kuroba\">class Ticket then\n    shared ivar nextNum = 100;\nend</code></pre>\n      <p><strong>Desafío:</strong> Implementa <code>class ConnectionPool</code>:</p>\n      <ul>\n        <li><code>shared ivar~Int activeCount = 0;</code> y <code>shared iconst~Int MAX_POOL = 2;</code>.</li>\n        <li>Constructor <code>ConnectionPool()</code>: si <code>activeCount &gt;= MAX_POOL</code> lanza <code>\"Pool exhausted\"</code>; de lo contrario incrementa <code>activeCount</code> y establece <code>this.open = TRUE</code>.</li>\n        <li>Método <code>close()</code>: si <code>this.open</code> es verdadero, establece <code>this.open = FALSE</code> y decrementa <code>activeCount</code> (¡cerrar dos veces debe ser una operación inocua!).</li>\n      </ul>",
      "hint": "Protege close() con if (this.open) then ... end para que llamar a close() dos veces no decremente activeCount dos veces.",
      "checks": [
        "Permite 2 conexiones activas y lanza \"Pool exhausted\" en la 3.ª"
      ]
    },
    "43": {
      "title": "Propiedades calculadas y validadas (get / set)",
      "summary": "Expón una sintaxis limpia de propiedades respaldada por invariantes privados y cálculos derivados.",
      "body": "<p><code>get name then ... end</code> y <code>set name(ivar v) then ... end</code> permiten leer y escribir <code>obj.name</code> ejecutando lógica personalizada por debajo:</p>\n      <pre><code class=\"language-kuroba\">class Circle then\n    public ivar r = 5;\n    get diameter then return this.r * 2; end\nend</code></pre>\n      <p><strong>Desafío:</strong> Implementa <code>class HealthBar(maxHp)</code> respaldada por el campo privado <code>_hp</code> y el público <code>maxHp</code> (ambos inicializados a <code>maxHp</code>):</p>\n      <ul>\n        <li><code>get hp</code> devuelve <code>this._hp</code>; <code>set hp(v)</code> acota <code>v</code> al rango <code>[0, this.maxHp]</code>.</li>\n        <li>El getter calculado de solo lectura <code>isDead</code> devuelve <code>TRUE</code> cuando <code>this._hp == 0</code>, o <code>FALSE</code> en caso contrario.</li>\n      </ul>",
      "hint": "Acota v entre 0 y this.maxHp dentro de set hp(ivar~Int v), y añade get isDead then return this._hp == 0; end.",
      "checks": [
        "Acota hp dentro de [0, maxHp] y actualiza el getter calculado isDead"
      ]
    },
    "44": {
      "title": "Herencia y despacho polimórfico",
      "summary": "Encadena constructores de superclase con base(...) y sobrescribe métodos de forma limpia en subclases.",
      "body": "<p>Las subclases se declaran con <code>class Sub from Super then</code>, inicializan el estado heredado mediante <code>base(...)</code> y sobrescriben métodos sin dejar de cumplir <code>instance is Super</code>.</p>\n      <p><strong>Desafío:</strong> Define la clase base <code>Employee(name, basePay)</code> cuyo <code>monthlyPay()</code> devuelve <code>this.basePay</code>, y la subclase <code>Engineer from Employee</code>:</p>\n      <ul>\n        <li>Constructor <code>Engineer(name, basePay, commits)</code> que encadena <code>base(name, basePay)</code> y guarda <code>this.commits = commits</code>.</li>\n        <li>Sobrescribe <code>monthlyPay()</code> para devolver <code>this.basePay + this.commits * 50</code>.</li>\n      </ul>",
      "hint": "Llama a base(name, basePay); dentro de function Engineer(...) y sobrescribe function monthlyPay().",
      "checks": [
        "Una instancia de Engineer satisface tanto is Engineer como is Employee"
      ]
    },
    "45": {
      "title": "Interfaces y enumeraciones de estado",
      "summary": "Combina máquinas de estados con enum indexados desde 0 y contratos polimórficos de interface.",
      "body": "<p><code>enum</code> crea un conjunto inmutable de estados nombrados indexados desde 0, e <code>interface</code> + <code>as</code> etiqueta clases con contratos de comportamiento verificables:</p>\n      <pre><code class=\"language-kuroba\">enum Phase then WARMUP, LIVE, ENDED end ~~ 0, 1, 2\ninterface IPlugin then function run(); end\nclass Logger as IPlugin then ... end</code></pre>\n      <p><strong>Desafío:</strong></p>\n      <ul>\n        <li>Declara <code>enum OrderState then PENDING, PAID, SHIPPED end</code>.</li>\n        <li>Declara <code>interface IBillable then function totalCents(); end</code>.</li>\n        <li>Implementa <code>class Order as IBillable</code> comenzando en <code>OrderState.PENDING</code>, constructor <code>Order(cents)</code>, <code>totalCents()</code> devolviendo el importe y <code>advance()</code> avanzando <code>PENDING &rarr; PAID &rarr; SHIPPED</code> (topado en <code>SHIPPED</code>).</li>\n      </ul>",
      "hint": "Como los valores del enum son 0, 1, 2, advance() puede incrementar this.state mientras this.state < OrderState.SHIPPED.",
      "checks": [
        "Los miembros de OrderState son 0, 1, 2 y cumplen is OrderState",
        "Order satisface is IBillable y transiciona PENDING -> PAID -> SHIPPED -> SHIPPED"
      ]
    },
    "46": {
      "title": "toString() y sobrecarga de operadores",
      "summary": "Dota a tus objetos de valor personalizados de aritmética, comparación y formato de texto nativos.",
      "body": "<p>Las clases pueden sobrecargar <code>operator +</code>, <code>-</code>, <code>*</code>, <code>/</code>, <code>%</code>, <code>==</code>, <code>&lt;</code>, <code>&gt;</code>, el unario <code>operator -()</code> y <code>function toString()</code>:</p>\n      <pre><code class=\"language-kuroba\">class Meter then\n    public ivar~Int m = 0;\n    function Meter(ivar~Int m) then this.m = m; end\n    operator +(ivar o) then return Meter(this.m + o.m); end\n    operator &lt;(ivar o) then return this.m &lt; o.m; end\n    function toString() then return ~\"{this.m}m\"; end\nend</code></pre>\n      <p><strong>Desafío:</strong> Implementa <code>class Money(cents)</code> representando moneda en centavos enteros:</p>\n      <ul>\n        <li>Sobrecarga <code>+</code> y <code>-</code> (entre dos objetos <code>Money</code>), <code>*</code> (multiplicando <code>Money * Int</code>), <code>==</code> y <code>&lt;</code>.</li>\n        <li>Implementa <code>toString()</code> formateando <code>250</code> como <code>\"$2.50\"</code> y <code>1005</code> como <code>\"$10.05\"</code> (¡rellena con cero los centavos de un solo dígito!).</li>\n      </ul>",
      "hint": "Calcula dollars = this.cents / 100 y rem = this.cents % 100; si rem < 10 formatea con un 0 delante de rem.",
      "checks": [
        "Admite +, -, *, +=, ==, !=, <, >= entre instancias de Money",
        "toString() rellena con cero los centavos de un dígito ($10.05) y formatea dos dígitos ($2.50)"
      ]
    },
    "47": {
      "title": "Escudos de combate y telemetría vectorial",
      "summary": "Desafío de jefe: Une herencia, interfaces, sobrecarga de operadores, accesores y hooks de métodos de clase.",
      "body": "<p><strong>Escenario de jefe:</strong> Construye un sistema de unidades de combate de arena desde cero:</p>\n      <ol>\n        <li><code>class Vec2(x, y)</code> con <code>operator +</code>, <code>operator ==</code> y <code>toString()</code> devolviendo <code>~\"({this.x},{this.y})\"</code>.</li>\n        <li><code>interface ITargetable then function hit(ivar~Int dmg); end</code>.</li>\n        <li><code>class Unit as ITargetable</code> con <code>pos</code> público, <code>_hp</code> protegido, getter <code>get hp</code>, <code>move(deltaVec)</code> sumando <code>deltaVec</code> a <code>this.pos</code> y <code>hit(dmg)</code> restando <code>dmg</code> (acotado en <code>0</code>) y devolviendo <code>this._hp</code>.</li>\n        <li>Subclase <code>Mech from Unit</code> con constructor <code>Mech(startPos, hp)</code> y <code>toString()</code> devolviendo <code>~\"Mech@{this.pos}[{this.hp}]\"</code>.</li>\n        <li>Adjunta <code>hook Mech.hit(dmg)</code> absorbiendo <code>10</code> de daño de armadura fija (mínimo <code>0</code>) antes de llamar a <code>orig(...)</code>.</li>\n      </ol>",
      "hint": "Asegúrate de que Mech herede de Unit, sobrescriba toString() y que hook Mech.hit reduzca dmg en 10 (acotado >= 0) antes de llamar a orig(reduced).",
      "checks": [
        "Mech satisface is Mech, is Unit e is ITargetable",
        "El movimiento usa Vec2 operator+, el hook de armadura absorbe 10 de daño y toString() formatea el estado"
      ]
    },
    "48": {
      "title": "Espacios de nombres e importaciones selectivas de submódulos (import)",
      "summary": "Define espacios de nombres con submódulos e importa código raíz más los submódulos seleccionados de forma limpia al ámbito.",
      "body": "<p>Usa <code>import Pkg;</code> para enlazar los miembros raíz de un módulo y todos sus submódulos directamente al ámbito, o <code>import Pkg ~Sub;</code> / <code>import Pkg ~(Sub1, Sub2);</code> para enlazar los miembros raíz más solo los submódulos seleccionados:</p>\n      <pre><code class=\"language-kuroba\">import Std ~Math;\nimport Std ~(Path, Json);</code></pre>\n      <p><strong>Desafío:</strong> Importa <code>Math</code> de <code>Std</code> y <code>Path</code> de <code>Std</code>. Define un <code>namespace BillingMod</code> con <code>iconst tax = 15;</code> y <code>function roundCents(ivar v)</code> que devuelva <code>Math.round(v)</code>, más un submódulo <code>namespace BillingMod ~Check</code> con <code>function isCsv(ivar f)</code> que devuelva <code>Path.extname(f) == \".csv\"</code>. Ejecuta <code>import BillingMod ~Check;</code> y luego calcula <code>finalBill = roundCents(Math.sqrt(200) * 10) + tax + [Int](Check.isCsv(\"report.csv\"))</code> (<code>157</code>).</p>",
      "hint": "Define namespace BillingMod then ... end y namespace BillingMod ~Check then ... end, luego import BillingMod ~Check; (expone los miembros raíz tax/roundCents + Check).",
      "checks": [
        "Usa importación selectiva de submódulo en BillingMod",
        "finalBill calcula 141 + 15 + 1 = 157"
      ]
    },
    "49": {
      "title": "Pipelines numéricos y de texto (Std.Math, Std.String)",
      "summary": "Combina geometría y acotación de Math con análisis y normalización de String.",
      "body": "<p><code>Std.Math</code> ofrece <code>abs</code>, <code>min</code>, <code>max</code>, <code>clamp</code>, <code>floor</code>, <code>ceil</code>, <code>round</code>, <code>sqrt</code>, <code>lerp</code> y <code>dist</code>. <code>Std.String</code> ofrece <code>trim</code>, <code>upper</code>, <code>lower</code>, <code>split</code>, <code>join</code>, <code>replace</code>, <code>contains</code>, <code>startsWith</code>, <code>endsWith</code>, <code>count</code> y <code>slice</code>.</p>\n      <p><strong>Desafío:</strong> Importa <code>Math</code> y <code>String</code> de <code>Std</code>, y escribe <code>normalizeSlug(ivar rawTitle, ivar~Int maxLen)</code>:</p>\n      <ol>\n        <li>Elimina los espacios exteriores, convierte a minúsculas y reemplaza espacios por guiones <code>\"-\"</code>.</li>\n        <li>Acota <code>maxLen</code> al rango <code>[4, 32]</code> mediante <code>Math.clamp</code>; si el slug supera ese límite, trúncalo con <code>String.slice</code>.</li>\n      </ol>",
      "hint": "Encadena String.trim -> String.lower -> String.replace(..., \" \", \"-\"), acota maxLen entre 4 y 32, y recorta con slice si String.count(s) > limit.",
      "checks": [
        "Normaliza y recorta a la longitud acotada (\"tour-of-kuroba\")",
        "Acota un maxLen muy pequeño al mínimo de 4 y deja intactos los slugs cortos"
      ]
    },
    "50": {
      "title": "Rotación de archivos y marcas de tiempo (Std.IO, Std.Time)",
      "summary": "Persiste registros formateados en el sistema de archivos, léelos de vuelta y limpia archivos vacíos.",
      "body": "<p><code>Std.IO</code> ofrece persistencia síncrona de archivos (<code>filePaste</code>, <code>filePasteLn</code>, <code>fileAppend</code>, <code>fileCopy</code>, <code>fileExists</code>, <code>fileKill</code>), y <code>Std.Time.format(ms)</code> formatea milisegundos como <code>\"MM:SS\"</code>.</p>\n      <p><strong>Desafío:</strong> Importa <code>Time</code>, <code>IO</code> y <code>String</code> de <code>Std</code>, y escribe <code>archiveEvents(ivar path, ivar events)</code> donde cada elemento de <code>events</code> es <code>{ ms, tag }</code>:</p>\n      <ul>\n        <li>Si <code>events.count() == 0</code>, elimina <code>path</code> con <code>IO.File.kill</code> y devuelve <code>\"\"</code>.</li>\n        <li>De lo contrario, escribe las entradas formateadas como <code>\"[MM:SS] TAG\"</code> (con <code>tag</code> en mayúsculas), unidas por <code>\" | \"</code>, en <code>path</code> y devuelve la cadena leída de vuelta mediante <code>IO.File.copy(path)</code>.</li>\n      </ul>",
      "hint": "Maneja primero events.count() == 0 con IO.File.kill(path); de lo contrario construye una lista de entradas \"[MM:SS] TAG\", únelas con \" | \", guárdalas con IO.File.paste y devuelve IO.File.copy(path).",
      "checks": [
        "Escribe entradas de registro formateadas en disco y limpia el archivo al llamarse con eventos vacíos"
      ]
    },
    "51": {
      "title": "Generación procedural con semilla y persistencia JSON (Std)",
      "summary": "Genera tablas de botín reproducibles con Random.seed y serializa/deserializa estado con Json.",
      "body": "<p><code>Std.Random</code> desacopla la aleatoriedad determinista para juegos de <code>Math</code>, mientras que <code>Std.Json</code> analiza, valida, formatea y persiste datos estructurados:</p>\n      <pre><code class=\"language-kuroba\">import Std ~Random;\nimport Std ~Json;\nRandom.seed(99);\nJson.isValid(\"{\"ok\":true}\"); ~~ TRUE</code></pre>\n      <p><strong>Desafío:</strong> Importa <code>Random</code> de <code>Std</code> y <code>Json</code> de <code>Std</code>, y escribe <code>loadOrGenerateLoot(ivar rawJson, ivar seedVal)</code>:</p>\n      <ul>\n        <li>Si <code>rawJson</code> no es nulo y es JSON válido (<code>Json.isValid</code>), devuelve <code>Json.parse(rawJson)</code>.</li>\n        <li>De lo contrario, inicializa el PRNG con <code>seedVal</code>, baraja <code>[\"Ruby\", \"Sapphire\", \"Emerald\", \"Topaz\"]</code> in situ, tira <code>gold = Random.int(50, 150)</code> y devuelve <code>Json.stringify({ gold: gold, firstGem: deck[0] })</code>.</li>\n      </ul>",
      "hint": "Comprueba primero !(rawJson is NULL) && Json.isValid(rawJson); de lo contrario fija la semilla, baraja la lista de 4 gemas, genera gold y serializa con stringify.",
      "checks": [
        "Analiza JSON válido en una Table y usa el respaldo con JSON inválido o NULL"
      ]
    },
    "52": {
      "title": "Gran final: El motor de mazmorras del Cuervo",
      "summary": "Jefe final (52/52): ¡Diseña un motor completo de inventario RPG guardable a partir de la especificación!",
      "body": "<p><strong>Especificación del jefe final:</strong> Combina POO, sobrecarga de operadores, seguridad sellada, excepciones y bibliotecas estándar en un motor de guardado funcional:</p>\n      <ol>\n        <li>Declara la global sellada <code>lastVaultDigest = \"NONE\"</code> e importa <code>Path</code> y <code>Json</code> de <code>Std</code>.</li>\n        <li><strong>Clase de valor <code>Shard(element, power)</code></strong>:\n          <ul>\n            <li>Campos tipados <code>element</code> (<code>String</code>) y <code>power</code> (<code>Int</code>).</li>\n            <li><code>operator +</code>: la fusión del mismo elemento añade un <strong>bono de sinergia de +10</strong> (<code>Shard(this.element, this.power + other.power + 10)</code>); elementos distintos se combinan como <code>Shard(~\"{this.element}/{other.element}\", this.power + other.power)</code>.</li>\n            <li><code>operator ==</code> comparando ambos campos, y <code>toString()</code> devolviendo <code>~\"{this.element}:{this.power}\"</code>.</li>\n          </ul>\n        </li>\n        <li><strong>Exportación de bóveda <code>exportVault(rawPath, shards, bonusFn = 0)</code></strong>:\n          <ul>\n            <li>Si <code>shards</code> está vacía, lanza <code>\"Empty vault\"</code>.</li>\n            <li>Fusiona todos los fragmentos de izquierda a derecha con <code>+</code>, y luego suma <code>bonusFn()</code> (¡aceptando tanto un número como una función de 0 argumentos mediante <code>~Function</code>!) a <code>fused.power</code>.</li>\n            <li>Extrae el nombre de archivo mediante <code>Path.basename(rawPath)</code>, guarda <code>[String]fused</code> en <code>lastVaultDigest</code> (¡sellada de nuevo!), persiste <code>{ core: lastVaultDigest, power: fused.power }</code> con <code>Json.write</code> y devuelve <code>Json.read(fileName)</code>.</li>\n          </ul>\n        </li>\n      </ol>",
      "hint": "Empieza con fused = shards[0] y recorre 1..shards.count()-1 haciendo fused = fused + shards[i]. Anota bonusFn como ivar~Function bonusFn = 0 para que bonusFn() funcione uniformemente, y desbloquea lastVaultDigest antes de escribir.",
      "checks": [
        "Shard operator+ otorga +10 de sinergia al mismo elemento y combina elementos distintos",
        "exportVault lanza \"Empty vault\" al recibir una lista vacía",
        "Persiste el JSON, convierte bonusFn y vuelve a sellar lastVaultDigest"
      ]
    },
    "53": {
      "title": "Sellado contado e infinito (.unlock(n) / .lock(~))",
      "summary": "Concede N escrituras con unlock(n), apila bloqueos con lock(n) o activa acceso infinito con ~.",
      "body": "<p>Pasa un contador entre paréntesis tras <code>unlock</code> o <code>lock</code> para controlar escrituras o capas de bloqueo:</p><ul><li><code>x.unlock(n);</code> permite <code>n</code> escrituras antes de volver a sellarse.</li><li><code>x.lock(n);</code> apila <code>n</code> bloqueos (levantados con <code>n</code> desbloqueos o <code>unlock(n)</code>).</li><li><code>x.unlock(~);</code> permite escrituras infinitas hasta <code>x.lock;</code>; <code>x.lock(~);</code> resiste desbloqueos finitos hasta <code>x.unlock(~);</code>.</li></ul><p><strong>Desafío:</strong></p><ul><li>Declara <code>isealed score = 0;</code> y usa <code>score.unlock(2);</code> para asignar <code>10</code> y luego <code>25</code> (debe quedar sellada).</li><li>Declara <code>isealed vault = 1;</code>, aplica <code>vault.unlock(~);</code>, cámbiala a <code>2</code> y <code>9</code>, y vuelve a sellarla con <code>vault.lock;</code>.</li></ul>",
      "hint": "Usa score.unlock(2); seguido de dos asignaciones. Para vault, vault.unlock(~); permite múltiples escrituras hasta vault.lock;.",
      "checks": [
        "Usa unlock(2) contado y unlock(~) infinito",
        "score termina en 25 y sellada",
        "vault termina en 9 y sellada"
      ]
    },
    "54": {
      "title": "Tipo Range y variables acotadas",
      "summary": "Crea intervalos inclusivos (0..100, 0..~), comprueba pertenencia con in y acota variables numéricas.",
      "body": "<p><code>Range</code> es un tipo de primera clase para intervalos inclusivos, con <code>~</code> para límites abiertos (<code>.min</code> y <code>.max</code> devuelven <code>NULL</code> si están abiertos):</p><pre><code class=\"language-kuroba\">ivar~Range zone = 0..100;\nivar~Range openHi = 10..~;\npasteLn(42 in zone);     ~~ TRUE\npasteLn(openHi.max);     ~~ NULL\n\nivar~Int[zone] hp = 80;  ~~ Lanza RangeError fuera de 0..100</code></pre><p><strong>Desafío:</strong></p><ul><li>Declara <code>ivar~Range safe = 1..50;</code> y <code>ivar~Range high = 51..~;</code>.</li><li>Declara <code>ivar~Bool inSafe = 25 in safe;</code> y <code>ivar~Bool inHigh = 80 in high;</code>.</li><li>Declara una variable acotada <code>ivar~Int[safe] level = 10;</code> y actualízala a <code>40</code>.</li></ul>",
      "hint": "Usa ivar~Int[safe] level = 10; y luego level = 40;.",
      "checks": [
        "Usa literales Range (..), in y la restricción [safe]",
        "Comprobaciones de pertenencia y límite abierto .max == NULL",
        "level vale 40 y respeta los límites de safe"
      ]
    },
    "55": {
      "title": "Comparaciones encadenadas y ternario (? :)",
      "summary": "Encadena comparaciones al estilo Python (1 <= x < 10) y elige valores en línea con cond ? a : b.",
      "body": "<p>Kuroba soporta comparaciones encadenadas (los operandos intermedios se evalúan una sola vez) y el operador ternario asociativo a la derecha:</p><pre><code class=\"language-kuroba\">ivar temp = 22;\nivar ok = 18 <= temp <= 25;                    ~~ TRUE\nivar label = temp >= 30 ? \"Hot\" : temp >= 18 ? \"Mild\" : \"Cold\";</code></pre><p><strong>Desafío:</strong> Con <code>ivar score = 85;</code>:</p><ul><li>Calcula <code>ivar~Bool passing = 60 <= score <= 100;</code> con una comparación encadenada.</li><li>Calcula <code>ivar~String rank</code> con ternarios encadenados: <code>\"S\"</code> si <code>score >= 90</code>, <code>\"A\"</code> si <code>score >= 80</code>, si no <code>\"B\"</code>.</li></ul>",
      "hint": "Escribe 60 <= score <= 100 para passing, y score >= 90 ? \"S\" : score >= 80 ? \"A\" : \"B\" para rank.",
      "checks": [
        "Usa comparación encadenada y ternario ? :",
        "passing es TRUE y rank es \"A\""
      ]
    },
    "56": {
      "title": "Coalescencia nula (??, ??=) y encadenamiento opcional (?.)",
      "summary": "Proporciona respaldos para NULL sin sobrescribir 0 o FALSE, y navega objetos nulos con seguridad usando ?.",
      "body": "<p>Tres operadores hacen el manejo de <code>NULL</code> conciso y seguro:</p><ul><li><code>a ?? b</code> devuelve <code>a</code> salvo que sea estrictamente <code>NULL</code> (preserva <code>0</code>, <code>\"\"</code> y <code>FALSE</code>).</li><li><code>x ??= b</code> asigna <code>b</code> solo si <code>x</code> es <code>NULL</code>.</li><li><code>obj?.prop</code>, <code>list?.[0]</code> y <code>fn?.()</code> cortocircuitan a <code>NULL</code> cuando el receptor es <code>NULL</code>.</li></ul><p><strong>Desafío:</strong></p><ul><li>Declara <code>ivar player = NULL;</code> y <code>ivar dmg = player?.weapon?.damage ?? 5;</code>.</li><li>Declara <code>ivar zero = 0 ?? 99;</code> (debe quedarse en <code>0</code>).</li><li>Declara <code>ivar tag = NULL;</code>, aplica <code>tag ??= \"guest\";</code> y luego <code>tag ??= \"other\";</code> (debe quedarse en <code>\"guest\"</code>).</li></ul>",
      "hint": "player?.weapon?.damage evalúa a NULL, así que ?? 5 devuelve 5. tag ??= \"other\" se omite porque tag ya no es NULL.",
      "checks": [
        "Usa ?., ?? y ??=",
        "dmg es 5, zero queda en 0 y tag es \"guest\""
      ]
    },
    "57": {
      "title": "Cláusulas else en bucles y rangos infinitos (0..~)",
      "summary": "Ejecuta un bloque de respaldo si el bucle acaba sin break, e itera rangos abiertos hasta break.",
      "body": "<p>Cualquier bucle <code>for</code>, <code>for ... in</code> o <code>while</code> admite un bloque <code>else</code> que se ejecuta <strong>solo si no hubo <code>break;</code></strong>. También puedes iterar sobre <code>0..~</code> como contador infinito hasta <code>break;</code>:</p><pre><code class=\"language-kuroba\">for (ivar n in 0..~) then\n    if (n == 4) then break; end\nend</code></pre><p><strong>Desafío:</strong></p><ul><li>Recorre <code>for (ivar i in 1..5)</code> buscando <code>99</code>: en su <code>else</code>, asigna <code>status = \"missing\";</code>.</li><li>Recorre <code>for (ivar n in 1..~)</code> sumando <code>sum += n</code> y sal en cuanto <code>n == 4</code> (<code>sum</code> debe ser <code>10</code>).</li></ul>",
      "hint": "En el segundo bucle, suma n a sum ANTES de comprobar if (n == 4) then break; end.",
      "checks": [
        "Usa for ... else y un rango abierto ..~",
        "status es \"missing\" y sum es 10"
      ]
    },
    "58": {
      "title": "Desestructuración de List, Table e instancias",
      "summary": "Extrae elementos y propiedades con [...], {...}, comodín ~, renombre as, valores por defecto y ..rest.",
      "body": "<p>La desestructuración desempaqueta listas, tablas e instancias en una sola instrucción (con <code>ivar</code>, <code>iconst</code> o <code>isealed</code>):</p><pre><code class=\"language-kuroba\">ivar [~, second, ..tail] = [10, 20, 30, 40];\nivar { name as heroName, hp = 100, pos as [x, y] } = player;</code></pre><p><strong>Desafío:</strong></p><ul><li>Desde <code>ivar nums = [10, 20, 30, 40];</code>, desestructura <code>[~, second, ..rest]</code>.</li><li>Desde <code>ivar user = {\"name\": \"Kuro\", \"pos\": [3, 7]};</code>, desestructura <code>{ name as alias, role = \"player\", pos as [px, py] }</code>.</li></ul>",
      "hint": "Usa ivar [~, second, ..rest] = nums; y ivar { name as alias, role = \"player\", pos as [px, py] } = user;.",
      "checks": [
        "Usa ~, ..rest y as en la desestructuración",
        "La desestructuración de lista produce second=20 y rest.count()==2",
        "La desestructuración anidada produce alias, role, px y py"
      ]
    },
    "59": {
      "title": "Funciones con retorno múltiple (return a, b;)",
      "summary": "Devuelve varios valores separados por coma y desempaquétalos directamente en variables.",
      "body": "<p>Las funciones (incluyendo <code>async function</code>) pueden devolver varios valores con <code>return a, b;</code>:</p><ul><li><code>ivar x, y = getPos();</code> desempaqueta cada valor en orden.</li><li><code>ivar first = getPos();</code> captura solo el primer valor.</li><li>Declarar más variables que valores devueltos copia el último valor (emitiendo un aviso en ejecución).</li></ul><p><strong>Desafío:</strong></p><ul><li>Escribe <code>function divmod(ivar a, ivar b)</code> devolviendo <code>a / b, a % b;</code>.</li><li>Desempaqueta <code>ivar q, r = divmod(17, 5);</code> y captura <code>ivar onlyQ = divmod(17, 5);</code>.</li></ul>",
      "hint": "Usa return a / b, a % b; dentro de divmod, luego ivar q, r = divmod(17, 5);.",
      "checks": [
        "Usa return múltiple con coma",
        "q == 3, r == 2 y onlyQ == 3"
      ]
    },
    "60": {
      "title": "Guardas en una línea y filtrado for (iconst ...)",
      "summary": "Escribe guardas concisas sin then/end, variables de bucle de solo lectura y comprensiones filtradas con skip.",
      "body": "<p>Las guardas de una sentencia se pueden escribir en <strong>una línea</strong> sin <code>then</code> ni <code>end</code>. Las condiciones complejas requieren paréntesis, no los flags simples:</p><pre><code class=\"language-kuroba\">if (score &lt; 0) return 0;\nif !active skip;</code></pre><p>En bucles <code>for ... in</code> y comprensiones, declara variables de solo lectura con <code>iconst</code> y filtra con <code>skip</code>:</p><pre><code class=\"language-kuroba\">ivar evens = for (iconst n in 1..10) then\n    if (n % 2 == 0) then n else skip; end\nend;</code></pre><p><strong>Desafío:</strong> Escribe <code>filterPositiveDoubles(ivar nums)</code> usando <code>if (nums == NULL) return [];</code> y <code>for (iconst n in nums)</code> con <code>skip</code> para duplicar solo los números <code>&gt; 0</code>.</p>",
      "hint": "Empieza con if (nums == NULL) return []; y luego return for (iconst n in nums) then if (n > 0) then n * 2 else skip; end end;",
      "checks": [
        "Usa una guarda if en una línea sin then/end",
        "Usa for (iconst ...) con filtrado skip",
        "Maneja NULL y filtra/duplica los valores positivos"
      ]
    },
    "61": {
      "title": "Métodos modernos de List & Table + Shorthand",
      "summary": "Ordena y modifica listas con sort/splice/slice, gestiona claves de Table y usa la abreviatura { clave }.",
      "body": "<p>Las listas soportan <code>.sort()</code>, <code>.reverse()</code>, <code>.splice(start, deleteCount?, ...items)</code>, <code>.shift()</code>, <code>.removeAt(i)</code>, <code>.slice(a, b)</code> y <code>.indexOf(val)</code>.</p><p>Las Tables soportan <code>.keys()</code>, <code>.values()</code>, <code>.delete(key)</code>, <code>.clear()</code> y <strong>shorthand</strong> (<code>{ name, score }</code>).</p><p><strong>Desafío:</strong> Escribe <code>normalizeScores(ivar scores, ivar owner)</code> que ordene <code>scores</code>, quite el menor con <code>.shift()</code>, inserte <code>100</code> en el índice <code>0</code> con <code>.splice(0, 0, 100)</code>, cree <code>{ owner, scores, temp: TRUE }</code>, borre <code>\"temp\"</code> y devuelva la Table.</p>",
      "hint": "Llama scores.sort(); scores.shift(); scores.splice(0, 0, 100); luego ivar report = { owner, scores, temp: TRUE }; report.delete(\"temp\"); return report;",
      "checks": [
        "Usa .sort(), .shift(), .splice() y .delete()",
        "Devuelve la Table report normalizada con 2 claves"
      ]
    },
    "62": {
      "title": "Expresiones de parámetros por defecto",
      "summary": "Evalúa cualquier expresión por defecto: negativos, floats, colecciones frescas y referencias a parámetros previos.",
      "body": "<p>Los parámetros por defecto aceptan <strong>cualquier expresión</strong> (negativos, floats, <code>[]</code>/<code>{}</code> nuevos en cada llamada o referencias a parámetros anteriores). Pasar <code>NULL</code> conserva <code>NULL</code>.</p><p><strong>Desafío:</strong> Escribe <code>createHero(ivar power = 10, ivar crit = power * 1.5, ivar loot = [])</code> que añada <code>\"Coin\"</code> a <code>loot</code> y devuelva <code>{ power, crit, loot }</code>.</p>",
      "hint": "Declara los valores por defecto en la firma, haz loot.push(\"Coin\"); y return { power, crit, loot };.",
      "checks": [
        "Usa expresiones por defecto con power y un [] nuevo",
        "Evalúa los valores por defecto en cada llamada sin mutación compartida"
      ]
    },
    "63": {
      "title": "Directorios, duraciones y utilidades de texto",
      "summary": "Gestiona directorios con Std.IO.Dir, convierte duraciones con Std.Time.convert y formatea con Std.String.",
      "body": "<p><code>Std.IO</code> se divide en <code>Std.IO.File</code> y <code>Std.IO.Dir</code>. <code>Std.Time</code> convierte duraciones (<code>\"1h30m\"</code>) con <code>Time.toSeconds</code> / <code>Time.toMs</code>, y <code>Std.String</code> ofrece <code>padStart</code>, <code>padEnd</code> e <code>isBlank</code>.</p><p><strong>Desafío:</strong> Importa <code>File</code> y <code>Dir</code> de <code>Std.IO</code>, más <code>Time</code> y <code>String</code> de <code>Std</code>. Escribe <code>formatSession(ivar id, ivar ttl)</code> que devuelva <code>\"INVALID\"</code> si <code>String.isBlank(ttl)</code>, o <code>~\"{padded}:{[Int]secs}s\"</code> usando <code>padStart</code> (4 ceros) y <code>Time.toSeconds</code>.</p>",
      "hint": "Verifica if (String.isBlank(ttl)) return \"INVALID\"; luego String.padStart([String]id, 4, \"0\") y Time.toSeconds(ttl).",
      "checks": [
        "Usa String.isBlank, String.padStart y Time.toSeconds",
        "Formatea sesiones y rechaza TTL vacíos"
      ]
    },
    "64": {
      "title": "Persistencia nativa .kdat (Std.Data.Kdat)",
      "summary": "Guarda y lee datos estructurados en archivos binarios .kdat con CRC32 y metadatos instantáneos en la línea 1.",
      "body": "<p><code>Std.Data.Kdat</code> es el formato nativo de Kuroba con soporte binario <strong>CRC32</strong> (<code>Kdat.write</code>), texto legible (<code>Kdat.writeTxt</code>) y lectura instantánea de metadatos (<code>Kdat.meta(path)</code>).</p><p><strong>Desafío:</strong> Importa <code>Kdat</code> de <code>Std.Data</code> y escribe <code>saveAndInspect(ivar path, ivar payload, ivar tag)</code> que guarde <code>payload</code> con metadatos <code>tag</code> mediante <code>Kdat.write</code> y devuelva <code>{ meta: Kdat.meta(path), data: Kdat.read(path) }</code>.</p>",
      "hint": "Llama Kdat.write(path, payload, tag); y luego return { meta: Kdat.meta(path), data: Kdat.read(path) };.",
      "checks": [
        "Usa Kdat.write, Kdat.meta y Kdat.read",
        "Guarda y lee .kdat binario con CRC32 y extrae metadatos"
      ]
    }
  }
});
