window.__krbI18nRegister('fr', 'lessons', {
  "chapters": {
    "1": {
      "title": "Variables, constantes et scellement",
      "shortTitle": "01 • Variables & scellement"
    },
    "2": {
      "title": "Système de types et contrats d'exécution",
      "shortTitle": "02 • Types & contrats"
    },
    "3": {
      "title": "Opérateurs et flux de contrôle",
      "shortTitle": "03 • Flux de contrôle"
    },
    "4": {
      "title": "Collections et mutations imbriquées",
      "shortTitle": "04 • Collections"
    },
    "5": {
      "title": "Exceptions et tolérance aux pannes",
      "shortTitle": "05 • Exceptions"
    },
    "6": {
      "title": "Fonctions, fermetures et hooks",
      "shortTitle": "06 • Fonctions & hooks"
    },
    "7": {
      "title": "Programmation orientée objet",
      "shortTitle": "07 • Classes & POO"
    },
    "8": {
      "title": "Modules et bibliothèques standard",
      "shortTitle": "08 • Modules & Std"
    }
  },
  "lessons": {
    "1": {
      "title": "Sortie console et commentaires Feather",
      "summary": "Contrôlez les retours à la ligne entre paste et pasteLn, et documentez votre code avec les commentaires ~~.",
      "body": "<p>Chaque instruction en Kuroba se termine par <code>;</code>. Deux instructions intégrées écrivent sur la sortie standard :</p>\n      <ul>\n        <li><code>paste(val)</code> affiche sans ajouter de retour à la ligne, de sorte que l'affichage suivant continue sur la même ligne.</li>\n        <li><code>pasteLn(val)</code> affiche et termine la ligne par un retour à la ligne.</li>\n      </ul>\n      <p>Les commentaires sur une ligne commencent par <code>~~</code>, et les commentaires multilignes utilisent <code>~~{{ ... }}</code> :</p>\n      <pre><code class=\"language-kuroba\">~~ Build one line from two calls:\npaste(\"Mode: \");\npasteLn(\"Turbo\"); ~~ Outputs \"Mode: Turbo\"</code></pre>\n      <p><strong>Défi :</strong> Écrivez un script qui affiche <strong>exactement deux lignes</strong> :</p>\n      <pre><code>Booting: OK\nCore Online</code></pre>\n      <p><em>Contrainte :</em> Assemblez la première ligne en utilisant à la fois <code>paste(...)</code> et <code>pasteLn(...)</code>.</p>",
      "hint": "Affichez \"Booting: \" sans retour à la ligne, terminez cette ligne avec \"OK\", puis affichez \"Core Online\" sur sa propre ligne.",
      "checks": [
        "Combine paste(...) et pasteLn(...) dans votre script",
        "La sortie console correspond exactement à la bannière de démarrage sur deux lignes"
      ]
    },
    "2": {
      "title": "Interpolation de chaînes Feather",
      "summary": "Formatez des expressions calculées directement dans des chaînes sans concaténation manuelle.",
      "body": "<p>Préfixer un littéral de chaîne avec <code>~</code> le transforme en modèle interpolé où toute expression entre <code>{...}</code> est évaluée directement :</p>\n      <pre><code class=\"language-kuroba\">ivar item = \"Potion\";\nivar qty = 3;\nivar unitCost = 25;\npasteLn(~\"{qty}x {item} = {qty * unitCost}g\");\n~~ 3x Potion = 75g</code></pre>\n      <p><strong>Défi :</strong> Déclarez <code>pilot = \"Raven\"</code>, <code>sector = 9</code>, <code>baseFuel = 90</code> et <code>reserveFuel = 45</code>. À l'aide de l'interpolation de chaînes, construisez une variable nommée <code>beacon</code> affichant le pilote, le secteur et le pourcentage de carburant combiné :</p>\n      <pre><code>[Sector 9] Raven - Fuel: 135%</code></pre>\n      <p>Affichez <code>beacon</code> dans la console.</p>",
      "hint": "Vous pouvez évaluer des calculs arithmétiques directement dans {...} à l'intérieur d'une chaîne ~\"...\".",
      "checks": [
        "Utilise l'interpolation de chaînes Feather",
        "Calcule la somme de carburant dynamiquement dans beacon",
        "Affiche la ligne formatée de beacon"
      ]
    },
    "3": {
      "title": "Mutabilité vs Immutabilité",
      "summary": "Choisissez le bon mot-clé de liaison pour les valeurs qui évoluent face aux invariants qui ne doivent jamais changer.",
      "body": "<p>Kuroba distingue l'état mutable des invariants fixes :</p>\n      <pre><code class=\"language-kuroba\">ivar hp = 100;       ~~ Mutable: can be reassigned\niconst MAX_HP = 100; ~~ Constant: locked forever</code></pre>\n      <p>Tenter de modifier une liaison <code>iconst</code> déclenche immédiatement une erreur <code>[TypeError]</code> à l'exécution.</p>\n      <p><strong>Défi :</strong> Écrivez un petit extrait de physique respectant ces règles :</p>\n      <ul>\n        <li><code>GRAVITY</code> doit être une constante immuable égale à <code>10</code>.</li>\n        <li><code>velocity</code> doit être une variable mutable commençant à <code>25</code>, puis augmentée de <strong>deux fois</strong> <code>GRAVITY</code> (pour atteindre <code>45</code>).</li>\n      </ul>",
      "hint": "Déclarez GRAVITY avec iconst et velocity avec ivar, puis mettez à jour velocity en ajoutant GRAVITY * 2.",
      "checks": [
        "GRAVITY est verrouillée comme constante avec la valeur 10",
        "velocity est mutable et atteint 45"
      ]
    },
    "4": {
      "title": "Déclarations parallèles et par diffusion",
      "summary": "Condensez les initialisations verbeuses en déclarations multi-cibles et diffusions de valeurs.",
      "body": "<p>Plusieurs identifiants dans une même déclaration peuvent recevoir des valeurs correspondantes séparées par des virgules, ou partager une seule expression diffusée :</p>\n      <pre><code class=\"language-kuroba\">ivar min, max = 1, 99;       ~~ Distinct values\nivar north, south, east = 0; ~~ Broadcasts 0 to all three</code></pre>\n      <p><strong>Défi :</strong> En utilisant <strong>au maximum 2 instructions de déclaration au total</strong> (un <code>ivar</code> et un <code>iconst</code>), déclarez :</p>\n      <ul>\n        <li>Les variables mutables <code>cols</code> (<code>80</code>) et <code>rows</code> (<code>24</code>).</li>\n        <li>Les constantes immuables <code>BORDER_TOP</code>, <code>BORDER_BOTTOM</code> et <code>BORDER_SIDE</code> toutes égales à <code>1</code>.</li>\n      </ul>",
      "hint": "Regroupez les deux dimensions mutables dans une instruction ivar, et diffusez 1 sur les trois constantes de bordure iconst dans une seconde instruction.",
      "checks": [
        "Utilise au plus un mot-clé ivar et un mot-clé iconst",
        "cols == 80 et rows == 24 restent mutables",
        "Les trois constantes de bordure valent 1 et sont verrouillées"
      ]
    },
    "5": {
      "title": "État scellé et déverrouillage unique",
      "summary": "Modifiez un état protégé en toute sécurité grâce aux fenêtres de déverrouillage explicites et au reverrouillage manuel.",
      "body": "<p>Une variable <code>isealed</code> rejette toute écriture tant que vous n'autorisez pas une mutation unique avec <code>unlock</code>. Dès qu'une affectation a lieu, elle <strong>se rescelle automatiquement</strong> :</p>\n      <pre><code class=\"language-kuroba\">isealed stage = 1;\nstage.unlock;\nstage = 2;    ~~ Succeeds, and 'stage' is immediately sealed again!\n\nstage.unlock;\nstage.lock;   ~~ Cancels an unlock manually without writing</code></pre>\n      <p><strong>Défi :</strong> Implémentez une séquence de rotation de clés :</p>\n      <ul>\n        <li>Déclarez les variables scellées <code>accessCode = 100</code> et <code>backupCode = 777</code>.</li>\n        <li>Faites pivoter <code>accessCode</code> deux fois : d'abord vers <code>200</code>, puis vers <code>950</code>, en vous assurant qu'elle finit scellée.</li>\n        <li>Déverrouillez <code>backupCode</code>, puis annulez manuellement le déverrouillage sans modifier sa valeur afin qu'elle reste à <code>777</code> et verrouillée.</li>\n      </ul>",
      "hint": "N'oubliez pas que le rescellement automatique se déclenche après la première affectation à accessCode, donc la seconde écriture nécessite son propre unlock. Utilisez lock pour annuler un déverrouillage inutilisé.",
      "checks": [
        "Utilise unlock et lock manuel",
        "accessCode atteint 950 et termine scellée",
        "backupCode vaut toujours 777 et termine scellée"
      ]
    },
    "6": {
      "title": "Échanges atomiques et hygiène de portée",
      "summary": "Faites pivoter trois variables par échanges en place et purgez les identifiants temporaires sensibles de la mémoire.",
      "body": "<p>L'opérateur d'échange natif <code>&lt;-&gt;</code> intervertit deux cibles de manière atomique sans allouer de variable temporaire, tandis que <code>kill</code> supprime complètement une variable mutable de la portée :</p>\n      <pre><code class=\"language-kuroba\">ivar x = 1;\nivar y = 2;\nx &lt;-&gt; y;\n\nivar otp = \"9912\";\nkill otp; ~~ Referencing 'otp' afterwards raises ReferenceError</code></pre>\n      <p><strong>Défi :</strong> Commencez par déclarer <code>gold = \"BronzeRunner\"</code>, <code>silver = \"GoldRunner\"</code>, <code>bronze = \"SilverRunner\"</code> et <code>leakedSession = \"SESSION_SECRET_99\"</code>. Ensuite, en utilisant <strong>uniquement des échanges <code>&lt;-&gt;</code></strong> (aucune réaffectation avec <code>=</code> après la déclaration !), placez chaque coureur dans sa variable correspondante et détruisez <code>leakedSession</code> de la portée.</p>",
      "hint": "Deux échanges suffisent pour faire tourner un cycle de 3 éléments ! Essayez d'abord d'échanger gold avec silver, puis regardez ce que contiennent silver et bronze.",
      "checks": [
        "Utilise des échanges <-> pour faire pivoter le podium",
        "Aucune réaffectation = après les déclarations ivar initiales",
        "gold, silver et bronze contiennent leurs coureurs respectifs",
        "leakedSession a été purgée de la mémoire"
      ]
    },
    "7": {
      "title": "Protocole de poignée de main du sas",
      "summary": "Défi Boss : Orchestrez constantes, état scellé du sas, destruction d'identifiants et formatage de télémétrie.",
      "body": "<p><strong>Scénario Boss :</strong> Écrivez la séquence d'amarrage pour la station orbitale <code>STATION_ID</code> (une constante immuable égale à <code>\"ORB-4\"</code>) :</p>\n      <ul>\n        <li>Déclarez deux verrous inversés : <code>innerClamp = \"DEPRESSURIZED\"</code> et <code>outerClamp = \"PRESSURIZED\"</code>, puis échangez leurs états en place.</li>\n        <li>Déclarez la variable scellée <code>airlockLog = \"IDLE\"</code>.</li>\n        <li>Calculez une variable mutable temporaire <code>handshakeKey = 320 + 84</code>, utilisez-la pour mettre à jour <code>airlockLog</code> vers <code>\"ORB-4|PRESSURIZED|404\"</code> par interpolation, puis <strong>détruisez</strong> <code>handshakeKey</code> de la mémoire.</li>\n        <li>Affichez <code>airlockLog</code> dans la console.</li>\n      </ul>",
      "hint": "Déclarez STATION_ID avec iconst, échangez les verrous avec <->, déverrouillez airlockLog avant d'écrire la chaîne interpolée, utilisez kill sur handshakeKey et appelez pasteLn(airlockLog).",
      "checks": [
        "STATION_ID est une constante immuable égale à \"ORB-4\"",
        "Les verrous ont été échangés en place",
        "airlockLog est rescellée avec la chaîne de poignée de main formatée",
        "La variable temporaire handshakeKey a été détruite",
        "La console affiche \"ORB-4|PRESSURIZED|404\""
      ]
    },
    "8": {
      "title": "Typage par contrat et coercition automatique",
      "summary": "Transformez des entrées chaîne/nombre brutes en variables fortement typées qui maintiennent leur type au fil des réaffectations.",
      "body": "<p>Attacher <code>~Type</code> (<code>Int</code>, <code>Float</code>, <code>String</code>, <code>Bool</code>) à une variable convertit automatiquement les valeurs entrantes et maintient ce contrat actif à chaque affectation future :</p>\n      <pre><code class=\"language-kuroba\">ivar~Int retries = \"3\";    ~~ Stored as Int 3\nretries = 4.9;             ~~ Truncated to Int 4\nivar~Bool online = \"TRUE\"; ~~ Stored as Bool TRUE</code></pre>\n      <p><strong>Défi :</strong> Partez des valeurs de configuration brutes <code>rawPlayers = \"12\"</code>, <code>rawTick = \"62.5\"</code> et <code>rawRanked = 1</code>. Déclarez les variables à contrat typé <code>maxPlayers</code> (<code>Int</code>), <code>tickRate</code> (<code>Float</code>) et <code>rankedMode</code> (<code>Bool</code>) initialisées depuis ces entrées brutes, puis augmentez <code>maxPlayers</code> de <code>4</code>.</p>",
      "hint": "Attachez ~Int, ~Float et ~Bool lors de la déclaration de maxPlayers, tickRate et rankedMode à partir des variables brutes.",
      "checks": [
        "maxPlayers impose un contrat Int sur les réaffectations futures",
        "maxPlayers vaut 16",
        "tickRate est Float 62.5 et rankedMode est Bool TRUE"
      ]
    },
    "9": {
      "title": "Contrats stricts non nullables",
      "summary": "Renforcez les variables critiques pour rejeter NULL à l'exécution plutôt que de le laisser se propager silencieusement.",
      "body": "<p>Une variable typée normale comme <code>ivar~String host</code> autorise toujours <code>NULL</code>. Entourer le type de parenthèses <code>~(Type)</code> impose un <strong>contrat strict non nullable</strong> :</p>\n      <pre><code class=\"language-kuroba\">ivar~String optionalTag = NULL;  ~~ OK (nullable)\nivar~(String) primaryHost = \"db.local\";\n~~ primaryHost = NULL;           ~~ [TypeError]!</code></pre>\n      <p><strong>Défi :</strong> Déclarez une configuration de base de données avec :</p>\n      <ul>\n        <li>Une variable non nullable <code>dbHost</code> égale à <code>\"127.0.0.1\"</code>.</li>\n        <li>Une variable non nullable <code>dbPort</code> convertie depuis <code>\"5432\"</code> en <code>Int</code>.</li>\n        <li>Une variable nullable <code>String</code> nommée <code>dbPassword</code> initialisée à <code>NULL</code>.</li>\n      </ul>",
      "hint": "Utilisez ~(String) et ~(Int) pour les deux paramètres requis, et le type nullable ~String pour dbPassword.",
      "checks": [
        "dbHost == \"127.0.0.1\", dbPort == 5432 (Int) et dbPassword vaut NULL",
        "dbHost et dbPort rejettent tous deux les affectations de NULL à l'exécution"
      ]
    },
    "10": {
      "title": "Transtypage préfixe à la volée",
      "summary": "Convertissez des opérandes dans des expressions arithmétiques sans altérer les variables d'origine.",
      "body": "<p>En Kuroba, si l'un des côtés de <code>+</code> est un <code>String</code>, <code>+</code> effectue une concaténation de chaînes (<code>\"10\" + 5</code> &rarr; <code>\"105\"</code>). Pour calculer numériquement sans modifier les variables sources, transtypez chaque expression avec <code>[Type]</code> :</p>\n      <pre><code class=\"language-kuroba\">ivar a = \"8\";\nivar b = \"2.5\";\nivar prod = [Int]a * [Float]b; ~~ 20.0 (a is still \"8\")</code></pre>\n      <p><strong>Défi :</strong> Déclarez trois variables <code>String</code> : <code>subtotal = \"250\"</code>, <code>shipping = \"50\"</code> et <code>discount = \"12.5\"</code>. À l'aide de transtypages préfixes dans l'expression, calculez <code>grandTotal</code> comme <code>subtotal + shipping - discount</code> (<code>Float</code> <code>287.5</code>) tout en conservant les trois variables sources en tant que <code>String</code>.</p>",
      "hint": "Transtypez chaque variable String en Float dans l'expression avant d'additionner et de soustraire.",
      "checks": [
        "subtotal, shipping et discount restent des String intacts",
        "grandTotal est Float 287.5"
      ]
    },
    "11": {
      "title": "Retypage dynamique en place",
      "summary": "Faites migrer une variable active d'un contrat de type imposé à un autre en cours d'exécution.",
      "body": "<p>Que faire si une variable commence comme code numérique et doit ensuite devenir une étiquette formatée ? Préfixer directement la cible d'affectation modifie le contrat de la variable en place :</p>\n      <pre><code class=\"language-kuroba\">ivar~Int slot = 1;\n[String]slot = \"ARCHIVED\"; ~~ 'slot' now enforces ~String!</code></pre>\n      <p><strong>Défi :</strong> Déclarez <code>signal</code> avec un contrat <code>Int</code> initialisé à <code>404</code>. Doublez sa valeur numérique (<code>808</code>), puis faites passer <code>signal</code> en place vers un contrat <code>String</code> contenant <code>\"ERR-808\"</code>.</p>",
      "hint": "Doublez d'abord signal, puis préfixez la cible d'affectation avec [String] pour que signal passe de ~Int à ~String.",
      "checks": [
        "signal vaut maintenant String \"ERR-808\"",
        "signal impose désormais un contrat String aux affectations suivantes"
      ]
    },
    "12": {
      "title": "Introspection à l'exécution avec is",
      "summary": "Inspectez les types à l'exécution, la nullité et l'état de verrouillage des variables sans provoquer d'erreur.",
      "body": "<p>L'opérateur <code>is</code> teste le type d'une valeur à l'exécution ou l'état de verrouillage d'une variable, et renvoie <code>TRUE</code> ou <code>FALSE</code> :</p>\n      <pre><code class=\"language-kuroba\">pasteLn(3.14 is Float);    ~~ TRUE\npasteLn(NULL is NULL);     ~~ TRUE\npasteLn(MY_CONST is lock); ~~ TRUE</code></pre>\n      <p><strong>Défi :</strong> Déclarez <code>latency = 14.2</code>, <code>fallbackIp = NULL</code>, la variable scellée <code>API_SECRET = \"k9-secret\"</code> et la variable mutable <code>tempBuffer = 0</code>. Calculez ensuite un booléen <code>auditPassed</code> avec des vérifications <code>is</code> contrôlant les quatre conditions à la fois : <code>latency</code> est un <code>Float</code>, <code>fallbackIp</code> vaut <code>NULL</code>, <code>API_SECRET</code> est verrouillée et <code>tempBuffer</code> est déverrouillée.</p>",
      "hint": "Combinez les quatre expressions is (is Float, is NULL, is lock, is unlock) avec &&.",
      "checks": [
        "Utilise is Float, is NULL, is lock et is unlock",
        "API_SECRET est verrouillée et auditPassed vaut TRUE"
      ]
    },
    "13": {
      "title": "Validateur de boîte noire de vol",
      "summary": "Défi Boss : Convertissez la télémétrie brute, imposez la sûreté non nullable, retypez les codes d'état et scellez la boîte noire.",
      "body": "<p><strong>Scénario Boss :</strong> Traitez la télémétrie brute d'un aéronef de zéro :</p>\n      <ul>\n        <li>Partez des chaînes brutes <code>rawFlight = \"KR-77\"</code>, <code>rawAlt = \"10400\"</code> et <code>rawClimb = \"250.5\"</code>.</li>\n        <li>Créez une chaîne stricte <strong>non nullable</strong> <code>flightCode</code> à partir de <code>rawFlight</code>.</li>\n        <li>Calculez une variable typée <code>Float</code> nommée <code>targetAltitude</code> égale à la somme numérique de <code>rawAlt</code> et <code>rawClimb</code> (<code>10650.5</code>).</li>\n        <li>Démarrez <code>statusReg</code> en tant que <code>Int</code> typé égal à <code>1</code> ; lorsque <code>targetAltitude &gt; 10000</code>, retypez <code>statusReg</code> en place en <code>String</code> contenant <code>\"CRUISE\"</code>.</li>\n        <li>Déclarez la variable scellée <code>blackboxSeal = \"EMPTY\"</code>, mettez-la à jour vers <code>\"KR-77@10650.5:CRUISE\"</code> (en terminant scellée) et affichez-la.</li>\n      </ul>",
      "hint": "Imposez ~(String) sur flightCode, transtypez rawAlt et rawClimb en Float, retypez statusReg avec [String] et déverrouillez blackboxSeal avant d'y écrire.",
      "checks": [
        "flightCode est non nullable et vaut \"KR-77\"",
        "targetAltitude est Float 10650.5 et statusReg a été retypée en String \"CRUISE\"",
        "blackboxSeal vaut \"KR-77@10650.5:CRUISE\" et est verrouillée",
        "Affiche le résumé scellé de la boîte noire"
      ]
    },
    "14": {
      "title": "Arithmétique d'horloge et opérateurs composés",
      "summary": "Utilisez la division entière, le modulo % et les opérateurs composés pour décomposer des secondes brutes en éléments d'horloge.",
      "body": "<p>La division entière <code>/</code> entre deux <code>Int</code> tronque vers zéro, et <code>%</code> renvoie le reste. Les opérateurs composés (<code>+=</code>, <code>-=</code>, <code>*=</code>, <code>/=</code>, <code>%=</code>) ainsi que <code>++</code> / <code>--</code> modifient les variables de façon concise :</p>\n      <pre><code class=\"language-kuroba\">ivar total = 130;\nivar dozens = total / 12;   ~~ 10\nivar leftover = total % 12; ~~ 10</code></pre>\n      <p><strong>Défi :</strong> Initialisez <code>totalSeconds = 3665</code>, ajoutez une pénalité de <code>62</code> secondes, soustrayez <code>1</code> seconde de bonus (pour atteindre <code>3726</code>), puis décomposez <code>totalSeconds</code> en variables entières <code>hours</code>, <code>minutes</code> (<code>0..59</code>) et <code>seconds</code> (<code>0..59</code>).</p>",
      "hint": "1 heure correspond à 3600 secondes. Extrayez les heures avec / 3600, puis répartissez le reste % 3600 en minutes et secondes.",
      "checks": [
        "totalSeconds mis à jour à 3726",
        "Décomposition exacte : hours == 1, minutes == 2, seconds == 6"
      ]
    },
    "15": {
      "title": "Précédence booléenne et règles d'accès",
      "summary": "Traduisez des règles d'autorisation concrètes en logique booléenne précise.",
      "body": "<p>Le NON logique <code>!</code> a la priorité la plus forte, suivi de <code>&amp;&amp;</code> (ET), puis de <code>||</code> (OU). Utilisez des parenthèses dès que vous regroupez une condition OU à l'intérieur d'une règle ET :</p>\n      <pre><code class=\"language-kuroba\">~~ Wrong: a && b || c  means (a && b) || c\n~~ Right: a && (b || c)</code></pre>\n      <p><strong>Défi :</strong> Implémentez <code>canDeploy(ivar testsGreen, ivar isHotfix, ivar hasApproval, ivar freezeActive)</code> renvoyant un <code>Bool</code> :</p>\n      <ul>\n        <li>Lorsque <code>freezeActive</code> est vrai, le déploiement est autorisé <strong>uniquement</strong> si <code>isHotfix</code> et <code>hasApproval</code> sont tous deux vrais.</li>\n        <li>Sinon, le déploiement exige que <code>testsGreen</code> soit vrai ET qu'au moins un de <code>hasApproval</code> ou <code>isHotfix</code> soit vrai.</li>\n      </ul>",
      "hint": "Traitez d'abord freezeActive (en renvoyant isHotfix && hasApproval), sinon renvoyez testsGreen && (hasApproval || isHotfix).",
      "checks": [
        "Fenêtre normale : exige testsGreen et (hasApproval ou isHotfix)",
        "Fenêtre de gel : bloque les déploiements normaux, autorise les correctifs approuvés"
      ]
    },
    "16": {
      "title": "Conditions multi-branches (if / elif / else)",
      "summary": "Ordonnez soigneusement vos vérifications de seuils dans des chaînes if / elif / else.",
      "body": "<p>Dans une chaîne <code>if ... elif ... else ... end</code>, Kuroba exécute la <strong>première</strong> branche dont la condition est vraie et ignore les suivantes :</p>\n      <pre><code class=\"language-kuroba\">if (ms &lt; 20) then\n    tier = \"Ultra\";\nelif (ms &lt; 60) then\n    tier = \"Good\";\nelse\n    tier = \"Lag\";\nend</code></pre>\n      <p><strong>Défi :</strong> Implémentez <code>shippingFee(ivar weightKg)</code> selon ce barème progressif :</p>\n      <ul>\n        <li><code>weightKg &lt;= 0</code> &rarr; <code>0</code></li>\n        <li><code>0 &lt; weightKg &lt;= 2</code> &rarr; <code>5</code></li>\n        <li><code>2 &lt; weightKg &lt;= 10</code> &rarr; <code>12</code></li>\n        <li>Au-dessus de <code>10</code> kg &rarr; <code>25</code></li>\n      </ul>",
      "hint": "Vérifiez d'abord les plus petites bornes supérieures (<= 0, puis <= 2, puis <= 10, puis else).",
      "checks": [
        "Gère les poids nuls ou négatifs -> 0",
        "Renvoie 5 pour (0..2], 12 pour (2..10] et 25 au-dessus de 10"
      ]
    },
    "17": {
      "title": "Filtrage par motifs avec switch / case",
      "summary": "Aiguillez proprement des opcodes avec switch et capturez les entrées inconnues avec la branche par défaut ~.",
      "body": "<p><code>switch</code> évalue une expression une seule fois et la compare aux blocs <code>case</code>, en se rabattant sur <code>case ~ then</code> lorsqu'aucun autre cas ne correspond :</p>\n      <pre><code class=\"language-kuroba\">switch grade then\n    case \"A\" then bonus = 100; break; end\n    case \"B\" then bonus = 50; break; end\n    case ~ then bonus = 0; end\nend</code></pre>\n      <p><strong>Défi :</strong> Écrivez une fonction <code>execOpcode(ivar op, ivar a, ivar b)</code> utilisant un bloc <code>switch</code> sur <code>op</code> :</p>\n      <ul>\n        <li><code>\"ADD\"</code> &rarr; <code>a + b</code></li>\n        <li><code>\"SUB\"</code> &rarr; <code>a - b</code></li>\n        <li><code>\"MUL\"</code> &rarr; <code>a * b</code></li>\n        <li>Tout autre opcode &rarr; <code>-1</code></li>\n      </ul>",
      "hint": "Comparez chaque chaîne d'opcode dans switch op then, et utilisez case ~ then pour les opcodes inconnus.",
      "checks": [
        "Utilise switch et la branche par défaut case ~",
        "Évalue correctement ADD, SUB, MUL et les opcodes inconnus"
      ]
    },
    "18": {
      "title": "switch multi-valeurs & Wildcards partiels",
      "summary": "Teste plusieurs coordonnées d’un coup avec switch x, y, les wildcards partiels ~ et le défaut universel case ~.",
      "body": "<p>Un seul bloc <code>switch</code> peut tester jusqu’à <strong>16 valeurs séparées par des virgules</strong>. Utilise <code>~</code> sur n’importe quelle position comme wildcard partiel (valeur ignorée), et <code>case ~ then</code> seul comme défaut universel :</p>\n      <pre><code class=\"language-kuroba\">switch x, y then\n    case 0, 0 then return \"origin\"; end\n    case 0, ~ then return \"y-axis\"; end\n    case ~, 0 then return \"x-axis\"; end\n    case ~ then return \"other\"; end\nend</code></pre>\n      <p><strong>Défi :</strong> Écris une fonction <code>classifyPoint(x, y)</code> utilisant <code>switch x, y</code> qui retourne :</p>\n      <ul>\n        <li><code>\"origin\"</code> quand <code>x == 0</code> et <code>y == 0</code>,</li>\n        <li><code>\"y-axis\"</code> quand <code>x == 0</code> et <code>y</code> vaut n’importe quoi d’autre,</li>\n        <li><code>\"x-axis\"</code> quand <code>y == 0</code> et <code>x</code> vaut n’importe quoi d’autre,</li>\n        <li><code>\"field\"</code> pour tous les autres points via <code>case ~ then</code>.</li>\n      </ul>",
      "hint": "Utilise switch x, y then avec case 0, 0, case 0, ~, case ~, 0 et case ~ then.",
      "checks": [
        "Utilise switch multi-valeurs avec des wildcards partiels ~",
        "Classe correctement (0,0), (0,5), (3,0) et (4,7)"
      ]
    },
    "19": {
      "title": "Convergence itérative (while & do ... while)",
      "summary": "Simulez des processus étape par étape dont le nombre d'itérations est inconnu à l'avance.",
      "body": "<p>Utilisez <code>while (cond) then ... end</code> lorsqu'une boucle peut s'exécuter zéro ou plusieurs fois, et <code>do then ... while (cond);</code> lorsque le corps doit s'exécuter au moins une fois :</p>\n      <pre><code class=\"language-kuroba\">ivar n = 100;\nwhile (n &gt; 1) then\n    n /= 2;\nend</code></pre>\n      <p><strong>Défi :</strong> Implémentez le compteur d'étapes de Collatz <code>collatzSteps(ivar n)</code> : tant que <code>n &gt; 1</code>, divisez <code>n</code> par <code>2</code> s'il est pair, ou remplacez <code>n</code> par <code>n * 3 + 1</code> s'il est impair. Renvoyez le nombre d'étapes nécessaires pour atteindre <code>1</code> (<code>1</code> prend <code>0</code> étape ; <code>6</code> prend <code>8</code> étapes).</p>",
      "hint": "Testez la parité avec n % 2 == 0 dans une boucle while (n > 1) et incrémentez un compteur d'étapes à chaque itération.",
      "checks": [
        "collatzSteps(1) == 0, collatzSteps(6) == 8, collatzSteps(27) == 111"
      ]
    },
    "20": {
      "title": "Contrôle de boucle avec for, skip et break",
      "summary": "Filtrez proprement des séquences bruitées avec skip; et interrompez sur seuil critique avec break;.",
      "body": "<p>Dans les boucles <code>for</code> et <code>while</code>, <code>skip;</code> passe immédiatement à l'itération suivante, tandis que <code>break;</code> quitte complètement la boucle :</p>\n      <pre><code class=\"language-kuroba\">for (ivar i = 0; i &lt; 10; i++) then\n    if (i == 4) then skip; end\n    if (i == 8) then break; end\nend</code></pre>\n      <p><strong>Défi :</strong> Écrivez <code>scanReactor(ivar limit)</code> qui parcourt les entiers <code>tick</code> de <code>1</code> à <code>limit</code> (inclus) en accumulant dans <code>energy = 0</code> :</p>\n      <ul>\n        <li>Ignorez les ticks de calibration divisibles par <code>4</code> avec <code>skip;</code>.</li>\n        <li>Ajoutez <code>tick * 5</code> à <code>energy</code> sur les ticks valides.</li>\n        <li>Dès que <code>energy</code> dépasse strictement <code>100</code>, arrêtez immédiatement avec <code>break;</code> et renvoyez <code>energy</code>.</li>\n      </ul>",
      "hint": "Vérifiez d'abord la divisibilité par 4 (skip;), puis ajoutez tick * 5 à energy, et vérifiez si energy > 100 pour faire break;.",
      "checks": [
        "Utilise for, skip; et break;",
        "scanReactor(5) == 55 et scanReactor(20) s'arrête prématurément à 120"
      ]
    },
    "21": {
      "title": "Calculateur de vagues de donjon",
      "summary": "Défi Boss : Combinez boucles, filtrage par motifs, skip et arrêt anticipé.",
      "body": "<p><strong>Scénario Boss :</strong> Implémentez <code>scoreDungeon(ivar waves, ivar cursedWave)</code> simulant les vagues <code>1</code> à <code>waves</code> :</p>\n      <ul>\n        <li>Commencez avec <code>hp = 100</code> et <code>gold = 0</code>.</li>\n        <li>Si le numéro de la vague courante est égal à <code>cursedWave</code>, ignorez complètement cette vague !</li>\n        <li>Classez la vague selon <code>w % 4</code> à l'aide de <code>switch</code> :\n          <ul>\n            <li><code>0</code> (Vague Boss) : coûte <code>35</code> HP et rapporte <code>50</code> pièces d'or.</li>\n            <li><code>2</code> (Vague Piège) : coûte <code>20</code> HP et rapporte <code>10</code> pièces d'or.</li>\n            <li>Toutes les autres vagues : coûtent <code>5</code> HP et rapportent <code>15</code> pièces d'or.</li>\n          </ul>\n        </li>\n        <li>Si <code>hp &lt;= 0</code> après avoir subi les dégâts de la vague, quittez immédiatement la boucle sans attribuer l'or de cette vague et renvoyez le total <code>gold</code> accumulé jusque-là.</li>\n      </ul>",
      "hint": "Soustrayez les dégâts de la vague à hp et vérifiez hp <= 0 pour faire break AVANT d'ajouter la récompense en or de cette vague.",
      "checks": [
        "Utilise switch / case ~ et skip",
        "Survit à 8 vagues lorsque la vague 4 est ignorée -> 130 pièces d'or",
        "S'arrête avant d'attribuer l'or sur une vague fatale (12 vagues, aucun skip -> 130 pièces d'or)"
      ]
    },
    "22": {
      "title": "Listes dynamiques",
      "summary": "Manipulez des tableaux indexés à partir de 0 avec .push(), .pop(), .peek() et .count().",
      "body": "<p>Les listes s'agrandissent et se réduisent dynamiquement :</p>\n      <pre><code class=\"language-kuroba\">ivar bag = [\"Torch\", \"Rope\"];\nbag.push(\"Key\");       ~~ Appends at end\nivar top = bag.peek(); ~~ Reads \"Key\" without removing\nivar out = bag.pop();  ~~ Removes and returns \"Key\"</code></pre>\n      <p><strong>Défi :</strong> Écrivez <code>rotateLeft(ivar items)</code> : si <code>items</code> contient 2 éléments ou plus, retirez le premier élément (<code>items.pop(0)</code>) et ajoutez-le à la fin, puis renvoyez <code>items</code>. Créez ensuite <code>belt = [\"Sword\", \"Potion\", \"Bomb\", \"Map\"]</code> et appelez <code>rotateLeft(belt)</code>.</p>",
      "hint": "Vérifiez items.count() >= 2, puis extrayez l'indice 0 avec items.pop(0) et ajoutez-le en fin de liste avec items.push(...).",
      "checks": [
        "Fait pivoter belt -> [\"Potion\", \"Bomb\", \"Map\", \"Sword\"]",
        "Gère en toute sécurité les listes vides et à un seul élément sans planter"
      ]
    },
    "23": {
      "title": "Piles LIFO vs Files FIFO",
      "summary": "Choisissez les contrats ~Stack ou ~Queue pour contrôler l'ordre de retrait sur .pop() et .peek().",
      "body": "<p>Déclarer une collection en tant que <code>ivar~Stack</code> dépile depuis la <strong>fin</strong> (dernier entré, premier sorti), tandis que <code>ivar~Queue</code> défile depuis le <strong>début</strong> (premier entré, premier sorti) :</p>\n      <pre><code class=\"language-kuroba\">ivar~Stack s = [1, 2, 3];\ns.pop(); ~~ 3\n\nivar~Queue q = [1, 2, 3];\nq.pop(); ~~ 1</code></pre>\n      <p><strong>Défi :</strong> Construisez une file d'impression et un historique d'annulation :</p>\n      <ul>\n        <li>Déclarez une file FIFO <code>spooler</code> contenant <code>[\"Spec.pdf\", \"Diagram.png\", \"Invoice.txt\"]</code> et une pile LIFO vide <code>undoStack</code>.</li>\n        <li>Retirez la première tâche de <code>spooler</code> dans <code>firstPrinted</code> et empilez-la sur <code>undoStack</code>.</li>\n        <li>Retirez la deuxième tâche de <code>spooler</code> et empilez-la sur <code>undoStack</code>.</li>\n        <li>Annulez la dernière tâche terminée en dépilant depuis <code>undoStack</code> dans <code>lastUndone</code>.</li>\n      </ul>",
      "hint": "Utilisez ~Queue pour spooler (FIFO) et ~Stack pour undoStack (LIFO).",
      "checks": [
        "firstPrinted == \"Spec.pdf\" et spooler.peek() == \"Invoice.txt\"",
        "lastUndone == \"Diagram.png\" et undoStack contient toujours \"Spec.pdf\""
      ]
    },
    "24": {
      "title": "Tables associatives et clés dynamiques",
      "summary": "Comptez des fréquences et construisez des tables de correspondance avec les littéraux Table et l'indexation par crochets [key].",
      "body": "<p>Les tables stockent des paires clé-valeur. Utilisez <code>tbl.field</code> lorsque la clé est un identifiant connu, et <code>tbl[keyExpr]</code> lorsque la clé provient d'une variable ! Lire une clé absente renvoie <code>NULL</code> :</p>\n      <pre><code class=\"language-kuroba\">ivar counts = {};\nivar word = \"oak\";\nif (counts[word] is NULL) then\n    counts[word] = 1;\nelse\n    counts[word] += 1;\nend</code></pre>\n      <p><strong>Défi :</strong> Écrivez <code>tallyVotes(ivar ballots)</code> renvoyant une <code>Table</code> de fréquences associant chaque nom de candidat à son nombre de voix. Stockez ensuite <code>tallyVotes([\"Aoi\", \"Kenji\", \"Aoi\", \"Ren\", \"Aoi\", \"Kenji\"])</code> dans <code>tally</code>.</p>",
      "hint": "Parcourez ballots ; si res[name] vaut NULL, initialisez-le à 1, sinon incrémentez res[name] += 1.",
      "checks": [
        "Renvoie une Table de fréquences exacte pour chaque candidat",
        "Fonctionne sur n'importe quelle liste d'entrée"
      ]
    },
    "25": {
      "title": "Itération unifiée (for ... in)",
      "summary": "Parcourez proprement les listes indexées et les tables clé-valeur avec des boucles for-in à 1 ou 2 variables.",
      "body": "<p><code>for (... in ...)</code> fonctionne uniformément sur les listes et les tables :</p>\n      <pre><code class=\"language-kuroba\">for (ivar idx, val in myList) then ... end\nfor (ivar key, val in myTable) then ... end</code></pre>\n      <p><strong>Défi :</strong> Déclarez <code>stock = { potion: 4, elixir: 0, arrow: 20, brokenShard: 3, map: 0 }</code> et <code>unitPrices = { potion: 25, elixir: 100, arrow: 2, map: 15 }</code>. Parcourez <code>stock</code> à l'aide d'une boucle clé-valeur <code>for ... in</code> pour calculer :</p>\n      <ul>\n        <li><code>inventoryValue</code> : la valeur totale en or (<code>qty * price</code>, en traitant les prix manquants comme <code>0</code>).</li>\n        <li><code>outOfStockCount</code> : le nombre d'entrées dans <code>stock</code> ayant une quantité égale à <code>0</code>.</li>\n      </ul>",
      "hint": "Faites une boucle for (ivar item, qty in stock) then : comptez les cas où qty == 0, et vérifiez !(unitPrices[item] is NULL) avant de multiplier qty * unitPrices[item].",
      "checks": [
        "Utilise une boucle clé-valeur for (... in ...)",
        "inventoryValue == 140 et outOfStockCount == 2"
      ]
    },
    "26": {
      "title": "Structures imbriquées et inversion en place",
      "summary": "Inversez une liste en place avec <-> et modifiez des cellules profondément imbriquées dans des matrices ou tables.",
      "body": "<p>Les accès chaînés comme <code>grid[r][c]</code> ou <code>squad[i].stats.atk</code> peuvent être lus et modifiés directement. Pour échanger des emplacements indexés avec <code>&lt;-&gt;</code>, utilisez des variables d'indice simples comme <code>arr[left] &lt;-&gt; arr[right];</code> :</p>\n      <pre><code class=\"language-kuroba\">ivar i = 0;\nivar j = 2;\nrow[i] &lt;-&gt; row[j];</code></pre>\n      <p><strong>Défi :</strong></p>\n      <ul>\n        <li>Créez une matrice 3x3 <code>board = [[1, 0, 1], [0, 0, 0], [1, 0, 1]]</code> et modifiez sa cellule centrale à <code>9</code>.</li>\n        <li>Écrivez <code>reverseInPlace(ivar list)</code> qui inverse n'importe quelle <code>List</code> en place à l'aide de <code>&lt;-&gt;</code> (en renvoyant la même instance de liste).</li>\n      </ul>",
      "hint": "Utilisez deux pointeurs left = 0 et right = list.count() - 1 ; tant que left < right, échangez list[left] <-> list[right], puis faites avancer les deux pointeurs.",
      "checks": [
        "Utilise <-> pour échanger les éléments de la liste en place",
        "La cellule centrale de board vaut 9",
        "reverseInPlace modifie correctement la même instance de List"
      ]
    },
    "27": {
      "title": "File de matchmaking et classement d'escouades",
      "summary": "Défi Boss : Extrayez des joueurs d'une file FIFO, calculez le score des escouades et classez-les par ordre décroissant.",
      "body": "<p><strong>Scénario Boss :</strong> Six joueurs attendent dans une file de matchmaking FIFO <code>lobby</code> : <code>Kenji (1200)</code>, <code>Aoi (1350)</code>, <code>Ren (1600)</code>, <code>Sora (1500)</code>, <code>Mika (1100)</code>, <code>Taro (1750)</code> (chaque entrée sous la forme <code>{ name, mmr }</code>) :</p>\n      <ol>\n        <li>Videz <code>lobby</code> deux joueurs à la fois dans <code>teams</code>, en ajoutant <code>{ label: ~\"{p1.name}&amp;{p2.name}\", rating: p1.mmr + p2.mmr }</code>.</li>\n        <li>Triez <code>teams</code> en place par ordre <strong>décroissant</strong> de <code>rating</code> à l'aide de <code>&lt;-&gt;</code> (pensez à stocker les variables d'indice comme <code>ivar next = j + 1;</code> avant d'indexer dans <code>&lt;-&gt;</code>).</li>\n        <li>Affichez le <code>label</code> du duo classé #1.</li>\n      </ol>",
      "hint": "Tant que lobby.count() >= 2, dépilez deux joueurs et ajoutez la table de leur duo dans teams. Triez ensuite teams par ordre décroissant avec des boucles imbriquées et teams[j] <-> teams[next].",
      "checks": [
        "lobby a été entièrement vidé et 3 équipes ont été formées",
        "teams est trié par ordre décroissant : Ren&Sora (3100), Mika&Taro (2850), Kenji&Aoi (2550)",
        "Affiche le duo classé #1 \"Ren&Sora\""
      ]
    },
    "28": {
      "title": "Reprise sur erreur avec try / catch",
      "summary": "Maintenez vos pipelines par lots actifs lorsqu'un enregistrement individuel déclenche une erreur d'exécution.",
      "body": "<p>Les erreurs d'exécution en Kuroba peuvent être interceptées avec <code>try ... catch (ivar err) then ... end</code>, où <code>err</code> est une <code>Table</code> contenant <code>eName</code> (la classe d'erreur) et <code>eContext</code> (le message de diagnostic) :</p>\n      <pre><code class=\"language-kuroba\">try\n    ivar v = myList[999];\ncatch (ivar err) then\n    pasteLn(~\"Caught {err.eName}\"); ~~ Caught IndexError\nend</code></pre>\n      <p><strong>Défi :</strong> Déclarez une liste vide <code>faultLog</code> et écrivez <code>batchAverage(ivar batches)</code> où chaque élément est de la forme <code>{ sum, count }</code>. Additionnez <code>b.sum / b.count</code> sur tous les lots valides ; lorsqu'un lot divise par zéro, capturez l'erreur, ajoutez <code>err.eName</code> dans <code>faultLog</code> et continuez ! Exécutez-la sur <code>[{ sum: 100, count: 4 }, { sum: 50, count: 0 }, { sum: 90, count: 3 }, { sum: 10, count: 0 }]</code> dans <code>totalAvg</code>.</p>",
      "hint": "Placez try / catch À L'INTÉRIEUR de la boucle sur batches afin qu'un élément défaillant n'interrompe pas les suivants.",
      "checks": [
        "totalAvg additionne les lots valides (25 + 30 = 55)",
        "faultLog a enregistré les deux erreurs \"MathError\""
      ]
    },
    "29": {
      "title": "Nettoyage garanti avec finally",
      "summary": "Assurez-vous que les mutex et les compteurs soient toujours restaurés même lorsqu'une opération échoue.",
      "body": "<p>Un bloc <code>finally</code> s'exécute que le corps du <code>try</code> se termine normalement ou lève une exception :</p>\n      <pre><code class=\"language-kuroba\">try\n    riskyCall();\ncatch (ivar e) then\n    handle(e);\nfinally\n    cleanup(); ~~ Always runs\nend</code></pre>\n      <p><strong>Défi :</strong> Déclarez les globales <code>mutexHeld = FALSE</code> et <code>completedRuns = 0</code>, puis écrivez <code>withLock(ivar divisor)</code> à l'aide de <code>try / catch / finally</code> :</p>\n      <ul>\n        <li>Définissez <code>mutexHeld = TRUE</code> à l'entrée, calculez <code>120 / divisor</code> (en retournant <code>0</code> si une erreur est capturée).</li>\n        <li>Dans <code>finally</code>, réinitialisez toujours <code>mutexHeld = FALSE</code> et incrémentez <code>completedRuns++</code>.</li>\n        <li>Appelez <code>withLock(4)</code> et <code>withLock(0)</code> à la fin de votre script.</li>\n      </ul>",
      "hint": "Stockez le résultat dans une variable locale dans try/catch, réinitialisez mutexHeld et incrémentez completedRuns dans finally, puis retournez le résultat après end.",
      "checks": [
        "Utilise try, catch et finally",
        "withLock(4) == 30, withLock(0) == 0, et mutexHeld est toujours libéré"
      ]
    },
    "30": {
      "title": "Validation métier avec throw",
      "summary": "Rejetez les entrées invalides avec des messages throw explicites avant toute corruption d'état.",
      "body": "<p><code>throw &lt;expr&gt;;</code> lève une exception utilisateur dont le message est stocké dans <code>err.eContext</code> :</p>\n      <pre><code class=\"language-kuroba\">if (port &lt; 1 || port &gt; 65535) then\n    throw \"Port out of range\";\nend</code></pre>\n      <p><strong>Défi :</strong> Implémentez <code>registerUser(ivar username, ivar age)</code> :</p>\n      <ul>\n        <li>Si <code>username</code> vaut <code>NULL</code> ou <code>\"\"</code>, levez <code>\"Missing username\"</code>.</li>\n        <li>Si <code>age &lt; 13</code>, levez <code>\"Underage\"</code>.</li>\n        <li>Sinon, retournez <code>{ user: username, age: age, verified: TRUE }</code>.</li>\n      </ul>",
      "hint": "Vérifiez d'abord (username is NULL) || username == \"\", puis vérifiez age < 13.",
      "checks": [
        "Les entrées valides retournent { user, age, verified: TRUE }",
        "Lève les messages exacts sur username NULL/vide et age < 13"
      ]
    },
    "31": {
      "title": "Coffre séquestre atomique",
      "summary": "Défi Boss : Protégez un solde séquestre scellé avec rollback sécurisé et journal d'audit.",
      "body": "<p><strong>Scénario Boss :</strong> Déclarez la variable scellée <code>escrowVault = 1000</code> et la liste vide <code>txHistory</code>, puis écrivez <code>settleEscrow(ivar amount, ivar feeDivisor)</code> :</p>\n      <ul>\n        <li>Dans <code>try</code> : si <code>amount &lt;= 0</code>, levez <code>\"Invalid escrow\"</code> ; calculez les frais entiers <code>fee = amount / feeDivisor</code> ; si <code>amount + fee &gt; escrowVault</code>, levez <code>\"Escrow depleted\"</code>.</li>\n        <li>Si la transaction est valide, déverrouillez et déduisez <code>amount + fee</code> de <code>escrowVault</code>, puis ajoutez <code>\"OK\"</code> à <code>txHistory</code> ; en cas d'erreur dans <code>catch</code>, ajoutez <code>err.eName</code> à <code>txHistory</code> sans modifier <code>escrowVault</code>.</li>\n        <li>Dans <code>finally</code>, assurez-vous que <code>escrowVault</code> soit toujours verrouillé.</li>\n        <li>Exécutez quatre appels : <code>(200, 10)</code>, <code>(100, 0)</code>, <code>(900, 10)</code> et <code>(-5, 2)</code>.</li>\n      </ul>",
      "hint": "Calculez fee et vérifiez que le solde est suffisant AVANT de déverrouiller escrowVault, et appelez escrowVault.lock; dans finally.",
      "checks": [
        "escrowVault vaut 780 et reste scellé",
        "txHistory a enregistré [\"OK\", \"MathError\", \"Exception\", \"Exception\"]"
      ]
    },
    "32": {
      "title": "Signatures typées et arguments par défaut",
      "summary": "Concevez des fonctions flexibles avec des paramètres convertis et des valeurs par défaut pertinentes.",
      "body": "<p>Les fonctions nommées utilisent <code>function name(...) then ... end</code>. Les paramètres acceptent des contrats de type (<code>ivar~Int</code>) et des valeurs littérales par défaut optionnelles :</p>\n      <pre><code class=\"language-kuroba\">function padScore(ivar~String label, ivar~Int pts = 100) then\n    return ~\"{label}:{pts}\";\nend</code></pre>\n      <p><strong>Défi :</strong> Écrivez <code>craftPotion(herb, potency, multiplier)</code> :</p>\n      <ul>\n        <li><code>herb</code> doit être une <code>String</code> <strong>non-nullable</strong>.</li>\n        <li><code>potency</code> et <code>multiplier</code> convertissent leurs entrées en <code>Int</code> et valent par défaut <code>25</code> et <code>1</code>.</li>\n        <li>Retournez <code>~\"{herb}+{potency * multiplier}\"</code>.</li>\n      </ul>",
      "hint": "Utilisez le type non-nullable ~(String) sur le premier paramètre et ~Int avec des valeurs par défaut = sur les deuxième et troisième.",
      "checks": [
        "Accepte 1, 2 ou 3 arguments et convertit les chaînes numériques",
        "Rejette NULL pour le paramètre non-nullable herb"
      ]
    },
    "33": {
      "title": "Lambdas tilde et fermetures lexicales",
      "summary": "Construisez des fabriques de fonctions à état à l'aide de fermetures anonymes function ~(...).",
      "body": "<p>Les lambdas anonymes utilisent <code>function ~(...) then ... end</code> et capturent les variables locales environnantes dans un environnement de fermeture privé :</p>\n      <pre><code class=\"language-kuroba\">function makeScaler(ivar k) then\n    return function ~(ivar x) then return x * k; end;\nend</code></pre>\n      <p><strong>Défi :</strong> Écrivez <code>makeRateLimiter(ivar maxCalls)</code> retournant une lambda sans argument qui renvoie <code>TRUE</code> lors de ses <code>maxCalls</code> premiers appels puis <code>FALSE</code> par la suite, avec un état isolé par limiteur.</p>",
      "hint": "Conservez un compteur local remaining dans makeRateLimiter ; dans la lambda retournée, décrémentez-le tant qu'il est > 0.",
      "checks": [
        "Utilise la syntaxe lambda tilde",
        "Applique des quotas d'appels indépendants par instance de fermeture"
      ]
    },
    "34": {
      "title": "Coercition de fonctions de première classe",
      "summary": "Unifiez des valeurs statiques et des callbacks dynamiques en fournisseurs appelables sans argument.",
      "body": "<p>Lorsqu'une valeur est affectée à <code>ivar~Function</code> (ou convertie via <code>[Function]expr</code>), une fonction existante reste intacte tandis que toute valeur non-fonction est automatiquement enveloppée dans une <strong>fonction accesseur sans argument</strong> qui retourne cette valeur !</p>\n      <pre><code class=\"language-kuroba\">ivar~Function src = 500; ~~ Becomes function ~() -> 500\npasteLn(src());          ~~ 500</code></pre>\n      <p><strong>Défi :</strong> Écrivez <code>readConfig(source, fallback)</code> où les deux paramètres acceptent <em>soit</em> une fonction sans argument SOIT une valeur brute (avec <code>fallback</code> valant par défaut <code>\"DEFAULT\"</code>). Appelez <code>source()</code> ; si elle renvoie <code>NULL</code>, retournez <code>fallback()</code> à la place.</p>",
      "hint": "Annotez les deux paramètres avec ~Function afin que source() et fallback() soient tous deux garantis appelables dans le corps de la fonction.",
      "checks": [
        "Fonctionne de manière transparente avec des littéraux bruts, des lambdas et des valeurs de repli NULL"
      ]
    },
    "35": {
      "title": "Sémantique des fonctions nulles",
      "summary": "Détectez proprement les callbacks sans effet grâce aux règles unifiées de fonction nulle de Kuroba.",
      "body": "<p>Toute fonction <strong>sans argument</strong> ne retournant aucune valeur (corps vide, <code>return;</code>, <code>return NULL;</code> ou <code>ivar~Function cb = NULL;</code>) s'évalue à <code>TRUE</code> aussi bien pour <code>cb is NULL</code> que pour <code>cb == NULL</code>, tout en continuant de satisfaire <code>cb is Function</code> !</p>\n      <pre><code class=\"language-kuroba\">function emptyHook() then end\npasteLn(emptyHook is Function); ~~ TRUE\npasteLn(emptyHook is NULL);     ~~ TRUE</code></pre>\n      <p><strong>Défi :</strong> Écrivez <code>countActiveHooks(ivar hooks)</code> prenant une <code>List</code> de valeurs hétérogènes et retournant combien d'entrées sont des <strong>Functions appelables qui ne sont PAS des fonctions nulles</strong>.</p>",
      "hint": "Pour chaque élément h de hooks, vérifiez à la fois (h is Function) et !(h is NULL).",
      "checks": [
        "Distingue les callbacks actifs de NULL, des fonctions sans effet à 0 argument et des non-fonctions"
      ]
    },
    "36": {
      "title": "Protéger les lambdas avec iconst et isealed",
      "summary": "Empêchez le remplacement non autorisé des références de fonctions critiques.",
      "body": "<p>Les fonctions nommées sont toujours mutables (<code>function f()</code>) ; lorsqu'un callback d'API doit être inviolable ou exiger une autorisation explicite pour être modifié, liez une lambda tilde à <code>iconst</code> ou <code>isealed</code> :</p>\n      <pre><code class=\"language-kuroba\">iconst~Function verifySig = function ~(ivar s) then return s != \"\"; end;\nisealed~Function router = function ~() then return \"v1\"; end;</code></pre>\n      <p><strong>Défi :</strong> Déclarez deux liaisons de lambdas :</p>\n      <ul>\n        <li><code>coreChecksum</code> : une lambda <strong>immuable</strong> prenant <code>(a, b)</code> et retournant <code>a * 31 + b</code>.</li>\n        <li><code>pricingRule</code> : une lambda <strong>scellée</strong> retournant initialement <code>p</code> tel quel, puis autorisée et remplacée une fois pour que <code>pricingRule(p)</code> retourne <code>p - 10</code> (en finissant scellée !).</li>\n      </ul>",
      "hint": "Utilisez iconst~Function pour coreChecksum et isealed~Function pour pricingRule, puis déverrouillez pricingRule avant de la remplacer.",
      "checks": [
        "coreChecksum est verrouillée en permanence et calcule a * 31 + b",
        "pricingRule(50) == 40 et est de nouveau scellée"
      ]
    },
    "37": {
      "title": "Interception à l'exécution (hook et orig)",
      "summary": "Enveloppez une fonction existante sans l'altérer pour borner les entrées et auditer les résultats via orig(...).",
      "body": "<p><code>hook target(...) then ... end</code> intercepte les appels à une fonction existante sans modifier son code source. Dans le corps du hook, <code>orig(...)</code> invoque l'implémentation précédente :</p>\n      <pre><code class=\"language-kuroba\">hook sendPacket(ivar payload) then\n    if (payload == \"\") then return FALSE; end\n    return orig(payload);\nend</code></pre>\n      <p><strong>Défi :</strong> Définissez d'abord une simple fonction <code>computeBonus(ivar level)</code> retournant <code>level * 10</code>. Attachez ensuite un <code>hook</code> sur <code>computeBonus</code> qui borne <code>level</code> dans <code>[0, 10]</code> avant de déléguer à <code>orig(level)</code>, et ajoute un bonus fixe de <code>+5</code> au résultat !</p>",
      "hint": "Ajustez level dans hook computeBonus(ivar level), puis faites return orig(level) + 5;.",
      "checks": [
        "Définit computeBonus retournant level * 10 et l'enveloppe avec hook + orig(...)",
        "Borne les entrées et ajoute +5 : (-3 -> 5, 4 -> 45, 99 -> 105)"
      ]
    },
    "38": {
      "title": "Concurrence coopérative (async, await, yield)",
      "summary": "Lance des fibres concurrentes avec async function, entrelace l’exécution avec yield et attends les résultats avec await.",
      "body": "<p>Préfixer une fonction avec <code>async</code> fait que son appel retourne une <code>Task</code> planifiée sur l’event loop coopérative intégrée de Kuroba :</p>\n      <ul>\n        <li><code>yield;</code> met en pause la fibre courante et rend la main à la prochaine tâche prête.</li>\n        <li><code>await task</code> attend la fin d’une <code>Task</code> et retourne sa valeur — ou re-lève son erreur dans <code>try / catch</code>.</li>\n      </ul>\n      <pre><code class=\"language-kuroba\">async function compute(ivar n) then\n    yield;\n    return n * 2;\nend\nivar t = compute(21); ~~ t is Task\nivar res = await t;   ~~ 42</code></pre>\n      <p><strong>Défi :</strong></p>\n      <ol>\n        <li>Déclare une liste globale <code>ivar~List trace = [];</code>.</li>\n        <li>Écris une <code>async function pulse(ivar tag)</code> qui ajoute <code>~\"{tag}1\"</code> dans <code>trace</code>, appelle <code>yield;</code>, ajoute <code>~\"{tag}2\"</code> dans <code>trace</code>, puis retourne <code>tag</code>.</li>\n        <li>Écris une <code>async function runPair()</code> qui lance <code>pulse(\"A\")</code> et <code>pulse(\"B\")</code> en parallèle, les attend avec <code>await</code>, et retourne <code>~\"{rA}+{rB}\"</code>.</li>\n      </ol>",
      "hint": "Lance les deux tâches avant de faire await : ivar tA = pulse(\"A\"); ivar tB = pulse(\"B\"); puis ivar rA = await tA; ivar rB = await tB;.",
      "checks": [
        "Utilise async function, yield et await",
        "Entrelace A et B coopérativement dans trace et retourne \"A+B\""
      ]
    },
    "39": {
      "title": "Passerelle webhook authentifiée",
      "summary": "Défi Boss : Combinez coercition ~Function, lambdas scellées et hooks d'exécution.",
      "body": "<p><strong>Scénario Boss :</strong> Construisez un pipeline de passerelle API :</p>\n      <ol>\n        <li>Déclarez <code>deniedCount = 0</code> et une variable <code>Function</code> convertie <code>secretProvider</code> initialisée depuis <code>\"KEY-9\"</code>.</li>\n        <li>Déclarez une lambda scellée <code>handleRequest(token, amount)</code> retournant <code>amount * 2</code> si <code>token == secretProvider()</code>, ou <code>-1</code> sinon.</li>\n        <li>Déverrouillez <code>handleRequest</code> et attachez-y un <code>hook</code> qui délègue à <code>orig(token, amount)</code>, incrémente <code>deniedCount</code> lorsque le résultat vaut <code>-1</code> et retourne le résultat (en laissant <code>handleRequest</code> re-scellée !).</li>\n      </ol>",
      "hint": "Utilisez ivar~Function pour secretProvider, isealed~Function pour handleRequest, puis déverrouillez handleRequest juste avant de poser le hook.",
      "checks": [
        "secretProvider est une Function sans argument retournant \"KEY-9\"",
        "handleRequest est re-scellée après le hook",
        "Traite les jetons valides et incrémente deniedCount sur les jetons invalides"
      ]
    },
    "40": {
      "title": "Classes et constructeurs de style C#",
      "summary": "Modélisez des objets à état avec des champs typés, des références this et une instanciation sans new.",
      "body": "<p>Un constructeur de classe porte exactement le même nom que sa classe et s'appelle directement sans <code>new</code> :</p>\n      <pre><code class=\"language-kuroba\">class Timer then\n    public ivar~Int remaining = 0;\n    function Timer(ivar~Int sec) then\n        this.remaining = sec;\n    end\nend\nivar t = Timer(60);</code></pre>\n      <p><strong>Défi :</strong> Implémentez <code>class Wallet</code> :</p>\n      <ul>\n        <li>Champs publics typés <code>owner</code> (<code>String</code>) et <code>credits</code> (<code>Int</code>) initialisés par le constructeur <code>Wallet(owner, credits)</code>.</li>\n        <li>Méthode <code>transferTo(otherWallet, amount)</code> : si <code>amount &gt; 0 &amp;&amp; this.credits &gt;= amount</code>, transférez <code>amount</code> vers <code>otherWallet.credits</code> et retournez <code>TRUE</code> ; sinon laissez les soldes intacts et retournez <code>FALSE</code>.</li>\n      </ul>",
      "hint": "Dans transferTo, modifiez à la fois this.credits -= amount et otherWallet.credits += amount lorsque le transfert est valide.",
      "checks": [
        "Transfère les montants valides et rejette les découverts ou montants non positifs"
      ]
    },
    "41": {
      "title": "Visibilité et frontières d'héritage",
      "summary": "Choisissez entre public, protected, private, isolated et exclusive pour appliquer des contrats d'accès précis.",
      "body": "<p>Chaque modificateur de visibilité contrôle <strong>qui peut lire/écrire</strong> ET <strong>si les sous-classes héritent du champ</strong> :</p>\n      <ul>\n        <li><code>public</code> : Externe + sous-classes.</li>\n        <li><code>protected</code> : Masqué à l'extérieur, hérité et lisible dans les sous-classes.</li>\n        <li><code>private</code> : Lisible uniquement au sein de la classe déclarante elle-même.</li>\n        <li><code>isolated</code> : Privé ET omis des instances filles.</li>\n        <li><code>exclusive</code> : Public sur les instances de la classe déclarante, mais omis des instances filles.</li>\n      </ul>\n      <p><strong>Défi :</strong> Construisez <code>class Account</code> et sa sous-classe <code>class VipAccount from Account</code> :</p>\n      <ul>\n        <li><code>Account</code> possède <code>id = \"ACC-1\"</code> (accessible de l'extérieur), <code>tierMultiplier = 3</code> (masqué à l'extérieur, lisible par les sous-classes), <code>_masterSalt = \"s3cr3t\"</code> (strictement privé à <code>Account</code>) et la méthode <code>checkSalt(s)</code> retournant <code>s == this._masterSalt</code>.</li>\n        <li><code>VipAccount</code> ajoute la méthode <code>calcBonus(pts)</code> retournant <code>pts * this.tierMultiplier</code>.</li>\n      </ul>",
      "hint": "Utilisez public pour id, protected pour tierMultiplier et private pour _masterSalt.",
      "checks": [
        "id est public et VipAccount.calcBonus(10) == 30 via tierMultiplier protégé",
        "L'accès externe à tierMultiplier et _masterSalt est rejeté"
      ]
    },
    "42": {
      "title": "État partagé de classe et fabriques",
      "summary": "Suivez des registres globaux d'instances et des utilitaires statiques sur la classe elle-même avec shared.",
      "body": "<p>Les membres <code>shared</code> résident sur l'objet classe (<code>ClassName.member</code>) plutôt que sur chaque table d'instance :</p>\n      <pre><code class=\"language-kuroba\">class Ticket then\n    shared ivar nextNum = 100;\nend</code></pre>\n      <p><strong>Défi :</strong> Implémentez <code>class ConnectionPool</code> :</p>\n      <ul>\n        <li><code>shared ivar~Int activeCount = 0;</code> et <code>shared iconst~Int MAX_POOL = 2;</code>.</li>\n        <li>Constructeur <code>ConnectionPool()</code> : si <code>activeCount &gt;= MAX_POOL</code>, levez <code>\"Pool exhausted\"</code> ; sinon incrémentez <code>activeCount</code> et définissez <code>this.open = TRUE</code>.</li>\n        <li>Méthode <code>close()</code> : si <code>this.open</code> est vrai, définissez <code>this.open = FALSE</code> et décrémentez <code>activeCount</code> (une double fermeture doit rester sans effet !).</li>\n      </ul>",
      "hint": "Protégez close() avec if (this.open) then ... end afin qu'appeler close() deux fois ne décrémente pas activeCount deux fois.",
      "checks": [
        "Autorise 2 connexions actives et lève \"Pool exhausted\" à la 3e"
      ]
    },
    "43": {
      "title": "Propriétés calculées et validées (get / set)",
      "summary": "Exposez une syntaxe de propriété élégante adossée à des invariants privés et des calculs dérivés.",
      "body": "<p><code>get name then ... end</code> et <code>set name(ivar v) then ... end</code> permettent aux appelants de lire/écrire <code>obj.name</code> tout en exécutant une logique personnalisée en coulisses :</p>\n      <pre><code class=\"language-kuroba\">class Circle then\n    public ivar r = 5;\n    get diameter then return this.r * 2; end\nend</code></pre>\n      <p><strong>Défi :</strong> Implémentez <code>class HealthBar(maxHp)</code> adossée à un champ privé <code>_hp</code> et un champ public <code>maxHp</code> (tous deux initialisés à <code>maxHp</code>) :</p>\n      <ul>\n        <li><code>get hp</code> retourne <code>this._hp</code> ; <code>set hp(v)</code> borne <code>v</code> dans <code>[0, this.maxHp]</code>.</li>\n        <li>Le getter calculé en lecture seule <code>isDead</code> retourne <code>TRUE</code> lorsque <code>this._hp == 0</code>, sinon <code>FALSE</code>.</li>\n      </ul>",
      "hint": "Bornez v entre 0 et this.maxHp dans set hp(ivar~Int v), et ajoutez get isDead then return this._hp == 0; end.",
      "checks": [
        "Borne hp dans [0, maxHp] et met à jour le getter calculé isDead"
      ]
    },
    "44": {
      "title": "Héritage et liaison polymorphique",
      "summary": "Chaînez les constructeurs de superclasse avec base(...) et redéfinissez proprement les méthodes dans les sous-classes.",
      "body": "<p>Les sous-classes se déclarent avec <code>class Sub from Super then</code>, initialisent l'état hérité via <code>base(...)</code> et redéfinissent des méthodes tout en continuant de satisfaire <code>instance is Super</code>.</p>\n      <p><strong>Défi :</strong> Définissez la classe de base <code>Employee(name, basePay)</code> dont <code>monthlyPay()</code> retourne <code>this.basePay</code>, et la sous-classe <code>Engineer from Employee</code> :</p>\n      <ul>\n        <li>Constructeur <code>Engineer(name, basePay, commits)</code> chaînant <code>base(name, basePay)</code> et stockant <code>this.commits = commits</code>.</li>\n        <li>Redéfinissez <code>monthlyPay()</code> pour retourner <code>this.basePay + this.commits * 50</code>.</li>\n      </ul>",
      "hint": "Appelez base(name, basePay); dans function Engineer(...) et redéfinissez function monthlyPay().",
      "checks": [
        "Une instance d'Engineer satisfait à la fois is Engineer et is Employee"
      ]
    },
    "45": {
      "title": "Interfaces et énumérations d'états",
      "summary": "Combinez des machines à états enum indexées à 0 avec des contrats d'interfaces polymorphiques.",
      "body": "<p><code>enum</code> crée un ensemble immuable d'états nommés indexés à 0, et <code>interface</code> + <code>as</code> marque les classes avec des contrats comportementaux vérifiables :</p>\n      <pre><code class=\"language-kuroba\">enum Phase then WARMUP, LIVE, ENDED end ~~ 0, 1, 2\ninterface IPlugin then function run(); end\nclass Logger as IPlugin then ... end</code></pre>\n      <p><strong>Défi :</strong></p>\n      <ul>\n        <li>Déclarez <code>enum OrderState then PENDING, PAID, SHIPPED end</code>.</li>\n        <li>Déclarez <code>interface IBillable then function totalCents(); end</code>.</li>\n        <li>Implémentez <code>class Order as IBillable</code> démarrant à <code>OrderState.PENDING</code>, avec le constructeur <code>Order(cents)</code>, <code>totalCents()</code> retournant le montant, et <code>advance()</code> faisant passer <code>PENDING &rarr; PAID &rarr; SHIPPED</code> (plafonné à <code>SHIPPED</code>).</li>\n      </ul>",
      "hint": "Comme les valeurs d'enum sont 0, 1, 2, advance() peut incrémenter this.state tant que this.state < OrderState.SHIPPED.",
      "checks": [
        "Les membres de OrderState valent 0, 1, 2 et satisfont is OrderState",
        "Order satisfait is IBillable et effectue les transitions PENDING -> PAID -> SHIPPED -> SHIPPED"
      ]
    },
    "46": {
      "title": "toString() et surcharge d'opérateurs",
      "summary": "Dotez vos objets valeurs personnalisés d'une sémantique native d'arithmétique, de comparaison et de formatage texte.",
      "body": "<p>Les classes peuvent surcharger <code>operator +</code>, <code>-</code>, <code>*</code>, <code>/</code>, <code>%</code>, <code>==</code>, <code>&lt;</code>, <code>&gt;</code>, l'unaire <code>operator -()</code> et <code>function toString()</code> :</p>\n      <pre><code class=\"language-kuroba\">class Meter then\n    public ivar~Int m = 0;\n    function Meter(ivar~Int m) then this.m = m; end\n    operator +(ivar o) then return Meter(this.m + o.m); end\n    operator &lt;(ivar o) then return this.m &lt; o.m; end\n    function toString() then return ~\"{this.m}m\"; end\nend</code></pre>\n      <p><strong>Défi :</strong> Implémentez <code>class Money(cents)</code> représentant une devise en centimes entiers :</p>\n      <ul>\n        <li>Surchargez <code>+</code> et <code>-</code> (entre deux objets <code>Money</code>), <code>*</code> (multipliant <code>Money * Int</code>), <code>==</code> et <code>&lt;</code>.</li>\n        <li>Implémentez <code>toString()</code> formatant <code>250</code> en <code>\"$2.50\"</code> et <code>1005</code> en <code>\"$10.05\"</code> (ajoutez un zéro devant les centimes à un seul chiffre !).</li>\n      </ul>",
      "hint": "Calculez dollars = this.cents / 100 et rem = this.cents % 100 ; si rem < 10, formatez avec un 0 devant rem.",
      "checks": [
        "Prend en charge +, -, *, +=, ==, !=, <, >= entre instances de Money",
        "toString() complète par un zéro les centimes à un chiffre ($10.05) et formate ceux à deux chiffres ($2.50)"
      ]
    },
    "47": {
      "title": "Bouclier de combat et télémétrie vectorielle",
      "summary": "Défi Boss : Réunissez héritage, interfaces, surcharge d'opérateurs, accesseurs et hooks sur méthodes de classe.",
      "body": "<p><strong>Scénario Boss :</strong> Construisez de zéro un système d'unités de combat en arène :</p>\n      <ol>\n        <li><code>class Vec2(x, y)</code> avec <code>operator +</code>, <code>operator ==</code> et <code>toString()</code> retournant <code>~\"({this.x},{this.y})\"</code>.</li>\n        <li><code>interface ITargetable then function hit(ivar~Int dmg); end</code>.</li>\n        <li><code>class Unit as ITargetable</code> avec <code>pos</code> public, <code>_hp</code> protégé, le getter <code>get hp</code>, <code>move(deltaVec)</code> ajoutant <code>deltaVec</code> à <code>this.pos</code>, et <code>hit(dmg)</code> soustrayant <code>dmg</code> (borné à <code>0</code>) et retournant <code>this._hp</code>.</li>\n        <li>Sous-classe <code>Mech from Unit</code> avec le constructeur <code>Mech(startPos, hp)</code> et <code>toString()</code> retournant <code>~\"Mech@{this.pos}[{this.hp}]\"</code>.</li>\n        <li>Attachez <code>hook Mech.hit(dmg)</code> absorbant <code>10</code> points de dégâts d'armure fixes (minimum <code>0</code>) avant d'appeler <code>orig(...)</code>.</li>\n      </ol>",
      "hint": "Assurez-vous que Mech hérite de Unit, redéfinit toString(), et que hook Mech.hit réduit dmg de 10 (borné >= 0) avant d'appeler orig(reduced).",
      "checks": [
        "Mech satisfait is Mech, is Unit et is ITargetable",
        "Le déplacement utilise operator+ de Vec2, le hook d'armure absorbe 10 dégâts et toString() formate l'état"
      ]
    },
    "48": {
      "title": "Espaces de noms et imports sélectifs de sous-modules (import)",
      "summary": "Définissez des espaces de noms avec sous-modules et importez proprement le code racine ainsi que les sous-modules choisis dans la portée.",
      "body": "<p>Utilisez <code>import Pkg;</code> pour lier directement dans la portée les membres racine d'un module et tous ses sous-modules, ou <code>import Pkg ~Sub;</code> / <code>import Pkg ~(Sub1, Sub2);</code> pour lier les membres racine plus uniquement les sous-modules sélectionnés :</p>\n      <pre><code class=\"language-kuroba\">import Std ~Math;\nimport Std ~(Path, Json);</code></pre>\n      <p><strong>Défi :</strong> Importez <code>Math</code> depuis <code>Std</code> et <code>Path</code> depuis <code>Std</code>. Définissez un <code>namespace BillingMod</code> avec <code>iconst tax = 15;</code> et <code>function roundCents(ivar v)</code> retournant <code>Math.round(v)</code>, ainsi qu'un sous-module <code>namespace BillingMod ~Check</code> avec <code>function isCsv(ivar f)</code> retournant <code>Path.extname(f) == \".csv\"</code>. Exécutez <code>import BillingMod ~Check;</code>, puis calculez <code>finalBill = roundCents(Math.sqrt(200) * 10) + tax + [Int](Check.isCsv(\"report.csv\"))</code> (<code>157</code>).</p>",
      "hint": "Définissez namespace BillingMod then ... end et namespace BillingMod ~Check then ... end, puis import BillingMod ~Check; (expose tax/roundCents à la racine + Check).",
      "checks": [
        "Utilise l'import sélectif de sous-module sur BillingMod",
        "finalBill calcule 141 + 15 + 1 = 157"
      ]
    },
    "49": {
      "title": "Pipelines numériques et textuels (Std.Math, Std.String)",
      "summary": "Combinez géométrie et bornage de Math avec l'analyse et la normalisation de String.",
      "body": "<p><code>Std.Math</code> fournit <code>abs</code>, <code>min</code>, <code>max</code>, <code>clamp</code>, <code>floor</code>, <code>ceil</code>, <code>round</code>, <code>sqrt</code>, <code>lerp</code> et <code>dist</code>. <code>Std.String</code> fournit <code>trim</code>, <code>upper</code>, <code>lower</code>, <code>split</code>, <code>join</code>, <code>replace</code>, <code>contains</code>, <code>startsWith</code>, <code>endsWith</code>, <code>count</code> et <code>slice</code>.</p>\n      <p><strong>Défi :</strong> Importez <code>Math</code> et <code>String</code> depuis <code>Std</code>, et écrivez <code>normalizeSlug(ivar rawTitle, ivar~Int maxLen)</code> :</p>\n      <ol>\n        <li>Supprimez les espaces en début et fin de chaîne, convertissez en minuscules et remplacez les espaces par des tirets <code>\"-\"</code>.</li>\n        <li>Bornez <code>maxLen</code> dans <code>[4, 32]</code> via <code>Math.clamp</code> ; si le slug dépasse cette limite, tronquez-le avec <code>String.slice</code>.</li>\n      </ol>",
      "hint": "Chaînez String.trim -> String.lower -> String.replace(..., \" \", \"-\"), bornez maxLen entre 4 et 32, puis utilisez slice si String.count(s) > limit.",
      "checks": [
        "Normalise et découpe à la longueur bornée (\"tour-of-kuroba\")",
        "Remonte un maxLen trop petit à 4 et laisse intacts les slugs courts"
      ]
    },
    "50": {
      "title": "Rotation de fichiers et horodatages (Std.IO, Std.Time)",
      "summary": "Persistez des journaux formatés sur le système de fichiers, relisez-les et nettoyez les archives vides.",
      "body": "<p><code>Std.IO</code> offre la persistance synchrone de fichiers (<code>filePaste</code>, <code>filePasteLn</code>, <code>fileAppend</code>, <code>fileCopy</code>, <code>fileExists</code>, <code>fileKill</code>), et <code>Std.Time.format(ms)</code> formate des millisecondes en <code>\"MM:SS\"</code>.</p>\n      <p><strong>Défi :</strong> Importez <code>Time</code>, <code>IO</code> et <code>String</code> depuis <code>Std</code>, et écrivez <code>archiveEvents(ivar path, ivar events)</code> où chaque élément de <code>events</code> est <code>{ ms, tag }</code> :</p>\n      <ul>\n        <li>Si <code>events.count() == 0</code>, supprimez <code>path</code> avec <code>IO.File.kill</code> et retournez <code>\"\"</code>.</li>\n        <li>Sinon, écrivez les entrées formatées en <code>\"[MM:SS] TAG\"</code> (avec <code>tag</code> en majuscules), jointes par <code>\" | \"</code>, dans <code>path</code> et retournez la chaîne relue via <code>IO.File.copy(path)</code>.</li>\n      </ul>",
      "hint": "Traitez d'abord events.count() == 0 avec IO.File.kill(path) ; sinon construisez une liste d'entrées \"[MM:SS] TAG\", joignez-les avec \" | \", enregistrez via IO.File.paste et retournez IO.File.copy(path).",
      "checks": [
        "Écrit les entrées de journal formatées sur le disque et nettoie lors d'un appel avec events vide"
      ]
    },
    "51": {
      "title": "Génération procédurale avec graine et persistance JSON (Std)",
      "summary": "Générez des tables de butin reproductibles avec Random.seed et sérialisez l'état avec Json.",
      "body": "<p><code>Std.Random</code> sépare l'aléatoire déterministe de jeu de <code>Math</code>, tandis que <code>Std.Json</code> analyse, valide, formate et persiste des données structurées :</p>\n      <pre><code class=\"language-kuroba\">import Std ~Random;\nimport Std ~Json;\nRandom.seed(99);\nJson.isValid(\"{\\\"ok\\\":true}\"); ~~ TRUE</code></pre>\n      <p><strong>Défi :</strong> Importez <code>Random</code> depuis <code>Std</code> et <code>Json</code> depuis <code>Std</code>, puis écrivez <code>loadOrGenerateLoot(ivar rawJson, ivar seedVal)</code> :</p>\n      <ul>\n        <li>Si <code>rawJson</code> est non nul et constitue un JSON valide (<code>Json.isValid</code>), retournez <code>Json.parse(rawJson)</code>.</li>\n        <li>Sinon, initialisez le générateur avec <code>seedVal</code>, mélangez <code>[\"Ruby\", \"Sapphire\", \"Emerald\", \"Topaz\"]</code> en place, tirez <code>gold = Random.int(50, 150)</code> et retournez <code>Json.stringify({ gold: gold, firstGem: deck[0] })</code>.</li>\n      </ul>",
      "hint": "Testez d'abord !(rawJson is NULL) && Json.isValid(rawJson) ; sinon initialisez la graine, mélangez la liste des 4 gemmes, tirez gold et sérialisez avec stringify.",
      "checks": [
        "Analyse un JSON valide en Table et bascule sur la génération en cas de JSON invalide/NULL"
      ]
    },
    "52": {
      "title": "Grand Final : Le moteur de donjon du Corbeau",
      "summary": "Boss Final (52/52) : Concevez un moteur complet d'inventaire RPG sauvegardable à partir du cahier des charges !",
      "body": "<p><strong>Cahier des charges du Boss Final :</strong> Combinez POO, surcharge d'opérateurs, sécurité scellée, exceptions et bibliothèques standard dans un moteur de sauvegarde fonctionnel :</p>\n      <ol>\n        <li>Déclarez la globale scellée <code>lastVaultDigest = \"NONE\"</code> et importez <code>Path</code> et <code>Json</code> depuis <code>Std</code>.</li>\n        <li><strong>Classe valeur <code>Shard(element, power)</code></strong> :\n          <ul>\n            <li>Champs typés <code>element</code> (<code>String</code>) et <code>power</code> (<code>Int</code>).</li>\n            <li><code>operator +</code> : une fusion de même élément ajoute un <strong>bonus de synergie +10</strong> (<code>Shard(this.element, this.power + other.power + 10)</code>) ; des éléments distincts se combinent en <code>Shard(~\"{this.element}/{other.element}\", this.power + other.power)</code>.</li>\n            <li><code>operator ==</code> comparant les deux champs, et <code>toString()</code> retournant <code>~\"{this.element}:{this.power}\"</code>.</li>\n          </ul>\n        </li>\n        <li><strong>Export du coffre <code>exportVault(rawPath, shards, bonusFn = 0)</code></strong> :\n          <ul>\n            <li>Si <code>shards</code> est vide, levez <code>\"Empty vault\"</code>.</li>\n            <li>Fusionnez tous les éclats de gauche à droite avec <code>+</code>, puis ajoutez <code>bonusFn()</code> (acceptant un nombre ou une fonction sans argument via <code>~Function</code> !) à <code>fused.power</code>.</li>\n            <li>Extrayez le nom de fichier via <code>Path.basename(rawPath)</code>, stockez <code>[String]fused</code> dans <code>lastVaultDigest</code> (re-scellée !), persistez <code>{ core: lastVaultDigest, power: fused.power }</code> avec <code>Json.write</code> et retournez <code>Json.read(fileName)</code>.</li>\n          </ul>\n        </li>\n      </ol>",
      "hint": "Commencez avec fused = shards[0] et parcourez 1..shards.count()-1 en faisant fused = fused + shards[i]. Annotez bonusFn avec ivar~Function bonusFn = 0 pour que bonusFn() fonctionne uniformément, et déverrouillez lastVaultDigest avant d'y écrire.",
      "checks": [
        "operator+ de Shard accorde une synergie +10 pour un même élément et combine les éléments distincts",
        "exportVault lève \"Empty vault\" lorsqu'il reçoit une liste vide",
        "Persiste le JSON, convertit bonusFn et re-scelle lastVaultDigest"
      ]
    },
    "53": {
      "title": "Scellement compté et infini (.unlock(n) / .lock(~))",
      "summary": "Accordez N écritures avec unlock(n), empilez des verrous avec lock(n) ou basculez l'accès infini avec ~.",
      "body": "<p>Passez un compteur entre parenthèses après <code>unlock</code> ou <code>lock</code> pour contrôler le nombre d'écritures ou de couches de verrou :</p><ul><li><code>x.unlock(n);</code> autorise <code>n</code> écritures avant re-scellement automatique.</li><li><code>x.lock(n);</code> empile <code>n</code> verrous (levés par <code>n</code> déverrouillages ou <code>unlock(n)</code>).</li><li><code>x.unlock(~);</code> accorde des écritures infinies jusqu'à <code>x.lock;</code> ; <code>x.lock(~);</code> résiste aux déverrouillages finis jusqu'à <code>x.unlock(~);</code>.</li></ul><p><strong>Défi :</strong></p><ul><li>Déclarez <code>isealed score = 0;</code> et utilisez <code>score.unlock(2);</code> pour passer à <code>10</code> puis <code>25</code> (doit finir verrouillée).</li><li>Déclarez <code>isealed vault = 1;</code>, appliquez <code>vault.unlock(~);</code>, modifiez-la à <code>2</code> puis <code>9</code>, puis re-verrouillez avec <code>vault.lock;</code>.</li></ul>",
      "hint": "Utilisez score.unlock(2); puis deux affectations. Pour vault, vault.unlock(~); permet autant d'écritures que voulu jusqu'à vault.lock;.",
      "checks": [
        "Utilise unlock(2) compté et unlock(~) infini",
        "score termine à 25 et verrouillée",
        "vault termine à 9 et verrouillée"
      ]
    },
    "54": {
      "title": "Type Range et variables bornées",
      "summary": "Créez des intervalles inclusifs (0..100, 0..~), testez l'appartenance avec in et contraignez des variables numériques.",
      "body": "<p><code>Range</code> est un type de première classe représentant des intervalles inclusifs, avec <code>~</code> pour les bornes ouvertes (<code>.min</code> et <code>.max</code> renvoient <code>NULL</code> si ouvertes) :</p><pre><code class=\"language-kuroba\">ivar~Range zone = 0..100;\nivar~Range openHi = 10..~;\npasteLn(42 in zone);     ~~ TRUE\npasteLn(openHi.max);     ~~ NULL\n\nivar~Int[zone] hp = 80;  ~~ Lève RangeError hors de 0..100</code></pre><p><strong>Défi :</strong></p><ul><li>Déclarez <code>ivar~Range safe = 1..50;</code> et <code>ivar~Range high = 51..~;</code>.</li><li>Déclarez <code>ivar~Bool inSafe = 25 in safe;</code> et <code>ivar~Bool inHigh = 80 in high;</code>.</li><li>Déclarez une variable bornée <code>ivar~Int[safe] level = 10;</code> et mettez-la à <code>40</code>.</li></ul>",
      "hint": "Utilisez ivar~Int[safe] level = 10; puis level = 40;.",
      "checks": [
        "Utilise des littéraux Range (..), in et la contrainte [safe]",
        "Vérifications d'appartenance et borne ouverte .max == NULL",
        "level vaut 40 et respecte les bornes de safe"
      ]
    },
    "55": {
      "title": "Comparaisons chaînées et ternaire (? :)",
      "summary": "Chaînez les comparaisons façon Python (1 <= x < 10) et choisissez une valeur en ligne avec cond ? a : b.",
      "body": "<p>Kuroba prend en charge les comparaisons chaînées (les opérandes intermédiaires ne sont évalués qu'une fois) et l'opérateur ternaire associatif à droite :</p><pre><code class=\"language-kuroba\">ivar temp = 22;\nivar ok = 18 <= temp <= 25;                    ~~ TRUE\nivar label = temp >= 30 ? \"Hot\" : temp >= 18 ? \"Mild\" : \"Cold\";</code></pre><p><strong>Défi :</strong> Avec <code>ivar score = 85;</code> :</p><ul><li>Calculez <code>ivar~Bool passing = 60 <= score <= 100;</code> avec une comparaison chaînée.</li><li>Calculez <code>ivar~String rank</code> avec des ternaires chaînés : <code>\"S\"</code> si <code>score >= 90</code>, <code>\"A\"</code> si <code>score >= 80</code>, sinon <code>\"B\"</code>.</li></ul>",
      "hint": "Écrivez 60 <= score <= 100 pour passing, et score >= 90 ? \"S\" : score >= 80 ? \"A\" : \"B\" pour rank.",
      "checks": [
        "Utilise une comparaison chaînée et le ternaire ? :",
        "passing vaut TRUE et rank vaut \"A\""
      ]
    },
    "56": {
      "title": "Null-Coalescing (??, ??=) et chaînage optionnel (?.)",
      "summary": "Fournissez des valeurs de secours sur NULL sans écraser 0 ou FALSE, et parcourez les objets nullables avec ?.",
      "body": "<p>Trois opérateurs rendent la gestion de <code>NULL</code> concise et sûre :</p><ul><li><code>a ?? b</code> renvoie <code>a</code> sauf s'il vaut strictement <code>NULL</code> (préserve <code>0</code>, <code>\"\"</code> et <code>FALSE</code>).</li><li><code>x ??= b</code> assigne <code>b</code> uniquement si <code>x</code> vaut <code>NULL</code>.</li><li><code>obj?.prop</code>, <code>list?.[0]</code> et <code>fn?.()</code> court-circuitent vers <code>NULL</code> si la cible vaut <code>NULL</code>.</li></ul><p><strong>Défi :</strong></p><ul><li>Déclarez <code>ivar player = NULL;</code> et <code>ivar dmg = player?.weapon?.damage ?? 5;</code>.</li><li>Déclarez <code>ivar zero = 0 ?? 99;</code> (doit rester <code>0</code>).</li><li>Déclarez <code>ivar tag = NULL;</code>, appliquez <code>tag ??= \"guest\";</code> puis <code>tag ??= \"other\";</code> (doit rester <code>\"guest\"</code>).</li></ul>",
      "hint": "player?.weapon?.damage vaut NULL donc ?? 5 donne 5. tag ??= \"other\" est ignoré car tag n'est plus NULL.",
      "checks": [
        "Utilise ?., ?? et ??=",
        "dmg vaut 5, zero reste 0 et tag vaut \"guest\""
      ]
    },
    "57": {
      "title": "Clauses else sur boucles et boucles infinies (0..~)",
      "summary": "Exécutez un bloc de secours si une boucle se termine sans break, et parcourez un intervalle ouvert jusqu'au break.",
      "body": "<p>Toute boucle <code>for</code>, <code>for ... in</code> ou <code>while</code> accepte un bloc <code>else</code> exécuté <strong>uniquement si aucun <code>break;</code> n'a eu lieu</strong>. Vous pouvez aussi itérer sur <code>0..~</code> comme compteur infini jusqu'à <code>break;</code> :</p><pre><code class=\"language-kuroba\">for (ivar n in 0..~) then\n    if (n == 4) then break; end\nend</code></pre><p><strong>Défi :</strong></p><ul><li>Parcourez <code>for (ivar i in 1..5)</code> en cherchant <code>99</code> : dans son bloc <code>else</code>, mettez <code>status = \"missing\";</code>.</li><li>Parcourez <code>for (ivar n in 1..~)</code> en additionnant <code>sum += n</code> et sortez dès que <code>n == 4</code> (<code>sum</code> doit valoir <code>10</code>).</li></ul>",
      "hint": "Dans la seconde boucle, ajoutez n à sum AVANT de tester if (n == 4) then break; end.",
      "checks": [
        "Utilise for ... else et une plage ouverte ..~",
        "status vaut \"missing\" et sum vaut 10"
      ]
    },
    "58": {
      "title": "Déstructuration de List, Table et instances",
      "summary": "Déballez éléments et propriétés avec [...], {...}, le joker ~, le renommage as, les défauts et ..rest.",
      "body": "<p>La déstructuration déballe listes, tables et instances en une seule ligne (avec <code>ivar</code>, <code>iconst</code> ou <code>isealed</code>) :</p><pre><code class=\"language-kuroba\">ivar [~, second, ..tail] = [10, 20, 30, 40];\nivar { name as heroName, hp = 100, pos as [x, y] } = player;</code></pre><p><strong>Défi :</strong></p><ul><li>Depuis <code>ivar nums = [10, 20, 30, 40];</code>, déstructurez <code>[~, second, ..rest]</code>.</li><li>Depuis <code>ivar user = {\"name\": \"Kuro\", \"pos\": [3, 7]};</code>, déstructurez <code>{ name as alias, role = \"player\", pos as [px, py] }</code>.</li></ul>",
      "hint": "Utilisez ivar [~, second, ..rest] = nums; et ivar { name as alias, role = \"player\", pos as [px, py] } = user;.",
      "checks": [
        "Utilise ~, ..rest et as dans la déstructuration",
        "La déstructuration de liste donne second=20 et rest.count()==2",
        "La déstructuration imbriquée donne alias, role, px et py"
      ]
    },
    "59": {
      "title": "Fonctions à retours multiples (return a, b;)",
      "summary": "Retournez plusieurs valeurs séparées par des virgules et déballez-les directement dans vos variables.",
      "body": "<p>Les fonctions (y compris <code>async function</code>) peuvent retourner plusieurs valeurs avec <code>return a, b;</code> :</p><ul><li><code>ivar x, y = getPos();</code> déballe chaque valeur dans l'ordre.</li><li><code>ivar first = getPos();</code> capture uniquement la première valeur.</li><li>Déclarer plus de variables que de valeurs retournées copie la dernière valeur (avec un avertissement runtime).</li></ul><p><strong>Défi :</strong></p><ul><li>Écrivez <code>function divmod(ivar a, ivar b)</code> retournant <code>a / b, a % b;</code>.</li><li>Déballez <code>ivar q, r = divmod(17, 5);</code> et capturez <code>ivar onlyQ = divmod(17, 5);</code>.</li></ul>",
      "hint": "Utilisez return a / b, a % b; dans divmod, puis ivar q, r = divmod(17, 5);.",
      "checks": [
        "Utilise un return multi-valeurs avec virgule",
        "q == 3, r == 2 et onlyQ == 3"
      ]
    },
    "60": {
      "title": "Gardes sur une ligne & filtrage for (iconst ...)",
      "summary": "Écris des gardes concises sans then/end, des variables de boucle en lecture seule et des compréhensions filtrées avec skip.",
      "body": "<p>Les gardes d'une seule instruction peuvent s'écrire sur <strong>une ligne</strong> sans <code>then</code> ni <code>end</code>. Les conditions complexes exigent des parenthèses, pas les simples flags :</p><pre><code class=\"language-kuroba\">if (score &lt; 0) return 0;\nif !active skip;</code></pre><p>Dans les boucles <code>for ... in</code> et les expressions <code>for</code>, déclare des variables en lecture seule avec <code>iconst</code> et filtre avec <code>skip</code> :</p><pre><code class=\"language-kuroba\">ivar evens = for (iconst n in 1..10) then\n    if (n % 2 == 0) then n else skip; end\nend;</code></pre><p><strong>Défi :</strong> Écris <code>filterPositiveDoubles(ivar nums)</code> qui :</p><ul><li>Utilise une garde mono-ligne <code>if (nums == NULL) return [];</code>.</li><li>Utilise <code>for (iconst n in nums)</code> avec <code>skip</code> pour garder uniquement les nombres <code>&gt; 0</code> et les doubler (<code>n * 2</code>).</li></ul>",
      "hint": "Commence par if (nums == NULL) return []; puis return for (iconst n in nums) then if (n > 0) then n * 2 else skip; end end;",
      "checks": [
        "Utilise une garde if sur une ligne sans then/end",
        "Utilise for (iconst ...) avec filtrage skip",
        "Gère NULL et filtre/double les valeurs positives"
      ]
    },
    "61": {
      "title": "Méthodes List & Table modernes + Shorthand",
      "summary": "Trie, splice et slice les listes, manipule les clés de Table et utilise le shorthand { cle }.",
      "body": "<p>Les listes supportent <code>.sort()</code>, <code>.reverse()</code>, <code>.splice(start, deleteCount?, ...items)</code>, <code>.shift()</code>, <code>.removeAt(i)</code>, <code>.slice(a, b)</code> et <code>.indexOf(val)</code>.</p><p>Les Tables supportent <code>.keys()</code>, <code>.values()</code>, <code>.delete(key)</code>, <code>.clear()</code> et le <strong>shorthand</strong> (<code>{ name, score }</code>) :</p><pre><code class=\"language-kuroba\">ivar name = \"Rex\";\nivar rank = 1;\nivar card = { name, rank, active: TRUE, };\ncard.delete(\"active\");</code></pre><p><strong>Défi :</strong> Écris <code>normalizeScores(ivar scores, ivar owner)</code> qui trie <code>scores</code>, retire le plus petit avec <code>.shift()</code>, insère <code>100</code> à l'index <code>0</code> avec <code>.splice(0, 0, 100)</code>, construit <code>report = { owner, scores, temp: TRUE }</code>, supprime <code>\"temp\"</code> via <code>report.delete(\"temp\")</code> et retourne <code>report</code>.</p>",
      "hint": "Appelle scores.sort(); scores.shift(); scores.splice(0, 0, 100); puis ivar report = { owner, scores, temp: TRUE }; report.delete(\"temp\"); return report;",
      "checks": [
        "Utilise .sort(), .shift(), .splice() et .delete()",
        "Retourne la Table report normalisée avec 2 clés"
      ]
    },
    "62": {
      "title": "Expressions de paramètres par défaut",
      "summary": "Évalue n'importe quelle expression par défaut : négatifs, floats, collections neuves et références aux paramètres précédents.",
      "body": "<p>Les paramètres par défaut acceptent <strong>n'importe quelle expression</strong> (négatifs, floats, <code>[]</code>/<code>{}</code> neufs à chaque appel, ou référence à un paramètre précédent). Passer <code>NULL</code> explicitement conserve <code>NULL</code> :</p><pre><code class=\"language-kuroba\">function spawn(ivar hp = 100, ivar shield = hp * 0.5, ivar bag = []) then\n    bag.push(\"Potion\");\n    return { hp, shield, bag };\nend</code></pre><p><strong>Défi :</strong> Écris <code>createHero(ivar power = 10, ivar crit = power * 1.5, ivar loot = [])</code> qui ajoute <code>\"Coin\"</code> dans <code>loot</code> et retourne <code>{ power, crit, loot }</code>.</p>",
      "hint": "Déclare les expressions par défaut dans la signature, fais loot.push(\"Coin\"); et return { power, crit, loot };.",
      "checks": [
        "Utilise des expressions par défaut avec power et un [] neuf",
        "Évalue les défauts à neuf à chaque appel sans mutation partagée"
      ]
    },
    "63": {
      "title": "Dossiers, durées & helpers texte",
      "summary": "Gère les dossiers avec Std.IO.Dir, convertis des durées avec Std.Time.convert et formate avec Std.String.",
      "body": "<p><code>Std.IO</code> est découpé en <code>Std.IO.File</code> (<code>copy</code>, <code>paste</code>, <code>stat</code>, <code>rename</code>, <code>kill</code>) et <code>Std.IO.Dir</code> (<code>create</code>, <code>list</code>, <code>exists</code>).</p><p><code>Std.Time</code> convertit les durées (<code>\"1h30m\"</code>, <code>\"5m\"</code>) via <code>Time.toSeconds</code> / <code>Time.toMs</code>, et <code>Std.String</code> offre <code>padStart</code>, <code>padEnd</code> et <code>isBlank</code>.</p><p><strong>Défi :</strong> Importe <code>File</code> &amp; <code>Dir</code> de <code>Std.IO</code>, plus <code>Time</code> &amp; <code>String</code> de <code>Std</code>. Écris <code>formatSession(ivar id, ivar ttl)</code> qui retourne <code>\"INVALID\"</code> si <code>String.isBlank(ttl)</code>, sinon pad <code>[String]id</code> sur 4 zéros avec <code>String.padStart</code>, convertit <code>ttl</code> via <code>Time.toSeconds(ttl)</code> et retourne <code>~\"{padded}:{[Int]secs}s\"</code>.</p>",
      "hint": "Teste if (String.isBlank(ttl)) return \"INVALID\"; puis String.padStart([String]id, 4, \"0\") et Time.toSeconds(ttl).",
      "checks": [
        "Utilise String.isBlank, String.padStart et Time.toSeconds",
        "Formate les sessions et rejette les TTL vides"
      ]
    },
    "64": {
      "title": "Persistance .kdat native (Std.Data.Kdat)",
      "summary": "Sauvegarde et relis des données structurées en binaire CRC32 .kdat avec métadonnées instantanées en ligne 1.",
      "body": "<p><code>Std.Data.Kdat</code> est le format natif sans dépendance de Kuroba, supportant le <strong>binaire CRC32</strong> (<code>Kdat.write</code>) et le texte lisible (<code>Kdat.writeTxt</code>) sous une seule extension <code>.kdat</code>.</p><p>Tu peux lire les métadonnées de la ligne 1 instantanément via <code>Kdat.meta(path)</code> sans parser le corps :</p><pre><code class=\"language-kuroba\">import Std.Data ~Kdat;\nKdat.write(\"save.kdat\", { level: 12, gold: 450 }, \"v1:hero\");\nivar header = Kdat.meta(\"save.kdat\"); ~~ \"v1:hero\"\nivar data   = Kdat.read(\"save.kdat\");</code></pre><p><strong>Défi :</strong> Importe <code>Kdat</code> de <code>Std.Data</code> et écris <code>saveAndInspect(ivar path, ivar payload, ivar tag)</code> qui écrit <code>payload</code> avec la métadonnée <code>tag</code> via <code>Kdat.write</code> puis retourne <code>{ meta: Kdat.meta(path), data: Kdat.read(path) }</code>.</p>",
      "hint": "Appelle Kdat.write(path, payload, tag); puis return { meta: Kdat.meta(path), data: Kdat.read(path) };.",
      "checks": [
        "Utilise Kdat.write, Kdat.meta et Kdat.read",
        "Effectue un aller-retour .kdat binaire CRC32 et lit les métadonnées"
      ]
    }
  }
});
