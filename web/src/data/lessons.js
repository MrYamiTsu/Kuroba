/* ============================================================================
   Kuroba Interactive Learning Manual — Part 1 (Chapters 1–4, Lessons 1–26)
   Clean Comment-Only Starters + Problem-Solving Challenges
   ============================================================================ */

export const CHAPTERS = [
  { id: 1, title: 'Variables, Constants & Sealing', shortTitle: '01 • Variables & Sealing' },
  { id: 2, title: 'Type System & Runtime Contracts', shortTitle: '02 • Types & Contracts' },
  { id: 3, title: 'Operators & Control Flow', shortTitle: '03 • Control Flow' },
  { id: 4, title: 'Collections & Nested Mutations', shortTitle: '04 • Collections' },
  { id: 5, title: 'Exceptions & Fault Tolerance', shortTitle: '05 • Exceptions' },
  { id: 6, title: 'Functions, Closures & Hooks', shortTitle: '06 • Functions & Hooks' },
  { id: 7, title: 'Object-Oriented Programming', shortTitle: '07 • Classes & OOP' },
  { id: 8, title: 'Modules & Standard Libraries', shortTitle: '08 • Modules & Std' }
];

const PART1 = [
  {
    id: 1,
    chapter: 1,
    isBoss: false,
    title: 'Console Output & Feather Comments',
    summary: 'Control line breaks between paste and pasteLn, and document code with ~~ comments.',
    body: `
      <p>Every statement in Kuroba ends with <code>;</code>. Two built-in statements write to standard output:</p>
      <ul>
        <li><code>paste(val)</code> outputs without adding a line break, so the next print continues on the same line.</li>
        <li><code>pasteLn(val)</code> outputs and finishes the line with a newline.</li>
      </ul>
      <p>Single-line comments start with <code>~~</code>, and multi-line block comments use <code>~~{{ ... }}</code>:</p>
      <pre><code class="language-kuroba">~~ Build one line from two calls:
paste("Mode: ");
pasteLn("Turbo"); ~~ Outputs "Mode: Turbo"</code></pre>
      <p><strong>Challenge:</strong> Write a script that outputs <strong>two exact lines</strong>:</p>
      <pre><code>Booting: OK
Core Online</code></pre>
      <p><em>Constraint:</em> Assemble the first line using both <code>paste(...)</code> and <code>pasteLn(...)</code>.</p>
    `,
    starter: `~~ Line 1: assemble "Booting: OK" using paste and pasteLn\n\n~~ Line 2: output "Core Online"\n`,
    hint: 'Print "Booting: " without a newline, then finish that line with "OK", then print "Core Online" on its own line.',
    solution: `~~ Line 1: assemble "Booting: OK" using paste and pasteLn
paste("Booting: ");
pasteLn("OK");

~~ Line 2: output "Core Online"
pasteLn("Core Online");
`,
    checks: [
      { label: 'Combines paste(...) and pasteLn(...) in your script', type: 'code', pattern: /\bpaste\s*\([\s\S]*\bpasteLn\s*\(|\bpasteLn\s*\([\s\S]*\bpaste\s*\(/ },
      { label: 'Console output matches the two-line boot banner', type: 'stdout', exact: 'Booting: OK\nCore Online' }
    ]
  },

  {
    id: 2,
    chapter: 1,
    isBoss: false,
    title: 'Feather String Interpolation',
    summary: 'Format computed expressions directly inside strings without manual concatenation.',
    body: `
      <p>Prefixing a string literal with <code>~</code> turns it into an interpolated template where any expression inside <code>{...}</code> is evaluated inline:</p>
      <pre><code class="language-kuroba">ivar item = "Potion";
ivar qty = 3;
ivar unitCost = 25;
pasteLn(~"{qty}x {item} = {qty * unitCost}g");
~~ 3x Potion = 75g</code></pre>
      <p><strong>Challenge:</strong> Declare <code>pilot = "Raven"</code>, <code>sector = 9</code>, <code>baseFuel = 90</code>, and <code>reserveFuel = 45</code>. Using string interpolation, build a variable named <code>beacon</code> displaying the pilot, sector, and combined fuel percentage:</p>
      <pre><code>[Sector 9] Raven - Fuel: 135%</code></pre>
      <p>Print <code>beacon</code> to the console.</p>
    `,
    starter: `~~ Mission data (pilot, sector, baseFuel, reserveFuel)\n\n~~ Format beacon with string interpolation and print it\n`,
    hint: 'You can evaluate arithmetic directly inside {...} inside a ~"..." string literal.',
    solution: `ivar pilot = "Raven";
ivar sector = 9;
ivar baseFuel = 90;
ivar reserveFuel = 45;

ivar beacon = ~"[Sector {sector}] {pilot} - Fuel: {baseFuel + reserveFuel}%";
pasteLn(beacon);
`,
    checks: [
      { label: 'Uses feather string interpolation', type: 'code', pattern: /~"/ },
      { label: 'Computes the fuel sum dynamically inside beacon', type: 'krb', expr: 'beacon == "[Sector 9] Raven - Fuel: 135%"' },
      { label: 'Outputs the formatted beacon line', type: 'stdout', exact: '[Sector 9] Raven - Fuel: 135%' }
    ]
  },

  {
    id: 3,
    chapter: 1,
    isBoss: false,
    title: 'Mutability vs. Immutability',
    summary: 'Choose the right binding keyword for values that evolve versus invariants that must never change.',
    body: `
      <p>Kuroba separates mutable state from fixed invariants:</p>
      <pre><code class="language-kuroba">ivar hp = 100;       ~~ Mutable: can be reassigned
iconst MAX_HP = 100; ~~ Constant: locked forever</code></pre>
      <p>Attempting to modify an <code>iconst</code> binding triggers an immediate runtime <code>[TypeError]</code>.</p>
      <p><strong>Challenge:</strong> Write a small physics snippet satisfying these rules:</p>
      <ul>
        <li><code>GRAVITY</code> must be an immutable constant equal to <code>10</code>.</li>
        <li><code>velocity</code> must be a mutable variable starting at <code>25</code>, then increased by <strong>twice</strong> <code>GRAVITY</code> (reaching <code>45</code>).</li>
      </ul>
    `,
    starter: `~~ Immutable constant\n\n~~ Mutable velocity & physics update\n`,
    hint: 'Declare GRAVITY with iconst and velocity with ivar, then update velocity by adding GRAVITY * 2.',
    solution: `iconst GRAVITY = 10;
ivar velocity = 25;

velocity = velocity + GRAVITY * 2;
pasteLn(velocity);
`,
    checks: [
      { label: 'GRAVITY is locked as a constant with value 10', type: 'krb', expr: '(GRAVITY is lock) && GRAVITY == 10' },
      { label: 'velocity is mutable and reaches 45', type: 'krb', expr: '(velocity is unlock) && velocity == 45' }
    ]
  },

  {
    id: 4,
    chapter: 1,
    isBoss: false,
    title: 'Parallel & Broadcast Declarations',
    summary: 'Condense verbose variable setups into multi-target declarations and value broadcasts.',
    body: `
      <p>Multiple identifiers on a single declaration can either receive matching comma-separated values, or share a single broadcast expression:</p>
      <pre><code class="language-kuroba">ivar min, max = 1, 99;       ~~ Distinct values
ivar north, south, east = 0; ~~ Broadcasts 0 to all three</code></pre>
      <p><strong>Challenge:</strong> Using <strong>at most 2 declaration statements total</strong> (one <code>ivar</code> and one <code>iconst</code>), declare:</p>
      <ul>
        <li>Mutable <code>cols</code> (<code>80</code>) and <code>rows</code> (<code>24</code>).</li>
        <li>Immutable constants <code>BORDER_TOP</code>, <code>BORDER_BOTTOM</code>, and <code>BORDER_SIDE</code> all equal to <code>1</code>.</li>
      </ul>
    `,
    starter: `~~ Mutable dimensions (single declaration)\n\n~~ Immutable border constants (single broadcast declaration)\n`,
    hint: 'Group the two mutable dimensions into one ivar statement, and broadcast 1 across the three iconst border constants in a second statement.',
    solution: `ivar cols, rows = 80, 24;
iconst BORDER_TOP, BORDER_BOTTOM, BORDER_SIDE = 1;
`,
    checks: [
      { label: 'Uses at most one ivar keyword and one iconst keyword', type: 'code', negate: true, pattern: /\bivar\b[\s\S]*\bivar\b|\biconst\b[\s\S]*\biconst\b/, failMsg: 'Use a single ivar line and a single iconst line.' },
      { label: 'cols == 80 and rows == 24 remain mutable', type: 'krb', expr: 'cols == 80 && rows == 24 && (cols is unlock) && (rows is unlock)' },
      { label: 'All three border constants equal 1 and are locked', type: 'krb', expr: 'BORDER_TOP == 1 && BORDER_BOTTOM == 1 && BORDER_SIDE == 1 && (BORDER_TOP is lock) && (BORDER_SIDE is lock)' }
    ]
  },

  {
    id: 5,
    chapter: 1,
    isBoss: false,
    title: 'Sealed State & One-Shot Unlocking',
    summary: 'Mutate guarded state safely through explicit unlock windows and manual re-locking.',
    body: `
      <p>An <code>isealed</code> variable rejects writes until you authorize a single mutation with <code>.unlock</code>. As soon as one assignment happens, it <strong>automatically re-seals</strong>:</p>
      <pre><code class="language-kuroba">isealed stage = 1;
stage.unlock;
stage = 2;    ~~ Succeeds, and 'stage' is immediately sealed again!

stage.unlock;
stage.lock;   ~~ Cancels an unlock manually without writing</code></pre>
      <p><strong>Challenge:</strong> Implement a key rotation sequence:</p>
      <ul>
        <li>Declare sealed <code>accessCode = 100</code> and sealed <code>backupCode = 777</code>.</li>
        <li>Rotate <code>accessCode</code> twice: first to <code>200</code>, then to <code>950</code>, ensuring it ends sealed.</li>
        <li>Unlock <code>backupCode</code>, then cancel the unlock manually without modifying its value so it stays <code>777</code> and locked.</li>
      </ul>
    `,
    starter: `~~ Sealed declarations (accessCode, backupCode)\n\n~~ Two-step rotation of accessCode\n\n~~ Unlock then manually re-lock backupCode\n`,
    hint: 'Remember that auto-reseal triggers after the first assignment to accessCode, so a second write needs its own accessCode.unlock;. Use backupCode.lock; to cancel an unused unlock.',
    solution: `isealed accessCode = 100;
isealed backupCode = 777;

accessCode.unlock;
accessCode = 200;
accessCode.unlock;
accessCode = 950;

backupCode.unlock;
backupCode.lock;
`,
    checks: [
      { label: 'Uses .unlock and manual .lock', type: 'code', pattern: /\.unlock\b[\s\S]*\.lock\b/ },
      { label: 'accessCode reaches 950 and ends sealed', type: 'krb', expr: 'accessCode == 950 && (accessCode is lock)' },
      { label: 'backupCode is still 777 and ends sealed', type: 'krb', expr: 'backupCode == 777 && (backupCode is lock)' }
    ]
  },

  {
    id: 53,
    chapter: 1,
    isBoss: false,
    title: 'Counted & Infinite Sealing (.unlock(n) / .lock(~))',
    summary: 'Grant N writes with .unlock(n), stack lock layers with .lock(n), or toggle infinite access with ~.',
    body: `
      <p>Pass a count in parentheses after <code>.unlock</code> or <code>.lock</code> to control exactly how many writes or lock layers apply:</p>
      <ul>
        <li><code>x.unlock(n);</code> grants <code>n</code> writes before auto-relocking.</li>
        <li><code>x.lock(n);</code> stacks <code>n</code> lock layers (lifted by <code>n</code> unlocks or <code>x.unlock(n);</code>).</li>
        <li><code>x.unlock(~);</code> grants infinite writes until a manual <code>x.lock;</code>; <code>x.lock(~);</code> resists finite unlocks until <code>x.unlock(~);</code>.</li>
      </ul>
      <p><strong>Challenge:</strong></p>
      <ul>
        <li>Declare <code>isealed score = 0;</code> and use <code>score.unlock(2);</code> to set it to <code>10</code>, then <code>25</code> (it must end locked).</li>
        <li>Declare <code>isealed vault = 1;</code>, apply <code>vault.unlock(~);</code>, update it twice to <code>2</code> then <code>9</code>, then re-lock it with <code>vault.lock;</code>.</li>
      </ul>
    `,
    starter: `~~ Counted score.unlock(2)\n\n~~ Infinite vault.unlock(~) then manual vault.lock\n`,
    hint: 'Use score.unlock(2); then two assignments. For vault, vault.unlock(~); allows any number of writes until vault.lock;.',
    solution: `isealed score = 0;
score.unlock(2);
score = 10;
score = 25;

isealed vault = 1;
vault.unlock(~);
vault = 2;
vault = 9;
vault.lock;
`,
    checks: [
      { label: 'Uses counted .unlock(2) and infinite .unlock(~)', type: 'code', pattern: /\.unlock\s*\(\s*2\s*\)[\s\S]*\.unlock\s*\(\s*~\s*\)/ },
      { label: 'score ends at 25 and is locked', type: 'krb', expr: 'score == 25 && (score is lock)' },
      { label: 'vault ends at 9 and is locked', type: 'krb', expr: 'vault == 9 && (vault is lock)' }
    ]
  },

  {
    id: 6,
    chapter: 1,
    isBoss: false,
    title: 'Atomic Swaps & Scope Hygiene',
    summary: 'Rotate three variables using in-place swaps and purge sensitive temporary credentials from memory.',
    body: `
      <p>The native swap operator <code>&lt;-&gt;</code> exchanges two targets atomically without allocating a temporary variable, while <code>kill</code> removes a mutable variable from scope completely:</p>
      <pre><code class="language-kuroba">ivar x = 1;
ivar y = 2;
x &lt;-&gt; y;

ivar otp = "9912";
kill otp; ~~ Referencing 'otp' afterwards raises ReferenceError</code></pre>
      <p><strong>Challenge:</strong> Start by declaring <code>gold = "BronzeRunner"</code>, <code>silver = "GoldRunner"</code>, <code>bronze = "SilverRunner"</code>, and <code>leakedSession = "SESSION_SECRET_99"</code>. Then, using <strong>only <code>&lt;-&gt;</code> swaps</strong> (no <code>=</code> reassignments after declaration!), put each runner into their matching variable and destroy <code>leakedSession</code> from scope.</p>
    `,
    starter: `~~ Initial podium declarations & leakedSession\n\n~~ Rotate podium using only <-> swaps\n\n~~ Purge leakedSession from scope\n`,
    hint: 'Two swaps are enough to rotate a 3-cycle! Try swapping gold with silver first, then look at what silver and bronze hold.',
    solution: `ivar gold = "BronzeRunner";
ivar silver = "GoldRunner";
ivar bronze = "SilverRunner";
ivar leakedSession = "SESSION_SECRET_99";

gold <-> silver;
silver <-> bronze;
kill leakedSession;
`,
    checks: [
      { label: 'Uses <-> swaps to rotate the podium', type: 'code', pattern: /<->[\s\S]*<->/ },
      { label: 'No = reassignments after the initial ivar declarations', type: 'code', negate: true, pattern: /(?:^|;|\n)\s*(?:gold|silver|bronze)\s*=/m, failMsg: 'Use <-> swaps instead of = reassignments.' },
      { label: 'gold, silver, and bronze hold their matching runners', type: 'krb', expr: 'gold == "GoldRunner" && silver == "SilverRunner" && bronze == "BronzeRunner"' },
      { label: 'leakedSession has been purged from memory', type: 'krb', script: 'ivar alive = TRUE;\ntry ivar v = leakedSession; catch (ivar e) then alive = FALSE; end\nif (!alive) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 7,
    chapter: 1,
    isBoss: true,
    title: 'Airlock Handshake Protocol',
    summary: 'Boss Challenge: Orchestrate constants, sealed airlock state, credential destruction, and telemetry formatting.',
    body: `
      <p><strong>Boss Scenario:</strong> Write the docking sequence for orbital station <code>STATION_ID</code> (an immutable constant equal to <code>"ORB-4"</code>):</p>
      <ul>
        <li>Declare two inverted clamps: <code>innerClamp = "DEPRESSURIZED"</code> and <code>outerClamp = "PRESSURIZED"</code>, then swap their states in place.</li>
        <li>Declare sealed <code>airlockLog = "IDLE"</code>.</li>
        <li>Compute a temporary mutable variable <code>handshakeKey = 320 + 84</code>, use it to update <code>airlockLog</code> to <code>"ORB-4|PRESSURIZED|404"</code> via interpolation, and <strong>destroy</strong> <code>handshakeKey</code> from memory afterward.</li>
        <li>Print <code>airlockLog</code> to the console.</li>
      </ul>
    `,
    starter: `~~ Station constant & initial airlock variables\n\n~~ Swap clamps & compute temporary handshakeKey\n\n~~ Update sealed airlockLog, purge key, and print log\n`,
    hint: 'Declare STATION_ID as iconst, swap the clamps with <->, unlock airlockLog before writing the interpolated string, kill handshakeKey, and pasteLn(airlockLog).',
    solution: `iconst STATION_ID = "ORB-4";
ivar innerClamp = "DEPRESSURIZED";
ivar outerClamp = "PRESSURIZED";
isealed airlockLog = "IDLE";

innerClamp <-> outerClamp;
ivar handshakeKey = 320 + 84;
airlockLog.unlock;
airlockLog = ~"{STATION_ID}|{innerClamp}|{handshakeKey}";
kill handshakeKey;
pasteLn(airlockLog);
`,
    checks: [
      { label: 'STATION_ID is an immutable constant equal to "ORB-4"', type: 'krb', expr: '(STATION_ID is lock) && STATION_ID == "ORB-4"' },
      { label: 'Clamps were swapped in place', type: 'krb', expr: 'innerClamp == "PRESSURIZED" && outerClamp == "DEPRESSURIZED"' },
      { label: 'airlockLog is re-sealed with the formatted handshake string', type: 'krb', expr: 'airlockLog == "ORB-4|PRESSURIZED|404" && (airlockLog is lock)' },
      { label: 'Temporary handshakeKey was destroyed', type: 'krb', script: 'ivar gone = FALSE;\ntry ivar x = handshakeKey; catch (ivar e) then gone = TRUE; end\nif (gone) then pasteLn("__KRB_OK__"); end' },
      { label: 'Console prints "ORB-4|PRESSURIZED|404"', type: 'stdout', exact: 'ORB-4|PRESSURIZED|404' }
    ]
  },

  {
    id: 8,
    chapter: 2,
    isBoss: false,
    title: 'Contract Typing & Automatic Coercion',
    summary: 'Turn messy string/number inputs into strongly-typed variables that enforce their type across reassignments.',
    body: `
      <p>Attaching <code>~Type</code> (<code>Int</code>, <code>Float</code>, <code>String</code>, <code>Bool</code>) to a variable converts incoming values automatically and keeps that contract active on every future assignment:</p>
      <pre><code class="language-kuroba">ivar~Int retries = "3";    ~~ Stored as Int 3
retries = 4.9;             ~~ Truncated to Int 4
ivar~Bool online = "TRUE"; ~~ Stored as Bool TRUE</code></pre>
      <p><strong>Challenge:</strong> Start with raw config values <code>rawPlayers = "12"</code>, <code>rawTick = "62.5"</code>, and <code>rawRanked = 1</code>. Declare typed contract variables <code>maxPlayers</code> (<code>Int</code>), <code>tickRate</code> (<code>Float</code>), and <code>rankedMode</code> (<code>Bool</code>) initialized from those raw inputs, then increase <code>maxPlayers</code> by <code>4</code>.</p>
    `,
    starter: `~~ Raw config inputs\n\n~~ Coerced contract variables & update\n`,
    hint: 'Attach ~Int, ~Float, and ~Bool when declaring maxPlayers, tickRate, and rankedMode from the raw variables.',
    solution: `ivar rawPlayers = "12";
ivar rawTick = "62.5";
ivar rawRanked = 1;

ivar~Int maxPlayers = rawPlayers;
ivar~Float tickRate = rawTick;
ivar~Bool rankedMode = rawRanked;
maxPlayers += 4;
`,
    checks: [
      { label: 'maxPlayers enforces an Int contract on future reassignments', type: 'krb', script: 'maxPlayers = "20";\nif ((maxPlayers is Int) && maxPlayers == 20) then maxPlayers = 16; pasteLn("__KRB_OK__"); end', failMsg: 'maxPlayers must enforce ~Int.' },
      { label: 'maxPlayers equals 16', type: 'krb', expr: '(maxPlayers is Int) && maxPlayers == 16' },
      { label: 'tickRate is Float 62.5 and rankedMode is Bool TRUE', type: 'krb', expr: '(tickRate is Float) && tickRate == 62.5 && (rankedMode is Bool) && rankedMode == TRUE' }
    ]
  },

  {
    id: 9,
    chapter: 2,
    isBoss: false,
    title: 'Strict Non-Nullable Contracts',
    summary: 'Harden critical variables so NULL is rejected at runtime instead of propagating silently.',
    body: `
      <p>A normal typed variable like <code>ivar~String host</code> still permits <code>NULL</code>. Wrapping the type in parentheses <code>~(Type)</code> enforces a <strong>strict non-nullable contract</strong>:</p>
      <pre><code class="language-kuroba">ivar~String optionalTag = NULL;  ~~ OK (nullable)
ivar~(String) primaryHost = "db.local";
~~ primaryHost = NULL;           ~~ [TypeError]!</code></pre>
      <p><strong>Challenge:</strong> Declare a database configuration with:</p>
      <ul>
        <li>Non-nullable <code>dbHost</code> equal to <code>"127.0.0.1"</code>.</li>
        <li>Non-nullable <code>dbPort</code> coerced from <code>"5432"</code> into an <code>Int</code>.</li>
        <li>Nullable <code>String</code> variable <code>dbPassword</code> initialized to <code>NULL</code>.</li>
      </ul>
    `,
    starter: `~~ Non-nullable dbHost & dbPort\n\n~~ Nullable dbPassword\n`,
    hint: 'Use ~(String) and ~(Int) for the two required parameters, and nullable ~String for dbPassword.',
    solution: `ivar~(String) dbHost = "127.0.0.1";
ivar~(Int) dbPort = "5432";
ivar~String dbPassword = NULL;
`,
    checks: [
      { label: 'dbHost == "127.0.0.1", dbPort == 5432 (Int), and dbPassword is NULL', type: 'krb', expr: 'dbHost == "127.0.0.1" && (dbPort is Int) && dbPort == 5432 && (dbPassword is NULL)' },
      { label: 'Both dbHost and dbPort reject NULL assignments at runtime', type: 'krb', script: 'ivar b1 = FALSE;\nivar b2 = FALSE;\ntry dbHost = NULL; catch (ivar e) then b1 = TRUE; end\ntry dbPort = NULL; catch (ivar e) then b2 = TRUE; end\nif (b1 && b2) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 10,
    chapter: 2,
    isBoss: false,
    title: 'On-the-Fly Prefix Casting',
    summary: 'Convert operands inside arithmetic expressions without altering the original variables.',
    body: `
      <p>In Kuroba, if either side of <code>+</code> is a <code>String</code>, <code>+</code> performs string concatenation (<code>"10" + 5</code> &rarr; <code>"105"</code>). To compute numerically without mutating the source variables, cast individual expressions with <code>[Type]</code>:</p>
      <pre><code class="language-kuroba">ivar a = "8";
ivar b = "2.5";
ivar prod = [Int]a * [Float]b; ~~ 20.0 (a is still "8")</code></pre>
      <p><strong>Challenge:</strong> Declare three <code>String</code> variables: <code>subtotal = "250"</code>, <code>shipping = "50"</code>, and <code>discount = "12.5"</code>. Using prefix casts inside the expression, compute <code>grandTotal</code> as <code>subtotal + shipping - discount</code> (<code>Float</code> <code>287.5</code>) while keeping all three source variables as <code>String</code>s.</p>
    `,
    starter: `~~ Raw string amounts (subtotal, shipping, discount)\n\n~~ Compute numeric grandTotal with prefix casts\n`,
    hint: 'Cast each String variable inside the expression to Float before adding and subtracting.',
    solution: `ivar subtotal = "250";
ivar shipping = "50";
ivar discount = "12.5";

ivar grandTotal = [Float]subtotal + [Float]shipping - [Float]discount;
pasteLn(grandTotal);
`,
    checks: [
      { label: 'subtotal, shipping, and discount remain untouched Strings', type: 'krb', expr: '(subtotal is String) && (shipping is String) && (discount is String)' },
      { label: 'grandTotal is Float 287.5', type: 'krb', expr: '(grandTotal is Float) && grandTotal == 287.5' }
    ]
  },

  {
    id: 11,
    chapter: 2,
    isBoss: false,
    title: 'In-Place Dynamic Retyping',
    summary: 'Migrate a live variable from one enforced type contract to another mid-flight.',
    body: `
      <p>What if a variable starts life as a numeric code, and later needs to become a formatted label? Prefixing the assignment target itself changes the variable's contract in place:</p>
      <pre><code class="language-kuroba">ivar~Int slot = 1;
[String]slot = "ARCHIVED"; ~~ 'slot' now enforces ~String!</code></pre>
      <p><strong>Challenge:</strong> Declare <code>signal</code> with an <code>Int</code> contract initialized to <code>404</code>. Double its numeric value (<code>808</code>), then transition <code>signal</code> in place so its contract becomes <code>String</code> holding <code>"ERR-808"</code>.</p>
    `,
    starter: `~~ Initial numeric signal\n\n~~ Double signal, then retype in place to String\n`,
    hint: 'Double signal first, then prefix the assignment target with [String] so signal switches from ~Int to ~String.',
    solution: `ivar~Int signal = 404;
signal *= 2;
[String]signal = ~"ERR-{signal}";
`,
    checks: [
      { label: 'signal is now String "ERR-808"', type: 'krb', expr: '(signal is String) && signal == "ERR-808"' },
      { label: 'signal now enforces a String contract on subsequent assignments', type: 'krb', script: 'signal = 123;\nif ((signal is String) && signal == "123") then signal = "ERR-808"; pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 12,
    chapter: 2,
    isBoss: false,
    title: 'Runtime Introspection with is',
    summary: 'Inspect runtime types, nullity, and variable lock states without crashing.',
    body: `
      <p>The <code>is</code> operator tests a value's runtime type or a variable's lock state, returning <code>TRUE</code> or <code>FALSE</code>:</p>
      <pre><code class="language-kuroba">pasteLn(3.14 is Float);    ~~ TRUE
pasteLn(NULL is NULL);     ~~ TRUE
pasteLn(MY_CONST is lock); ~~ TRUE</code></pre>
      <p><strong>Challenge:</strong> Declare <code>latency = 14.2</code>, <code>fallbackIp = NULL</code>, sealed <code>API_SECRET = "k9-secret"</code>, and mutable <code>tempBuffer = 0</code>. Then compute a boolean <code>auditPassed</code> using <code>is</code> checks verifying all four conditions at once: <code>latency</code> is a <code>Float</code>, <code>fallbackIp</code> is <code>NULL</code>, <code>API_SECRET</code> is locked, and <code>tempBuffer</code> is unlocked.</p>
    `,
    starter: `~~ Bindings to audit (latency, fallbackIp, API_SECRET, tempBuffer)\n\n~~ Compute auditPassed using runtime 'is' checks\n`,
    hint: 'Combine the four is expressions (is Float, is NULL, is lock, is unlock) with &&.',
    solution: `ivar latency = 14.2;
ivar fallbackIp = NULL;
isealed API_SECRET = "k9-secret";
ivar tempBuffer = 0;

ivar auditPassed = (latency is Float) && (fallbackIp is NULL) && (API_SECRET is lock) && (tempBuffer is unlock);
`,
    checks: [
      { label: 'Uses is Float, is NULL, is lock, and is unlock', type: 'code', pattern: /\bis\s+Float\b[\s\S]*\bis\s+NULL\b[\s\S]*\bis\s+lock\b[\s\S]*\bis\s+unlock\b/ },
      { label: 'API_SECRET is locked and auditPassed is TRUE', type: 'krb', expr: '(API_SECRET is lock) && auditPassed == TRUE' }
    ]
  },

  {
    id: 54,
    chapter: 2,
    isBoss: false,
    title: 'First-Class Range & Bounded Variables',
    summary: 'Create inclusive intervals (0..100, 0..~), test membership with in, and constrain numeric variables.',
    body: `
      <p><code>Range</code> is a first-class type representing inclusive intervals, with <code>~</code> for open bounds (<code>.min</code> and <code>.max</code> return <code>NULL</code> when open):</p>
      <pre><code class="language-kuroba">ivar~Range zone = 0..100;
ivar~Range openHi = 10..~;
pasteLn(42 in zone);     ~~ TRUE
pasteLn(openHi.max);     ~~ NULL

ivar~Int[zone] hp = 80;  ~~ Throws RangeError if assigned outside 0..100</code></pre>
      <p><strong>Challenge:</strong></p>
      <ul>
        <li>Declare <code>ivar~Range safe = 1..50;</code> and <code>ivar~Range high = 51..~;</code>.</li>
        <li>Declare <code>ivar~Bool inSafe = 25 in safe;</code> and <code>ivar~Bool inHigh = 80 in high;</code>.</li>
        <li>Declare a range-constrained variable <code>ivar~Int[safe] level = 10;</code> and update it to <code>40</code>.</li>
      </ul>
    `,
    starter: `~~ Define safe (1..50) and high (51..~)\n\n~~ Check membership with 'in'\n\n~~ Declare bounded level constrained to safe\n`,
    hint: 'Use ivar~Int[safe] level = 10; and then level = 40;.',
    solution: `ivar~Range safe = 1..50;
ivar~Range high = 51..~;
ivar~Bool inSafe = 25 in safe;
ivar~Bool inHigh = 80 in high;
ivar~Int[safe] level = 10;
level = 40;
`,
    checks: [
      { label: 'Uses Range literals (..), in, and bounded [safe]', type: 'code', pattern: /\.\.[\s\S]*\bin\b[\s\S]*\[safe\]/ },
      { label: 'Membership checks and open bound .max == NULL', type: 'krb', expr: 'inSafe && inHigh && high.max == NULL' },
      { label: 'level is 40 and respects safe bounds', type: 'krb', expr: 'level == 40 && (level in safe)' }
    ]
  },

  {
    id: 13,
    chapter: 2,
    isBoss: true,
    title: 'Flight Blackbox Validator',
    summary: 'Boss Challenge: Coerce raw telemetry, enforce non-null safety, retype status codes, and seal the blackbox.',
    body: `
      <p><strong>Boss Scenario:</strong> Process raw aircraft telemetry from scratch:</p>
      <ul>
        <li>Start from raw strings <code>rawFlight = "KR-77"</code>, <code>rawAlt = "10400"</code>, <code>rawClimb = "250.5"</code>.</li>
        <li>Create a strict <strong>non-nullable</strong> string <code>flightCode</code> from <code>rawFlight</code>.</li>
        <li>Compute a typed <code>Float</code> variable <code>targetAltitude</code> equal to the numeric sum of <code>rawAlt</code> and <code>rawClimb</code> (<code>10650.5</code>).</li>
        <li>Start <code>statusReg</code> as a typed <code>Int</code> equal to <code>1</code>; when <code>targetAltitude &gt; 10000</code>, retype <code>statusReg</code> in place into a <code>String</code> holding <code>"CRUISE"</code>.</li>
        <li>Declare sealed <code>blackboxSeal = "EMPTY"</code>, update it to <code>"KR-77@10650.5:CRUISE"</code> (ending sealed), and print it.</li>
      </ul>
    `,
    starter: `~~ Raw telemetry inputs\n\n~~ Non-nullable flightCode & Float targetAltitude\n\n~~ Retype statusReg & update sealed blackboxSeal\n`,
    hint: 'Enforce ~(String) on flightCode, cast rawAlt and rawClimb to Float, retype statusReg with [String], and unlock blackboxSeal before writing.',
    solution: `ivar rawFlight = "KR-77";
ivar rawAlt = "10400";
ivar rawClimb = "250.5";
ivar~Int statusReg = 1;
isealed blackboxSeal = "EMPTY";

ivar~(String) flightCode = rawFlight;
ivar~Float targetAltitude = [Float]rawAlt + [Float]rawClimb;
if (targetAltitude > 10000) then
    [String]statusReg = "CRUISE";
end

blackboxSeal.unlock;
blackboxSeal = ~"{flightCode}@{targetAltitude}:{statusReg}";
pasteLn(blackboxSeal);
`,
    checks: [
      { label: 'flightCode is non-nullable and equals "KR-77"', type: 'krb', script: 'ivar ok = (flightCode == "KR-77");\ntry flightCode = NULL; ok = FALSE; catch (ivar e) then end\nif (ok) then pasteLn("__KRB_OK__"); end' },
      { label: 'targetAltitude is Float 10650.5 and statusReg was retyped to String "CRUISE"', type: 'krb', expr: '(targetAltitude is Float) && targetAltitude == 10650.5 && (statusReg is String) && statusReg == "CRUISE"' },
      { label: 'blackboxSeal equals "KR-77@10650.5:CRUISE" and is locked', type: 'krb', expr: 'blackboxSeal == "KR-77@10650.5:CRUISE" && (blackboxSeal is lock)' },
      { label: 'Prints the sealed blackbox summary', type: 'stdout', exact: 'KR-77@10650.5:CRUISE' }
    ]
  },

  {
    id: 14,
    chapter: 3,
    isBoss: false,
    title: 'Clock Arithmetic & Compound Operators',
    summary: 'Use integer division, modulo %, and compound updates to convert raw seconds into clock parts.',
    body: `
      <p>Integer division <code>/</code> between two <code>Int</code>s truncates toward zero, and <code>%</code> yields the remainder. Compound operators (<code>+=</code>, <code>-=</code>, <code>*=</code>, <code>/=</code>, <code>%=</code>) and <code>++</code> / <code>--</code> mutate variables concisely:</p>
      <pre><code class="language-kuroba">ivar total = 130;
ivar dozens = total / 12;   ~~ 10
ivar leftover = total % 12; ~~ 10</code></pre>
      <p><strong>Challenge:</strong> Initialize <code>totalSeconds = 3665</code>, add a <code>62</code>-second penalty, subtract <code>1</code> bonus second (reaching <code>3726</code>), then decompose <code>totalSeconds</code> into integer variables <code>hours</code>, <code>minutes</code> (<code>0..59</code>), and <code>seconds</code> (<code>0..59</code>).</p>
    `,
    starter: `~~ Initial totalSeconds & compound adjustments\n\n~~ Decompose into hours, minutes, and seconds\n`,
    hint: '1 hour is 3600 seconds. Extract hours with / 3600, then split the remainder % 3600 into minutes and seconds.',
    solution: `ivar totalSeconds = 3665;
totalSeconds += 62;
totalSeconds--;

ivar hours = totalSeconds / 3600;
ivar minutes = (totalSeconds % 3600) / 60;
ivar seconds = totalSeconds % 60;
pasteLn(~"{hours}h {minutes}m {seconds}s");
`,
    checks: [
      { label: 'totalSeconds updated to 3726', type: 'krb', expr: 'totalSeconds == 3726' },
      { label: 'Decomposed accurately: hours == 1, minutes == 2, seconds == 6', type: 'krb', expr: 'hours == 1 && minutes == 2 && seconds == 6' }
    ]
  },

  {
    id: 15,
    chapter: 3,
    isBoss: false,
    title: 'Boolean Precedence & Access Rules',
    summary: 'Translate real-world authorization rules into precise boolean logic.',
    body: `
      <p>Logical NOT <code>!</code> binds tightest, followed by <code>&amp;&amp;</code> (AND), and then <code>||</code> (OR). Use parentheses whenever grouping an OR condition inside an AND rule:</p>
      <pre><code class="language-kuroba">~~ Wrong: a && b || c  means (a && b) || c
~~ Right: a && (b || c)</code></pre>
      <p><strong>Challenge:</strong> Implement <code>canDeploy(ivar testsGreen, ivar isHotfix, ivar hasApproval, ivar freezeActive)</code> returning a <code>Bool</code>:</p>
      <ul>
        <li>When <code>freezeActive</code> is true, deployment is allowed <strong>only</strong> if both <code>isHotfix</code> and <code>hasApproval</code> are true.</li>
        <li>Otherwise, deployment requires <code>testsGreen</code> to be true AND at least one of <code>hasApproval</code> or <code>isHotfix</code>.</li>
      </ul>
    `,
    starter: `~~ Implement canDeploy(testsGreen, isHotfix, hasApproval, freezeActive)\n`,
    hint: 'Handle freezeActive first (returning isHotfix && hasApproval), otherwise return testsGreen && (hasApproval || isHotfix).',
    solution: `function canDeploy(ivar testsGreen, ivar isHotfix, ivar hasApproval, ivar freezeActive) then
    if (freezeActive) then
        return isHotfix && hasApproval;
    end
    return testsGreen && (hasApproval || isHotfix);
end
`,
    checks: [
      { label: 'Normal window: requires testsGreen and (hasApproval or isHotfix)', type: 'krb', expr: 'canDeploy(TRUE, FALSE, TRUE, FALSE) == TRUE && canDeploy(TRUE, TRUE, FALSE, FALSE) == TRUE && canDeploy(FALSE, TRUE, TRUE, FALSE) == FALSE && canDeploy(TRUE, FALSE, FALSE, FALSE) == FALSE' },
      { label: 'Freeze window: blocks normal deploys, allows approved hotfixes', type: 'krb', expr: 'canDeploy(TRUE, FALSE, TRUE, TRUE) == FALSE && canDeploy(TRUE, TRUE, FALSE, TRUE) == FALSE && canDeploy(FALSE, TRUE, TRUE, TRUE) == TRUE' }
    ]
  },

  {
    id: 55,
    chapter: 3,
    isBoss: false,
    title: 'Chained Comparisons & Ternary (? :)',
    summary: 'Chain relational operators Python-style (1 <= x < 10) and pick values inline with cond ? a : b.',
    body: `
      <p>Kuroba supports chained comparisons (middle operands are evaluated strictly once) and the right-associative ternary operator:</p>
      <pre><code class="language-kuroba">ivar temp = 22;
ivar ok = 18 <= temp <= 25;                    ~~ TRUE
ivar label = temp >= 30 ? "Hot" : temp >= 18 ? "Mild" : "Cold";</code></pre>
      <p><strong>Challenge:</strong> Given <code>ivar score = 85;</code>:</p>
      <ul>
        <li>Compute <code>ivar~Bool passing = 60 <= score <= 100;</code> using a chained comparison.</li>
        <li>Compute <code>ivar~String rank</code> using chained ternaries: <code>"S"</code> if <code>score >= 90</code>, <code>"A"</code> if <code>score >= 80</code>, else <code>"B"</code>.</li>
      </ul>
    `,
    starter: `ivar score = 85;\n\n~~ Chained comparison for passing\n\n~~ Ternary chain for rank\n`,
    hint: 'Write 60 <= score <= 100 for passing, and score >= 90 ? "S" : score >= 80 ? "A" : "B" for rank.',
    solution: `ivar score = 85;
ivar~Bool passing = 60 <= score <= 100;
ivar~String rank = score >= 90 ? "S" : score >= 80 ? "A" : "B";
`,
    checks: [
      { label: 'Uses chained comparison and ternary ? :', type: 'code', pattern: /<=.*<=[\s\S]*\?[\s\S]*:/ },
      { label: 'passing is TRUE and rank is "A"', type: 'krb', expr: 'passing == TRUE && rank == "A"' }
    ]
  },

  {
    id: 56,
    chapter: 3,
    isBoss: false,
    title: 'Null-Coalescing (??, ??=) & Optional Chaining (?.)',
    summary: 'Provide NULL fallbacks without clobbering 0 or FALSE, and safely traverse nullable objects with ?.',
    body: `
      <p>Three operators keep <code>NULL</code> handling concise and safe:</p>
      <ul>
        <li><code>a ?? b</code> returns <code>a</code> unless it is strictly <code>NULL</code> (preserving <code>0</code>, <code>""</code>, and <code>FALSE</code>).</li>
        <li><code>x ??= b</code> assigns <code>b</code> only if <code>x</code> is <code>NULL</code>.</li>
        <li><code>obj?.prop</code>, <code>list?.[0]</code>, and <code>fn?.()</code> short-circuit to <code>NULL</code> when the target is <code>NULL</code>.</li>
      </ul>
      <p><strong>Challenge:</strong></p>
      <ul>
        <li>Declare <code>ivar player = NULL;</code> and <code>ivar dmg = player?.weapon?.damage ?? 5;</code>.</li>
        <li>Declare <code>ivar zero = 0 ?? 99;</code> (must stay <code>0</code>).</li>
        <li>Declare <code>ivar tag = NULL;</code>, apply <code>tag ??= "guest";</code>, then <code>tag ??= "other";</code> (must stay <code>"guest"</code>).</li>
      </ul>
    `,
    starter: `~~ Optional chaining + ?? fallback\n\n~~ Falsy preservation with 0 ?? 99\n\n~~ Null-coalescing assignment ??=\n`,
    hint: 'player?.weapon?.damage evaluates to NULL, so ?? 5 yields 5. tag ??= "other" is skipped because tag is no longer NULL.',
    solution: `ivar player = NULL;
ivar dmg = player?.weapon?.damage ?? 5;
ivar zero = 0 ?? 99;
ivar tag = NULL;
tag ??= "guest";
tag ??= "other";
`,
    checks: [
      { label: 'Uses ?., ??, and ??=', type: 'code', pattern: /\?\.[\s\S]*\?\?[\s\S]*\?\?=/ },
      { label: 'dmg is 5, zero stays 0, and tag is "guest"', type: 'krb', expr: 'dmg == 5 && zero == 0 && tag == "guest"' }
    ]
  },

  {
    id: 16,
    chapter: 3,
    isBoss: false,
    title: 'Multi-Branch Conditionals (if / elif / else)',
    summary: 'Order threshold checks carefully in cascading if / elif / else chains.',
    body: `
      <p>In an <code>if ... elif ... else ... end</code> chain, Kuroba executes the <strong>first</strong> branch whose condition is truthy and skips the rest:</p>
      <pre><code class="language-kuroba">if (ms &lt; 20) then
    tier = "Ultra";
elif (ms &lt; 60) then
    tier = "Good";
else
    tier = "Lag";
end</code></pre>
      <p><strong>Challenge:</strong> Implement <code>shippingFee(ivar weightKg)</code> matching this progressive rate table:</p>
      <ul>
        <li><code>weightKg &lt;= 0</code> &rarr; <code>0</code></li>
        <li><code>0 &lt; weightKg &lt;= 2</code> &rarr; <code>5</code></li>
        <li><code>2 &lt; weightKg &lt;= 10</code> &rarr; <code>12</code></li>
        <li>Above <code>10</code> kg &rarr; <code>25</code></li>
      </ul>
    `,
    starter: `~~ Implement shippingFee(weightKg) with if / elif / else\n`,
    hint: 'Check the smallest upper bounds first (<= 0, then <= 2, then <= 10, then else).',
    solution: `function shippingFee(ivar weightKg) then
    if (weightKg <= 0) then
        return 0;
    elif (weightKg <= 2) then
        return 5;
    elif (weightKg <= 10) then
        return 12;
    else
        return 25;
    end
end
`,
    checks: [
      { label: 'Handles zero/negative weights -> 0', type: 'krb', expr: 'shippingFee(0) == 0 && shippingFee(-3) == 0' },
      { label: 'Returns 5 for (0..2], 12 for (2..10], and 25 above 10', type: 'krb', expr: 'shippingFee(1) == 5 && shippingFee(2) == 5 && shippingFee(7) == 12 && shippingFee(10) == 12 && shippingFee(11) == 25' }
    ]
  },

  {
    id: 60,
    chapter: 3,
    isBoss: false,
    title: 'Single-Line Guards & for (iconst ...) Filtering',
    summary: 'Write concise one-line guards without then/end, read-only loop variables, and skip-filtered comprehensions.',
    body: `
      <p>Single-statement guards can be written on <strong>one line</strong> without <code>then</code> or <code>end</code>. Complex conditions still require parentheses, while single flags do not:</p>
      <pre><code class="language-kuroba">if (score &lt; 0) return 0;
if !active skip;</code></pre>
      <p>In <code>for ... in</code> loops and list comprehensions, you can declare read-only loop variables with <code>iconst</code> and filter elements with <code>skip</code>:</p>
      <pre><code class="language-kuroba">ivar evens = for (iconst n in 1..10) then
    if (n % 2 == 0) then n else skip; end
end;</code></pre>
      <p><strong>Challenge:</strong> Write a function <code>filterPositiveDoubles(ivar nums)</code> that:</p>
      <ul>
        <li>Uses a single-line guard <code>if (nums == NULL) return [];</code>.</li>
        <li>Uses a <code>for (iconst n in nums)</code> expression with <code>skip</code> to keep only numbers <code>&gt; 0</code> and double them (<code>n * 2</code>).</li>
      </ul>
    `,
    starter: `~~ Implement filterPositiveDoubles(nums) with a single-line guard and for (iconst ...) + skip\n`,
    hint: 'Start with if (nums == NULL) return []; then return for (iconst n in nums) then if (n > 0) then n * 2 else skip; end end;',
    solution: `function filterPositiveDoubles(ivar nums) then
    if (nums == NULL) return [];
    return for (iconst n in nums) then
        if (n > 0) then n * 2 else skip; end
    end;
end
`,
    checks: [
      { label: 'Uses a single-line if guard without then/end', type: 'code', pattern: /\bif\s*\([^)]+\)\s+return\b/ },
      { label: 'Uses for (iconst ...) with skip filtering', type: 'code', pattern: /\bfor\s*\(\s*iconst\b[\s\S]*\bskip\b/ },
      { label: 'Handles NULL and filters/doubles positive values', type: 'krb', script: 'ivar a = filterPositiveDoubles(NULL);\nivar b = filterPositiveDoubles([-3, 0, 2, 5]);\nif (a.count() == 0 && b.count() == 2 && b[0] == 4 && b[1] == 10) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 17,
    chapter: 3,
    isBoss: false,
    title: 'Pattern Matching with switch / case',
    summary: 'Dispatch opcodes cleanly with switch and catch unknown inputs with the ~ fallback.',
    body: `
      <p><code>switch</code> evaluates an expression once and matches it against <code>case</code> blocks, falling back to <code>case ~ then</code> when nothing else matches:</p>
      <pre><code class="language-kuroba">switch grade then
    case "A" then bonus = 100; break; end
    case "B" then bonus = 50; break; end
    case ~ then bonus = 0; end
end</code></pre>
      <p><strong>Challenge:</strong> Write a function <code>execOpcode(ivar op, ivar a, ivar b)</code> using a <code>switch</code> block on <code>op</code>:</p>
      <ul>
        <li><code>"ADD"</code> &rarr; <code>a + b</code></li>
        <li><code>"SUB"</code> &rarr; <code>a - b</code></li>
        <li><code>"MUL"</code> &rarr; <code>a * b</code></li>
        <li>Any other opcode &rarr; <code>-1</code></li>
      </ul>
    `,
    starter: `~~ Implement execOpcode(op, a, b) using switch / case / ~\n`,
    hint: 'Match each opcode string inside switch op then, and use case ~ then for unknown opcodes.',
    solution: `function execOpcode(ivar op, ivar a, ivar b) then
    ivar out = 0;
    switch op then
        case "ADD" then out = a + b; break; end
        case "SUB" then out = a - b; break; end
        case "MUL" then out = a * b; break; end
        case ~ then out = -1; end
    end
    return out;
end
`,
    checks: [
      { label: 'Uses switch and fallback case ~', type: 'code', pattern: /\bswitch\b[\s\S]*\bcase\s+~/ },
      { label: 'Evaluates ADD, SUB, MUL, and unknown opcodes accurately', type: 'krb', expr: 'execOpcode("ADD", 7, 5) == 12 && execOpcode("SUB", 7, 5) == 2 && execOpcode("MUL", 7, 5) == 35 && execOpcode("NOP", 7, 5) == -1' }
    ]
  },

  {
    id: 18,
    chapter: 3,
    isBoss: false,
    title: 'Multi-Value switch & Partial Wildcards',
    summary: 'Match multiple coordinates at once with switch x, y, partial ~ wildcards, and universal case ~.',
    body: `
      <p>A single <code>switch</code> block can match up to <strong>16 comma-separated values</strong> at once. Use <code>~</code> in any slot as a partial wildcard (don't care), and a standalone <code>case ~ then</code> as the universal fallback:</p>
      <pre><code class="language-kuroba">switch x, y then
    case 0, 0 then return "origin"; end
    case 0, ~ then return "y-axis"; end
    case ~, 0 then return "x-axis"; end
    case ~ then return "other"; end
end</code></pre>
      <p><strong>Challenge:</strong> Write a function <code>classifyPoint(x, y)</code> using multi-value <code>switch x, y</code> that returns:</p>
      <ul>
        <li><code>"origin"</code> when <code>x == 0</code> and <code>y == 0</code>,</li>
        <li><code>"y-axis"</code> when <code>x == 0</code> and <code>y</code> is anything else,</li>
        <li><code>"x-axis"</code> when <code>y == 0</code> and <code>x</code> is anything else,</li>
        <li><code>"field"</code> for all other points via <code>case ~ then</code>.</li>
      </ul>
    `,
    starter: `~~ Implement classifyPoint(x, y) using multi-value switch x, y\n`,
    hint: 'Use switch x, y then with case 0, 0, case 0, ~, case ~, 0, and case ~ then.',
    solution: `function classifyPoint(ivar x, ivar y) then
    switch x, y then
        case 0, 0 then
            return "origin";
        end
        case 0, ~ then
            return "y-axis";
        end
        case ~, 0 then
            return "x-axis";
        end
        case ~ then
            return "field";
        end
    end
end
`,
    checks: [
      { label: 'Uses multi-value switch with partial ~ wildcards', type: 'code', pattern: /\bswitch\s+[^,]+,[\s\S]*\bcase\s+0\s*,\s*~|\bcase\s+~\s*,\s*0/ },
      { label: 'Classifies (0,0), (0,5), (3,0), and (4,7) accurately', type: 'krb', expr: 'classifyPoint(0, 0) == "origin" && classifyPoint(0, 5) == "y-axis" && classifyPoint(3, 0) == "x-axis" && classifyPoint(4, 7) == "field"' }
    ]
  },

  {
    id: 19,
    chapter: 3,
    isBoss: false,
    title: 'Iterative Convergence (while & do ... while)',
    summary: 'Simulate step-by-step processes whose iteration count is unknown ahead of time.',
    body: `
      <p>Use <code>while (cond) then ... end</code> when a loop might run zero or more times, and <code>do then ... while (cond);</code> when the body must execute at least once:</p>
      <pre><code class="language-kuroba">ivar n = 100;
while (n &gt; 1) then
    n /= 2;
end</code></pre>
      <p><strong>Challenge:</strong> Implement the Collatz step counter <code>collatzSteps(ivar n)</code>: while <code>n &gt; 1</code>, divide even <code>n</code> by <code>2</code>, or replace odd <code>n</code> with <code>n * 3 + 1</code>. Return how many steps it took to reach <code>1</code> (<code>1</code> takes <code>0</code> steps; <code>6</code> takes <code>8</code> steps).</p>
    `,
    starter: `~~ Implement collatzSteps(n)\n`,
    hint: 'Test parity with n % 2 == 0 inside a while (n > 1) loop and increment a step counter each iteration.',
    solution: `function collatzSteps(ivar n) then
    ivar steps = 0;
    while (n > 1) then
        if (n % 2 == 0) then
            n = n / 2;
        else
            n = n * 3 + 1;
        end
        steps++;
    end
    return steps;
end
`,
    checks: [
      { label: 'collatzSteps(1) == 0, collatzSteps(6) == 8, collatzSteps(27) == 111', type: 'krb', expr: 'collatzSteps(1) == 0 && collatzSteps(6) == 8 && collatzSteps(27) == 111' }
    ]
  },

  {
    id: 20,
    chapter: 3,
    isBoss: false,
    title: 'Loop Control with for, skip & break',
    summary: 'Filter noisy sequences cleanly with skip; and halt on emergency thresholds with break;.',
    body: `
      <p>Inside <code>for</code> and <code>while</code> loops, <code>skip;</code> immediately advances to the next iteration, while <code>break;</code> exits the loop completely:</p>
      <pre><code class="language-kuroba">for (ivar i = 0; i &lt; 10; i++) then
    if (i == 4) then skip; end
    if (i == 8) then break; end
end</code></pre>
      <p><strong>Challenge:</strong> Write <code>scanReactor(ivar limit)</code> scanning integers <code>tick</code> from <code>1</code> up to <code>limit</code> (inclusive) into <code>energy = 0</code>:</p>
      <ul>
        <li>Skip calibration ticks divisible by <code>4</code> via <code>skip;</code>.</li>
        <li>Add <code>tick * 5</code> to <code>energy</code> on valid ticks.</li>
        <li>As soon as <code>energy</code> strictly exceeds <code>100</code>, stop immediately with <code>break;</code> and return <code>energy</code>.</li>
      </ul>
    `,
    starter: `~~ Implement scanReactor(limit) using for, skip, and break\n`,
    hint: 'Check divisibility by 4 first (skip;), then add tick * 5 to energy, and check if energy > 100 to break;.',
    solution: `function scanReactor(ivar limit) then
    ivar energy = 0;
    for (ivar tick = 1; tick <= limit; tick++) then
        if (tick % 4 == 0) then skip; end
        energy += tick * 5;
        if (energy > 100) then break; end
    end
    return energy;
end
`,
    checks: [
      { label: 'Uses for, skip;, and break;', type: 'code', pattern: /\bfor\b[\s\S]*\bskip\s*;[\s\S]*\bbreak\s*;/ },
      { label: 'scanReactor(5) == 55 and scanReactor(20) halts early at 120', type: 'krb', expr: 'scanReactor(5) == 55 && scanReactor(20) == 120' }
    ]
  },

  {
    id: 57,
    chapter: 3,
    isBoss: false,
    title: 'Loop else Clauses & Infinite Range Loops (0..~)',
    summary: 'Run fallback logic when a loop finishes without break, and iterate open upper-bound ranges until break.',
    body: `
      <p>Any <code>for</code>, <code>for ... in</code>, or <code>while</code> loop supports an <code>else</code> clause that runs <strong>only if no <code>break;</code> occurred</strong>. You can also loop over an open upper-bound range like <code>0..~</code> as an infinite counter until <code>break;</code>:</p>
      <pre><code class="language-kuroba">for (ivar n in 0..~) then
    if (n == 4) then break; end
end</code></pre>
      <p><strong>Challenge:</strong></p>
      <ul>
        <li>Loop <code>for (ivar i in 1..5)</code> searching for <code>99</code> (never found): in its <code>else</code> block, set <code>ivar status = "missing";</code>.</li>
        <li>Loop <code>for (ivar n in 1..~)</code>, accumulating <code>sum += n</code> and breaking as soon as <code>n == 4</code> (so <code>sum</code> equals <code>10</code>).</li>
      </ul>
    `,
    starter: `ivar status = "";\n~~ Search 1..5 with for ... else\n\nivar sum = 0;\n~~ Infinite counter loop 1..~ stopping at n == 4\n`,
    hint: 'In the second loop, add n to sum BEFORE checking if (n == 4) then break; end.',
    solution: `ivar status = "";
for (ivar i in 1..5) then
    if (i == 99) then break; end
else
    status = "missing";
end

ivar sum = 0;
for (ivar n in 1..~) then
    sum += n;
    if (n == 4) then break; end
end
`,
    checks: [
      { label: 'Uses for ... else and open range ..~', type: 'code', pattern: /\belse\b[\s\S]*\.\.~/ },
      { label: 'status is "missing" and sum is 10', type: 'krb', expr: 'status == "missing" && sum == 10' }
    ]
  },

  {
    id: 21,
    chapter: 3,
    isBoss: true,
    title: 'Dungeon Wave Scorer',
    summary: 'Boss Challenge: Combine loops, pattern matching, skip, and early termination.',
    body: `
      <p><strong>Boss Scenario:</strong> Implement <code>scoreDungeon(ivar waves, ivar cursedWave)</code> simulating waves <code>1</code> through <code>waves</code>:</p>
      <ul>
        <li>Start with <code>hp = 100</code> and <code>gold = 0</code>.</li>
        <li>If the current wave number equals <code>cursedWave</code>, skip that wave completely!</li>
        <li>Classify the wave by <code>w % 4</code> using <code>switch</code>:
          <ul>
            <li><code>0</code> (Boss wave): costs <code>35</code> HP and awards <code>50</code> gold.</li>
            <li><code>2</code> (Trap wave): costs <code>20</code> HP and awards <code>10</code> gold.</li>
            <li>All other waves: cost <code>5</code> HP and award <code>15</code> gold.</li>
          </ul>
        </li>
        <li>If <code>hp &lt;= 0</code> after taking wave damage, exit the loop immediately without awarding that wave's gold and return <code>gold</code> earned so far.</li>
      </ul>
    `,
    starter: `~~ Implement scoreDungeon(waves, cursedWave)\n`,
    hint: 'Subtract wave damage from hp and check hp <= 0 to break BEFORE adding that wave\'s gold reward.',
    solution: `function scoreDungeon(ivar waves, ivar cursedWave) then
    ivar hp = 100;
    ivar gold = 0;
    for (ivar w = 1; w <= waves; w++) then
        if (w == cursedWave) then skip; end
        ivar cost = 0;
        ivar reward = 0;
        switch (w % 4) then
            case 0 then cost = 35; reward = 50; break; end
            case 2 then cost = 20; reward = 10; break; end
            case ~ then cost = 5; reward = 15; end
        end
        hp -= cost;
        if (hp <= 0) then break; end
        gold += reward;
    end
    return gold;
end
`,
    checks: [
      { label: 'Uses switch / case ~ and skip', type: 'code', pattern: /\bskip\b[\s\S]*\bswitch\b|\bswitch\b[\s\S]*\bskip\b/ },
      { label: 'Survives 8 waves when wave 4 is skipped -> 130 gold', type: 'krb', expr: 'scoreDungeon(8, 4) == 130' },
      { label: 'Halts before awarding gold on fatal wave (12 waves, no skip -> 130 gold)', type: 'krb', expr: 'scoreDungeon(12, 99) == 130' }
    ]
  },

  {
    id: 22,
    chapter: 4,
    isBoss: false,
    title: 'Dynamic Lists',
    summary: 'Manipulate 0-indexed arrays with .push(), .pop(), .peek(), and .count().',
    body: `
      <p>Lists grow and shrink dynamically:</p>
      <pre><code class="language-kuroba">ivar bag = ["Torch", "Rope"];
bag.push("Key");       ~~ Appends at end
ivar top = bag.peek(); ~~ Reads "Key" without removing
ivar out = bag.pop();  ~~ Removes and returns "Key"</code></pre>
      <p><strong>Challenge:</strong> Write <code>rotateLeft(ivar items)</code>: if <code>items</code> has 2 or more elements, remove the first element (<code>items.pop(0)</code>) and append it to the back, returning <code>items</code>. Then create <code>belt = ["Sword", "Potion", "Bomb", "Map"]</code> and call <code>rotateLeft(belt)</code>.</p>
    `,
    starter: `~~ Implement rotateLeft(items)\n\n~~ Create belt and rotate it left once\n`,
    hint: 'Check items.count() >= 2, then extract index 0 with items.pop(0) and append it with items.push(...).',
    solution: `function rotateLeft(ivar items) then
    if (items.count() >= 2) then
        ivar first = items.pop(0);
        items.push(first);
    end
    return items;
end

ivar belt = ["Sword", "Potion", "Bomb", "Map"];
rotateLeft(belt);
`,
    checks: [
      { label: 'Rotates belt -> ["Potion", "Bomb", "Map", "Sword"]', type: 'krb', expr: 'belt.count() == 4 && belt[0] == "Potion" && belt[3] == "Sword"' },
      { label: 'Safely handles empty and single-item lists without crashing', type: 'krb', script: 'ivar e = rotateLeft([]);\nivar s = rotateLeft(["Solo"]);\nif (e.count() == 0 && s.count() == 1 && s[0] == "Solo") then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 23,
    chapter: 4,
    isBoss: false,
    title: 'LIFO Stacks vs. FIFO Queues',
    summary: 'Choose ~Stack vs ~Queue contracts to control removal order on .pop() and .peek().',
    body: `
      <p>Declaring a collection as <code>ivar~Stack</code> pops from the <strong>back</strong> (Last-In, First-Out), whereas <code>ivar~Queue</code> pops from the <strong>front</strong> (First-In, First-Out):</p>
      <pre><code class="language-kuroba">ivar~Stack s = [1, 2, 3];
s.pop(); ~~ 3

ivar~Queue q = [1, 2, 3];
q.pop(); ~~ 1</code></pre>
      <p><strong>Challenge:</strong> Build a print spooler &amp; undo history:</p>
      <ul>
        <li>Declare a FIFO <code>spooler</code> holding <code>["Spec.pdf", "Diagram.png", "Invoice.txt"]</code> and an empty LIFO <code>undoStack</code>.</li>
        <li>Pop the first job from <code>spooler</code> into <code>firstPrinted</code> and push it onto <code>undoStack</code>.</li>
        <li>Pop the second job from <code>spooler</code> and push it onto <code>undoStack</code>.</li>
        <li>Undo the most recent completed job by popping from <code>undoStack</code> into <code>lastUndone</code>.</li>
      </ul>
    `,
    starter: `~~ Declare FIFO spooler & LIFO undoStack\n\n~~ Process 2 jobs into undoStack, then undo 1 into lastUndone\n`,
    hint: 'Use ~Queue for spooler (FIFO) and ~Stack for undoStack (LIFO).',
    solution: `ivar~Queue spooler = ["Spec.pdf", "Diagram.png", "Invoice.txt"];
ivar~Stack undoStack = [];

ivar firstPrinted = spooler.pop();
undoStack.push(firstPrinted);
undoStack.push(spooler.pop());
ivar lastUndone = undoStack.pop();
`,
    checks: [
      { label: 'firstPrinted == "Spec.pdf" and spooler.peek() == "Invoice.txt"', type: 'krb', expr: 'firstPrinted == "Spec.pdf" && spooler.count() == 1 && spooler.peek() == "Invoice.txt"' },
      { label: 'lastUndone == "Diagram.png" and undoStack still holds "Spec.pdf"', type: 'krb', expr: 'lastUndone == "Diagram.png" && undoStack.count() == 1 && undoStack.peek() == "Spec.pdf"' }
    ]
  },

  {
    id: 24,
    chapter: 4,
    isBoss: false,
    title: 'Associative Tables & Dynamic Keys',
    summary: 'Count frequencies and build lookup maps using Table literals and bracket [key] indexing.',
    body: `
      <p>Tables store key-value pairs. Use <code>tbl.field</code> when the key is a known identifier, and <code>tbl[keyExpr]</code> when the key comes from a variable! Reading a missing key returns <code>NULL</code>:</p>
      <pre><code class="language-kuroba">ivar counts = {};
ivar word = "oak";
if (counts[word] is NULL) then
    counts[word] = 1;
else
    counts[word] += 1;
end</code></pre>
      <p><strong>Challenge:</strong> Write <code>tallyVotes(ivar ballots)</code> returning a frequency <code>Table</code> mapping each candidate name to its vote count. Then store <code>tallyVotes(["Aoi", "Kenji", "Aoi", "Ren", "Aoi", "Kenji"])</code> in <code>tally</code>.</p>
    `,
    starter: `~~ Implement tallyVotes(ballots)\n\n~~ Run tallyVotes on the sample ballots into 'tally'\n`,
    hint: 'Loop over ballots; if res[name] is NULL initialize it to 1, otherwise increment res[name] += 1.',
    solution: `function tallyVotes(ivar ballots) then
    ivar res = {};
    for (ivar i = 0; i < ballots.count(); i++) then
        ivar candidate = ballots[i];
        if (res[candidate] is NULL) then
            res[candidate] = 1;
        else
            res[candidate] += 1;
        end
    end
    return res;
end

ivar tally = tallyVotes(["Aoi", "Kenji", "Aoi", "Ren", "Aoi", "Kenji"]);
`,
    checks: [
      { label: 'Returns an accurate frequency Table across candidates', type: 'krb', expr: '(tally is Table) && tally.count() == 3 && tally.Aoi == 3 && tally.Kenji == 2 && tally.Ren == 1' },
      { label: 'Works on arbitrary input lists', type: 'krb', script: 'ivar t2 = tallyVotes(["X", "X"]);\nif (t2.count() == 1 && t2.X == 2) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 61,
    chapter: 4,
    isBoss: false,
    title: 'Modern List & Table Methods + Shorthand',
    summary: 'Sort, splice, slice Lists, inspect/delete Table keys, and build Tables with { key } shorthand.',
    body: `
      <p>Lists support in-place <code>.sort()</code>, <code>.reverse()</code>, <code>.splice(start, deleteCount?, ...items)</code>, <code>.shift()</code>, <code>.removeAt(i)</code>, plus non-mutating <code>.slice(a, b)</code> and <code>.indexOf(val)</code>.</p>
      <p>Tables support <code>.keys()</code>, <code>.values()</code>, <code>.delete(key)</code>, <code>.clear()</code>, and <strong>property shorthand</strong> (<code>{ name, score }</code> instead of <code>{ name: name, score: score }</code>):</p>
      <pre><code class="language-kuroba">ivar name = "Rex";
ivar rank = 1;
ivar card = { name, rank, active: TRUE, };
card.delete("active");</code></pre>
      <p><strong>Challenge:</strong> Write <code>normalizeScores(ivar scores, ivar owner)</code> that:</p>
      <ul>
        <li>Sorts <code>scores</code> in place, removes the lowest element with <code>.shift()</code>, and splices <code>100</code> at index <code>0</code> with <code>.splice(0, 0, 100)</code>.</li>
        <li>Builds a Table <code>report</code> using shorthand <code>{ owner, scores, temp: TRUE }</code>, deletes <code>"temp"</code> via <code>report.delete("temp")</code>, and returns <code>report</code>.</li>
      </ul>
    `,
    starter: `~~ Implement normalizeScores(scores, owner) using sort, shift, splice, shorthand & delete\n`,
    hint: 'Call scores.sort(); scores.shift(); scores.splice(0, 0, 100); then ivar report = { owner, scores, temp: TRUE }; report.delete("temp"); return report;',
    solution: `function normalizeScores(ivar scores, ivar owner) then
    scores.sort();
    scores.shift();
    scores.splice(0, 0, 100);
    ivar report = { owner, scores, temp: TRUE };
    report.delete("temp");
    return report;
end
`,
    checks: [
      { label: 'Uses .sort(), .shift(), .splice(), and .delete()', type: 'code', pattern: /\.sort\s*\([\s\S]*\.splice\s*\([\s\S]*\.delete\s*\(/ },
      { label: 'Returns normalized report Table with 2 keys', type: 'krb', script: 'ivar r = normalizeScores([30, 10, 20], "Kuro");\nif (r.owner == "Kuro" && r.scores.count() == 3 && r.scores[0] == 100 && r.scores[1] == 20 && r.scores[2] == 30 && r.keys().count() == 2) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 58,
    chapter: 4,
    isBoss: false,
    title: 'Destructuring Lists, Tables & Instances',
    summary: 'Unpack elements and properties cleanly using [...], {...}, wildcard ~, as renaming, defaults, and ..rest.',
    body: `
      <p>Destructuring declarations unpack Lists, Tables, and class instances in one statement (supporting <code>ivar</code>, <code>iconst</code>, and <code>isealed</code>):</p>
      <pre><code class="language-kuroba">ivar [~, second, ..tail] = [10, 20, 30, 40];
ivar { name as heroName, hp = 100, pos as [x, y] } = player;</code></pre>
      <p><strong>Challenge:</strong></p>
      <ul>
        <li>From <code>ivar nums = [10, 20, 30, 40];</code>, destructure <code>[~, second, ..rest]</code>.</li>
        <li>From <code>ivar user = {"name": "Kuro", "pos": [3, 7]};</code>, destructure <code>{ name as alias, role = "player", pos as [px, py] }</code>.</li>
      </ul>
    `,
    starter: `ivar nums = [10, 20, 30, 40];\nivar user = {"name": "Kuro", "pos": [3, 7]};\n\n~~ Destructure nums into second and rest\n\n~~ Destructure user with as, default, and nested [px, py]\n`,
    hint: 'Use ivar [~, second, ..rest] = nums; and ivar { name as alias, role = "player", pos as [px, py] } = user;.',
    solution: `ivar nums = [10, 20, 30, 40];
ivar user = {"name": "Kuro", "pos": [3, 7]};

ivar [~, second, ..rest] = nums;
ivar { name as alias, role = "player", pos as [px, py] } = user;
`,
    checks: [
      { label: 'Uses ~, ..rest, and as in destructuring', type: 'code', pattern: /\[~,\s*\w+,\s*\.\.\w+\][\s\S]*\bas\b/ },
      { label: 'List destructuring yields second=20 and rest.count()==2', type: 'krb', expr: 'second == 20 && rest.count() == 2 && rest[0] == 30' },
      { label: 'Nested table destructuring yields alias, role, px, py', type: 'krb', expr: 'alias == "Kuro" && role == "player" && px == 3 && py == 7' }
    ]
  },

  {
    id: 25,
    chapter: 4,
    isBoss: false,
    title: 'Unified Iteration (for ... in)',
    summary: 'Traverse indexed lists and key-value tables cleanly with 1-variable and 2-variable for-in loops.',
    body: `
      <p><code>for (... in ...)</code> works uniformly across lists and tables:</p>
      <pre><code class="language-kuroba">for (ivar idx, val in myList) then ... end
for (ivar key, val in myTable) then ... end</code></pre>
      <p><strong>Challenge:</strong> Declare <code>stock = { potion: 4, elixir: 0, arrow: 20, brokenShard: 3, map: 0 }</code> and <code>unitPrices = { potion: 25, elixir: 100, arrow: 2, map: 15 }</code>. Iterate over <code>stock</code> using a key-value <code>for ... in</code> loop to compute:</p>
      <ul>
        <li><code>inventoryValue</code>: total gold value (<code>qty * price</code>, treating missing price entries as <code>0</code>).</li>
        <li><code>outOfStockCount</code>: how many entries in <code>stock</code> have quantity <code>0</code>.</li>
      </ul>
    `,
    starter: `~~ Declare stock and unitPrices tables\n\n~~ Iterate stock to compute inventoryValue and outOfStockCount\n`,
    hint: 'Loop for (ivar item, qty in stock) then: count qty == 0, and check !(unitPrices[item] is NULL) before multiplying qty * unitPrices[item].',
    solution: `ivar stock = { potion: 4, elixir: 0, arrow: 20, brokenShard: 3, map: 0 };
ivar unitPrices = { potion: 25, elixir: 100, arrow: 2, map: 15 };

ivar inventoryValue = 0;
ivar outOfStockCount = 0;

for (ivar item, qty in stock) then
    if (qty == 0) then
        outOfStockCount++;
    end
    if (!(unitPrices[item] is NULL)) then
        inventoryValue += qty * unitPrices[item];
    end
end
`,
    checks: [
      { label: 'Uses a key-value for (... in ...) loop', type: 'code', pattern: /\bfor\s*\([^)]*,[^)]*\bin\b/ },
      { label: 'inventoryValue == 140 and outOfStockCount == 2', type: 'krb', expr: 'inventoryValue == 140 && outOfStockCount == 2' }
    ]
  },

  {
    id: 26,
    chapter: 4,
    isBoss: false,
    title: 'Nested Structures & In-Place Reversal',
    summary: 'Reverse a list in place with <-> and update deeply nested matrix/table cells.',
    body: `
      <p>Chained subscripts like <code>grid[r][c]</code> or <code>squad[i].stats.atk</code> can be read and mutated directly. When swapping indexed slots with <code>&lt;-&gt;</code>, use simple index variables like <code>arr[left] &lt;-&gt; arr[right];</code>:</p>
      <pre><code class="language-kuroba">ivar i = 0;
ivar j = 2;
row[i] &lt;-&gt; row[j];</code></pre>
      <p><strong>Challenge:</strong></p>
      <ul>
        <li>Create a 3x3 matrix <code>board = [[1, 0, 1], [0, 0, 0], [1, 0, 1]]</code> and mutate its center cell to <code>9</code>.</li>
        <li>Write <code>reverseInPlace(ivar list)</code> reversing any <code>List</code> in place using <code>&lt;-&gt;</code> (returning the same list instance).</li>
      </ul>
    `,
    starter: `~~ Declare 3x3 board & update center cell\n\n~~ Implement reverseInPlace(list) using <-> swaps\n`,
    hint: 'Use two pointers left = 0 and right = list.count() - 1; while left < right, swap list[left] <-> list[right], then advance both pointers.',
    solution: `ivar board = [
    [1, 0, 1],
    [0, 0, 0],
    [1, 0, 1]
];
board[1][1] = 9;

function reverseInPlace(ivar list) then
    ivar left = 0;
    ivar right = list.count() - 1;
    while (left < right) then
        list[left] <-> list[right];
        left++;
        right--;
    end
    return list;
end
`,
    checks: [
      { label: 'Uses <-> to swap list elements in place', type: 'code', pattern: /<->/ },
      { label: 'board center cell is 9', type: 'krb', expr: 'board[1][1] == 9 && board[0][0] == 1' },
      { label: 'reverseInPlace mutates the same List instance accurately', type: 'krb', script: 'ivar origList = [10, 20, 30, 40, 50];\nivar ret = reverseInPlace(origList);\nif (ret == origList && origList[0] == 50 && origList[1] == 40 && origList[4] == 10) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 27,
    chapter: 4,
    isBoss: true,
    title: 'Matchmaking Queue & Squad Ranking',
    summary: 'Boss Challenge: Pull players from a FIFO queue, compute squad scores, and rank squads descending.',
    body: `
      <p><strong>Boss Scenario:</strong> Six players wait in a FIFO matchmaking queue <code>lobby</code>: <code>Kenji (1200)</code>, <code>Aoi (1350)</code>, <code>Ren (1600)</code>, <code>Sora (1500)</code>, <code>Mika (1100)</code>, <code>Taro (1750)</code> (each entry as <code>{ name, mmr }</code>):</p>
      <ol>
        <li>Drain <code>lobby</code> two players at a time into <code>teams</code>, pushing <code>{ label: ~"{p1.name}&amp;{p2.name}", rating: p1.mmr + p2.mmr }</code>.</li>
        <li>Sort <code>teams</code> in <strong>descending</strong> order of <code>rating</code> in place using <code>&lt;-&gt;</code> (remember to store index variables like <code>ivar next = j + 1;</code> before indexing inside <code>&lt;-&gt;</code>).</li>
        <li>Print the #1 ranked duo's <code>label</code>.</li>
      </ol>
    `,
    starter: `~~ Declare FIFO lobby queue with the 6 players\n\n~~ Pair players into teams\n\n~~ Sort teams descending by rating using <-> & print leader\n`,
    hint: 'While lobby.count() >= 2, pop two players and push their duo table into teams. Then sort teams descending with nested loops and teams[j] <-> teams[next].',
    solution: `ivar~Queue lobby = [
    { name: "Kenji", mmr: 1200 },
    { name: "Aoi",   mmr: 1350 },
    { name: "Ren",   mmr: 1600 },
    { name: "Sora",  mmr: 1500 },
    { name: "Mika",  mmr: 1100 },
    { name: "Taro",  mmr: 1750 }
];

ivar teams = [];
while (lobby.count() >= 2) then
    ivar p1 = lobby.pop();
    ivar p2 = lobby.pop();
    teams.push({
        label: ~"{p1.name}&{p2.name}",
        rating: p1.mmr + p2.mmr
    });
end

for (ivar i = 0; i < teams.count(); i++) then
    for (ivar j = 0; j < teams.count() - 1; j++) then
        ivar next = j + 1;
        if (teams[j].rating < teams[next].rating) then
            teams[j] <-> teams[next];
        end
    end
end

pasteLn(teams[0].label);
`,
    checks: [
      { label: 'lobby was drained completely and 3 teams were formed', type: 'krb', expr: 'lobby.count() == 0 && teams.count() == 3' },
      { label: 'teams are sorted descending: Ren&Sora (3100), Mika&Taro (2850), Kenji&Aoi (2550)', type: 'krb', expr: 'teams[0].rating == 3100 && teams[1].rating == 2850 && teams[2].rating == 2550' },
      { label: 'Prints the #1 ranked duo "Ren&Sora"', type: 'stdout', exact: 'Ren&Sora' }
    ]
  }
];


/* ============================================================================
   Kuroba Interactive Learning Manual — Part 2 (Chapters 5–8, Lessons 28–52)
   ============================================================================ */

const PART2 = [
  {
    id: 28,
    chapter: 5,
    isBoss: false,
    title: 'Fault Recovery with try / catch',
    summary: 'Keep batch pipelines alive when individual records trigger runtime faults.',
    body: `
      <p>Runtime errors in Kuroba can be intercepted with <code>try ... catch (ivar err) then ... end</code>, where <code>err</code> is a <code>Table</code> containing <code>eName</code> (error class) and <code>eContext</code> (diagnostic message):</p>
      <pre><code class="language-kuroba">try
    ivar v = myList[999];
catch (ivar err) then
    pasteLn(~"Caught {err.eName}"); ~~ Caught IndexError
end</code></pre>
      <p><strong>Challenge:</strong> Declare an empty list <code>faultLog</code> and write <code>batchAverage(ivar batches)</code> where each element is <code>{ sum, count }</code>. Sum <code>b.sum / b.count</code> across all valid batches; whenever a batch divides by zero, catch the error, push <code>err.eName</code> onto <code>faultLog</code>, and keep going! Run it on <code>[{ sum: 100, count: 4 }, { sum: 50, count: 0 }, { sum: 90, count: 3 }, { sum: 10, count: 0 }]</code> into <code>totalAvg</code>.</p>
    `,
    starter: `~~ Fault log list\n\n~~ Implement batchAverage(batches)\n\n~~ Compute totalAvg on the 4 sample batches\n`,
    hint: 'Put try / catch INSIDE the loop over batches so a failing item does not abort the remaining items.',
    solution: `ivar faultLog = [];

function batchAverage(ivar batches) then
    ivar acc = 0;
    for (ivar b in batches) then
        try
            acc += b.sum / b.count;
        catch (ivar err) then
            faultLog.push(err.eName);
        end
    end
    return acc;
end

ivar totalAvg = batchAverage([
    { sum: 100, count: 4 },
    { sum: 50,  count: 0 },
    { sum: 90,  count: 3 },
    { sum: 10,  count: 0 }
]);
`,
    checks: [
      { label: 'totalAvg sums valid batches (25 + 30 = 55)', type: 'krb', expr: 'totalAvg == 55' },
      { label: 'faultLog recorded both "MathError" faults', type: 'krb', expr: 'faultLog.count() == 2 && faultLog[0] == "MathError" && faultLog[1] == "MathError"' }
    ]
  },

  {
    id: 29,
    chapter: 5,
    isBoss: false,
    title: 'Guaranteed Cleanup with finally',
    summary: 'Ensure mutexes and counters are always restored even when an operation crashes.',
    body: `
      <p>A <code>finally</code> block executes whether the <code>try</code> body finishes normally or throws an exception:</p>
      <pre><code class="language-kuroba">try
    riskyCall();
catch (ivar e) then
    handle(e);
finally
    cleanup(); ~~ Always runs
end</code></pre>
      <p><strong>Challenge:</strong> Declare globals <code>mutexHeld = FALSE</code> and <code>completedRuns = 0</code>, and write <code>withLock(ivar divisor)</code> using <code>try / catch / finally</code>:</p>
      <ul>
        <li>Set <code>mutexHeld = TRUE</code> at entry, compute <code>120 / divisor</code> (returning <code>0</code> if an error is caught).</li>
        <li>In <code>finally</code>, always reset <code>mutexHeld = FALSE</code> and increment <code>completedRuns++</code>.</li>
        <li>Call <code>withLock(4)</code> and <code>withLock(0)</code> at the bottom of your script.</li>
      </ul>
    `,
    starter: `~~ Shared mutexHeld & completedRuns state\n\n~~ Implement withLock(divisor) with try / catch / finally\n\n~~ Run withLock(4) and withLock(0)\n`,
    hint: 'Store the result in a local variable inside try/catch, reset mutexHeld and increment completedRuns in finally, then return the result after end.',
    solution: `ivar mutexHeld = FALSE;
ivar completedRuns = 0;

function withLock(ivar divisor) then
    mutexHeld = TRUE;
    ivar res = 0;
    try
        res = 120 / divisor;
    catch (ivar err) then
        res = 0;
    finally
        mutexHeld = FALSE;
        completedRuns++;
    end
    return res;
end

withLock(4);
withLock(0);
`,
    checks: [
      { label: 'Uses try, catch, and finally', type: 'code', pattern: /\btry\b[\s\S]*\bcatch\b[\s\S]*\bfinally\b/ },
      { label: 'withLock(4) == 30, withLock(0) == 0, and mutexHeld is always released', type: 'krb', expr: 'mutexHeld == FALSE && completedRuns == 2 && withLock(6) == 20 && mutexHeld == FALSE && completedRuns == 3' }
    ]
  },

  {
    id: 30,
    chapter: 5,
    isBoss: false,
    title: 'Domain Validation with throw',
    summary: 'Reject invalid inputs with descriptive throw messages before state can be corrupted.',
    body: `
      <p><code>throw &lt;expr&gt;;</code> raises a user exception whose message lands in <code>err.eContext</code>:</p>
      <pre><code class="language-kuroba">if (port &lt; 1 || port &gt; 65535) then
    throw "Port out of range";
end</code></pre>
      <p><strong>Challenge:</strong> Implement <code>registerUser(ivar username, ivar age)</code>:</p>
      <ul>
        <li>If <code>username</code> is <code>NULL</code> or <code>""</code>, throw <code>"Missing username"</code>.</li>
        <li>If <code>age &lt; 13</code>, throw <code>"Underage"</code>.</li>
        <li>Otherwise return <code>{ user: username, age: age, verified: TRUE }</code>.</li>
      </ul>
    `,
    starter: `~~ Implement registerUser(username, age) with throw validation\n`,
    hint: 'Check (username is NULL) || username == "" first, then check age < 13.',
    solution: `function registerUser(ivar username, ivar age) then
    if ((username is NULL) || username == "") then
        throw "Missing username";
    end
    if (age < 13) then
        throw "Underage";
    end
    return { user: username, age: age, verified: TRUE };
end
`,
    checks: [
      { label: 'Valid inputs return { user, age, verified: TRUE }', type: 'krb', script: 'ivar u = registerUser("Kenji", 19);\nif ((u is Table) && u.user == "Kenji" && u.age == 19 && u.verified == TRUE) then pasteLn("__KRB_OK__"); end' },
      { label: 'Throws exact messages on NULL/empty username and age < 13', type: 'krb', script: 'ivar m1 = "";\nivar m2 = "";\nivar m3 = "";\ntry registerUser(NULL, 20); catch (ivar e) then m1 = e.eContext; end\ntry registerUser("", 20); catch (ivar e) then m2 = e.eContext; end\ntry registerUser("Aoi", 10); catch (ivar e) then m3 = e.eContext; end\nif (m1 == "Missing username" && m2 == "Missing username" && m3 == "Underage") then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 31,
    chapter: 5,
    isBoss: true,
    title: 'Atomic Escrow Vault',
    summary: 'Boss Challenge: Guard a sealed escrow balance with rollback safety and audit logging.',
    body: `
      <p><strong>Boss Scenario:</strong> Declare sealed <code>escrowVault = 1000</code> and empty list <code>txHistory</code>, then build <code>settleEscrow(ivar amount, ivar feeDivisor)</code>:</p>
      <ul>
        <li>Inside <code>try</code>: if <code>amount &lt;= 0</code> throw <code>"Invalid escrow"</code>; compute integer <code>fee = amount / feeDivisor</code>; if <code>amount + fee &gt; escrowVault</code> throw <code>"Escrow depleted"</code>.</li>
        <li>When valid, unlock and deduct <code>amount + fee</code> from <code>escrowVault</code>, and push <code>"OK"</code> to <code>txHistory</code>; on any error in <code>catch</code>, push <code>err.eName</code> to <code>txHistory</code> without altering <code>escrowVault</code>.</li>
        <li>In <code>finally</code>, always ensure <code>escrowVault</code> is locked.</li>
        <li>Execute four calls: <code>(200, 10)</code>, <code>(100, 0)</code>, <code>(900, 10)</code>, and <code>(-5, 2)</code>.</li>
      </ul>
    `,
    starter: `~~ Sealed escrowVault (1000) & txHistory list\n\n~~ Implement settleEscrow(amount, feeDivisor)\n\n~~ Execute the 4 test settlements\n`,
    hint: 'Compute fee and validate sufficiency BEFORE unlocking escrowVault, and call escrowVault.lock; inside finally.',
    solution: `isealed escrowVault = 1000;
ivar txHistory = [];

function settleEscrow(ivar amount, ivar feeDivisor) then
    try
        if (amount <= 0) then throw "Invalid escrow"; end
        ivar fee = amount / feeDivisor;
        ivar total = amount + fee;
        if (total > escrowVault) then throw "Escrow depleted"; end
        escrowVault.unlock;
        escrowVault = escrowVault - total;
        txHistory.push("OK");
    catch (ivar err) then
        txHistory.push(err.eName);
    finally
        escrowVault.lock;
    end
end

settleEscrow(200, 10);
settleEscrow(100, 0);
settleEscrow(900, 10);
settleEscrow(-5, 2);
`,
    checks: [
      { label: 'escrowVault equals 780 and remains sealed', type: 'krb', expr: 'escrowVault == 780 && (escrowVault is lock)' },
      { label: 'txHistory recorded ["OK", "MathError", "Exception", "Exception"]', type: 'krb', expr: 'txHistory.count() == 4 && txHistory[0] == "OK" && txHistory[1] == "MathError" && txHistory[2] == "Exception" && txHistory[3] == "Exception"' }
    ]
  },

  {
    id: 32,
    chapter: 6,
    isBoss: false,
    title: 'Typed Signatures & Default Arguments',
    summary: 'Design flexible functions with coerced parameters and sensible defaults.',
    body: `
      <p>Named functions use <code>function name(...) then ... end</code>. Parameters accept type contracts (<code>ivar~Int</code>) and optional literal defaults:</p>
      <pre><code class="language-kuroba">function padScore(ivar~String label, ivar~Int pts = 100) then
    return ~"{label}:{pts}";
end</code></pre>
      <p><strong>Challenge:</strong> Write <code>craftPotion(herb, potency, multiplier)</code>:</p>
      <ul>
        <li><code>herb</code> must be a <strong>non-nullable</strong> <code>String</code>.</li>
        <li><code>potency</code> and <code>multiplier</code> coerce inputs to <code>Int</code> and default to <code>25</code> and <code>1</code>.</li>
        <li>Return <code>~"{herb}+{potency * multiplier}"</code>.</li>
      </ul>
    `,
    starter: `~~ Define craftPotion with typed & default parameters\n`,
    hint: 'Use non-nullable ~(String) on the first parameter and ~Int with = defaults on the second and third.',
    solution: `function craftPotion(ivar~(String) herb, ivar~Int potency = 25, ivar~Int multiplier = 1) then
    return ~"{herb}+{potency * multiplier}";
end
`,
    checks: [
      { label: 'Supports 1, 2, or 3 arguments and coerces numeric strings', type: 'krb', expr: 'craftPotion("Mint") == "Mint+25" && craftPotion("Sage", 40) == "Sage+40" && craftPotion("Lotus", "15", "3") == "Lotus+45"' },
      { label: 'Rejects NULL for the non-nullable herb parameter', type: 'krb', script: 'ivar rejected = FALSE;\ntry craftPotion(NULL); catch (ivar e) then rejected = TRUE; end\nif (rejected) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 62,
    chapter: 6,
    isBoss: false,
    title: 'Dynamic Default Parameter Expressions',
    summary: 'Evaluate arbitrary default expressions—including negative numbers, floats, fresh collections, and earlier parameters.',
    body: `
      <p>Default parameters in Kuroba accept <strong>any expression</strong> (negative numbers, floats, fresh <code>[]</code>/<code>{}</code> per call, or expressions referencing earlier parameters). Passing <code>NULL</code> explicitly preserves <code>NULL</code>:</p>
      <pre><code class="language-kuroba">function spawn(ivar hp = 100, ivar shield = hp * 0.5, ivar bag = []) then
    bag.push("Potion");
    return { hp, shield, bag };
end</code></pre>
      <p><strong>Challenge:</strong> Write <code>createHero(ivar power = 10, ivar crit = power * 1.5, ivar loot = [])</code> that pushes <code>"Coin"</code> into <code>loot</code> and returns <code>{ power, crit, loot }</code>.</p>
    `,
    starter: `~~ Implement createHero(power = 10, crit = power * 1.5, loot = [])\n`,
    hint: 'Declare default expressions directly in the signature, call loot.push("Coin");, and return { power, crit, loot };.',
    solution: `function createHero(ivar power = 10, ivar crit = power * 1.5, ivar loot = []) then
    loot.push("Coin");
    return { power, crit, loot };
end
`,
    checks: [
      { label: 'Uses expression defaults referencing power and fresh []', type: 'code', pattern: /function\s+createHero\s*\([^)]*power\s*=\s*10[^)]*crit\s*=[^)]*loot\s*=\s*\[\s*\]/ },
      { label: 'Evaluates defaults fresh on every call without shared list mutation', type: 'krb', script: 'ivar h1 = createHero();\nivar h2 = createHero(20);\nif (h1.power == 10 && h1.crit == 15 && h1.loot.count() == 1 && h2.power == 20 && h2.crit == 30 && h2.loot.count() == 1) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 59,
    chapter: 6,
    isBoss: false,
    title: 'Multi-Return Functions (return a, b;)',
    summary: 'Return multiple comma-separated values from a function and unpack them directly into variables.',
    body: `
      <p>Functions (including <code>async function</code>) can return multiple values with <code>return a, b;</code>:</p>
      <ul>
        <li><code>ivar x, y = getPos();</code> unpacks each returned value in order.</li>
        <li><code>ivar first = getPos();</code> captures only the first value.</li>
        <li>Declaring more variables than returned values copies the last returned value (and emits a runtime warning).</li>
      </ul>
      <p><strong>Challenge:</strong></p>
      <ul>
        <li>Write <code>function divmod(ivar a, ivar b)</code> returning <code>a / b, a % b;</code>.</li>
        <li>Unpack <code>ivar q, r = divmod(17, 5);</code> and capture <code>ivar onlyQ = divmod(17, 5);</code>.</li>
      </ul>
    `,
    starter: `~~ Define divmod(a, b) returning quotient and remainder\n\n~~ Unpack q, r and capture onlyQ\n`,
    hint: 'Use return a / b, a % b; inside divmod, then ivar q, r = divmod(17, 5);.',
    solution: `function divmod(ivar a, ivar b) then
    return a / b, a % b;
end

ivar q, r = divmod(17, 5);
ivar onlyQ = divmod(17, 5);
`,
    checks: [
      { label: 'Uses multi-value return with comma', type: 'code', pattern: /\breturn\b[^;]+,[^;]+;/ },
      { label: 'q == 3, r == 2, and onlyQ == 3', type: 'krb', expr: 'q == 3 && r == 2 && onlyQ == 3' }
    ]
  },

  {
    id: 33,
    chapter: 6,
    isBoss: false,
    title: 'Tilde Lambdas & Lexical Closures',
    summary: 'Build stateful function factories using anonymous function ~(...) closures.',
    body: `
      <p>Anonymous lambdas use <code>function ~(...) then ... end</code> and capture surrounding local variables in a private closure environment:</p>
      <pre><code class="language-kuroba">function makeScaler(ivar k) then
    return function ~(ivar x) then return x * k; end;
end</code></pre>
      <p><strong>Challenge:</strong> Write <code>makeRateLimiter(ivar maxCalls)</code> returning a 0-argument lambda that returns <code>TRUE</code> for its first <code>maxCalls</code> invocations and <code>FALSE</code> thereafter, with isolated state per limiter.</p>
    `,
    starter: `~~ Implement makeRateLimiter(maxCalls) returning a stateful closure\n`,
    hint: 'Keep a local remaining counter inside makeRateLimiter; inside the returned lambda, decrement it while > 0.',
    solution: `function makeRateLimiter(ivar maxCalls) then
    ivar remaining = maxCalls;
    return function ~() then
        if (remaining > 0) then
            remaining--;
            return TRUE;
        end
        return FALSE;
    end;
end
`,
    checks: [
      { label: 'Uses tilde lambda syntax', type: 'code', pattern: /function\s*~/ },
      { label: 'Enforces independent call quotas per closure instance', type: 'krb', script: 'ivar lim2 = makeRateLimiter(2);\nivar lim1 = makeRateLimiter(1);\nif (lim2() == TRUE && lim2() == TRUE && lim2() == FALSE && lim1() == TRUE && lim1() == FALSE) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 34,
    chapter: 6,
    isBoss: false,
    title: 'First-Class Function Coercion',
    summary: 'Normalize mixed static values and dynamic callbacks into uniform 0-arg callable providers.',
    body: `
      <p>When a value is assigned to <code>ivar~Function</code> (or cast with <code>[Function]expr</code>), existing functions stay as-is while any non-function value is automatically wrapped into a <strong>0-argument getter function</strong> returning that value!</p>
      <pre><code class="language-kuroba">ivar~Function src = 500; ~~ Becomes function ~() -> 500
pasteLn(src());          ~~ 500</code></pre>
      <p><strong>Challenge:</strong> Write <code>readConfig(source, fallback)</code> where both parameters accept <em>either</em> a 0-arg function OR a raw value (with <code>fallback</code> defaulting to <code>"DEFAULT"</code>). Invoke <code>source()</code>; if it returns <code>NULL</code>, return <code>fallback()</code> instead.</p>
    `,
    starter: `~~ Implement readConfig(source, fallback = "DEFAULT") using ~Function coercion\n`,
    hint: 'Annotate both parameters with ~Function so inside the function body both source() and fallback() are guaranteed callable.',
    solution: `function readConfig(ivar~Function source, ivar~Function fallback = "DEFAULT") then
    ivar val = source();
    if (val is NULL) then
        return fallback();
    end
    return val;
end
`,
    checks: [
      { label: 'Works seamlessly on raw literals, lambdas, and NULL fallbacks', type: 'krb', script: 'ivar dyn = function ~() then return "LIVE"; end;\nif (readConfig(8080) == 8080 && readConfig(dyn) == "LIVE" && readConfig(NULL) == "DEFAULT" && readConfig(NULL, 42) == 42) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 35,
    chapter: 6,
    isBoss: false,
    title: 'Null-Function Semantics',
    summary: 'Detect no-op callbacks cleanly using Kuroba\'s unified null-function rules.',
    body: `
      <p>Any <strong>0-argument</strong> function that returns no value (empty body, <code>return;</code>, <code>return NULL;</code>, or <code>ivar~Function cb = NULL;</code>) evaluates to <code>TRUE</code> on both <code>cb is NULL</code> and <code>cb == NULL</code>, while still satisfying <code>cb is Function</code>!</p>
      <pre><code class="language-kuroba">function emptyHook() then end
pasteLn(emptyHook is Function); ~~ TRUE
pasteLn(emptyHook is NULL);     ~~ TRUE</code></pre>
      <p><strong>Challenge:</strong> Write <code>countActiveHooks(ivar hooks)</code> taking a <code>List</code> of mixed values and returning how many entries are <strong>callable Functions that are NOT null-functions</strong>.</p>
    `,
    starter: `~~ Implement countActiveHooks(hooks)\n`,
    hint: 'For each item h in hooks, check both (h is Function) and !(h is NULL).',
    solution: `function countActiveHooks(ivar hooks) then
    ivar active = 0;
    for (ivar h in hooks) then
        if ((h is Function) && !(h is NULL)) then
            active++;
        end
    end
    return active;
end
`,
    checks: [
      { label: 'Distinguishes active callbacks from NULL, no-op 0-arg functions, and non-functions', type: 'krb', script: 'function noop1() then end\nfunction noop2() then return; end\nfunction withArg(ivar x) then end\nfunction withVal() then return 1; end\nivar list = [NULL, noop1, noop2, [Function]NULL, withArg, withVal, 99];\nif (countActiveHooks(list) == 2) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 36,
    chapter: 6,
    isBoss: false,
    title: 'Guarding Lambdas with iconst & isealed',
    summary: 'Protect critical function references from unauthorized replacement.',
    body: `
      <p>Named functions are always mutable (<code>function f()</code>), so when an API callback must be tamper-proof or require explicit authorization to change, bind a tilde lambda to <code>iconst</code> or <code>isealed</code>:</p>
      <pre><code class="language-kuroba">iconst~Function verifySig = function ~(ivar s) then return s != ""; end;
isealed~Function router = function ~() then return "v1"; end;</code></pre>
      <p><strong>Challenge:</strong> Declare two lambda bindings:</p>
      <ul>
        <li><code>coreChecksum</code>: an <strong>immutable</strong> lambda taking <code>(a, b)</code> and returning <code>a * 31 + b</code>.</li>
        <li><code>pricingRule</code>: a <strong>sealed</strong> lambda initially returning <code>p</code> unchanged, then authorized and rotated once so <code>pricingRule(p)</code> returns <code>p - 10</code> (ending sealed!).</li>
      </ul>
    `,
    starter: `~~ Immutable coreChecksum lambda\n\n~~ Sealed pricingRule lambda & authorized rotation\n`,
    hint: 'Use iconst~Function for coreChecksum and isealed~Function for pricingRule, then unlock pricingRule before replacing it.',
    solution: `iconst~Function coreChecksum = function ~(ivar a, ivar b) then
    return a * 31 + b;
end;

isealed~Function pricingRule = function ~(ivar p) then
    return p;
end;

pricingRule.unlock;
pricingRule = function ~(ivar p) then
    return p - 10;
end;
`,
    checks: [
      { label: 'coreChecksum is permanently locked and computes a * 31 + b', type: 'krb', script: 'ivar blocked = FALSE;\ntry coreChecksum = 0; catch (ivar e) then blocked = TRUE; end\nif (blocked && (coreChecksum is lock) && coreChecksum(2, 5) == 67) then pasteLn("__KRB_OK__"); end' },
      { label: 'pricingRule(50) == 40 and is sealed again', type: 'krb', expr: '(pricingRule is lock) && pricingRule(50) == 40' }
    ]
  },

  {
    id: 37,
    chapter: 6,
    isBoss: false,
    title: 'Runtime Interception (hook & orig)',
    summary: 'Wrap an existing function non-invasively to clamp inputs and audit results via orig(...).',
    body: `
      <p><code>hook target(...) then ... end</code> intercepts calls to an existing function without touching its source. Inside the hook body, <code>orig(...)</code> invokes the previous implementation:</p>
      <pre><code class="language-kuroba">hook sendPacket(ivar payload) then
    if (payload == "") then return FALSE; end
    return orig(payload);
end</code></pre>
      <p><strong>Challenge:</strong> First define a plain function <code>computeBonus(ivar level)</code> returning <code>level * 10</code>. Then attach a <code>hook</code> onto <code>computeBonus</code> that clamps <code>level</code> into <code>[0, 10]</code> before delegating to <code>orig(level)</code>, and adds a flat <code>+5</code> to the result!</p>
    `,
    starter: `~~ Base computeBonus(level) returning level * 10\n\n~~ Non-invasive hook clamping level into [0..10] and adding +5\n`,
    hint: 'Adjust level inside hook computeBonus(ivar level), then return orig(level) + 5;.',
    solution: `function computeBonus(ivar level) then
    return level * 10;
end

hook computeBonus(ivar level) then
    if (level < 0) then level = 0; end
    if (level > 10) then level = 10; end
    return orig(level) + 5;
end
`,
    checks: [
      { label: 'Defines computeBonus returning level * 10 and wraps it with hook + orig(...)', type: 'code', pattern: /return\s+level\s*\*\s*10\s*;[\s\S]*\bhook\s+computeBonus[\s\S]*\borig\s*\(/ },
      { label: 'Clamps inputs and adds +5: (-3 -> 5, 4 -> 45, 99 -> 105)', type: 'krb', expr: 'computeBonus(-3) == 5 && computeBonus(4) == 45 && computeBonus(99) == 105' }
    ]
  },

  {
    id: 38,
    chapter: 6,
    isBoss: false,
    title: 'Cooperative Concurrency (async, await, yield)',
    summary: 'Spawn concurrent fibers with async function, interleave execution with yield, and propagate errors with await.',
    body: `
      <p>Prefixing a function with <code>async</code> makes calling it return a <code>Task</code> scheduled on Kuroba's built-in cooperative event loop:</p>
      <ul>
        <li><code>yield;</code> pauses the current fiber and hands control to the next ready task.</li>
        <li><code>await task</code> waits for a <code>Task</code> to settle and returns its value — or re-throws its error directly into <code>try / catch</code>.</li>
      </ul>
      <pre><code class="language-kuroba">async function compute(ivar n) then
    yield;
    return n * 2;
end
ivar t = compute(21); ~~ t is Task
ivar res = await t;   ~~ 42</code></pre>
      <p><strong>Challenge:</strong></p>
      <ol>
        <li>Declare a global list <code>ivar~List trace = [];</code>.</li>
        <li>Write an <code>async function pulse(ivar tag)</code> that pushes <code>~"{tag}1"</code> into <code>trace</code>, calls <code>yield;</code>, pushes <code>~"{tag}2"</code> into <code>trace</code>, and returns <code>tag</code>.</li>
        <li>Write an <code>async function runPair()</code> that launches <code>pulse("A")</code> and <code>pulse("B")</code> concurrently, awaits both, and returns <code>~"{rA}+{rB}"</code>.</li>
      </ol>
    `,
    starter: `~~ Global trace list\n\n~~ async function pulse(tag)\n\n~~ async function runPair()\n`,
    hint: 'Start both tasks before awaiting them: ivar tA = pulse("A"); ivar tB = pulse("B"); then ivar rA = await tA; ivar rB = await tB;.',
    solution: `ivar~List trace = [];

async function pulse(ivar tag) then
    trace.push(~"{tag}1");
    yield;
    trace.push(~"{tag}2");
    return tag;
end

async function runPair() then
    ivar tA = pulse("A");
    ivar tB = pulse("B");
    ivar rA = await tA;
    ivar rB = await tB;
    return ~"{rA}+{rB}";
end
`,
    checks: [
      { label: 'Uses async function, yield, and await', type: 'code', pattern: /\basync\s+function\b[\s\S]*\byield\b[\s\S]*\bawait\b/ },
      { label: 'Interleaves A and B cooperatively into trace and returns "A+B"', type: 'krb', script: 'ivar out = await runPair();\nif (out == "A+B" && trace.count() == 4 && trace[0] == "A1" && trace[1] == "B1" && trace[2] == "A2" && trace[3] == "B2") then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 39,
    chapter: 6,
    isBoss: true,
    title: 'Authenticated Webhook Gateway',
    summary: 'Boss Challenge: Combine ~Function coercion, sealed lambdas, and runtime hooks.',
    body: `
      <p><strong>Boss Scenario:</strong> Build an API gateway pipeline:</p>
      <ol>
        <li>Declare <code>deniedCount = 0</code> and a coerced <code>Function</code> variable <code>secretProvider</code> initialized from <code>"KEY-9"</code>.</li>
        <li>Declare a sealed lambda <code>handleRequest(token, amount)</code> returning <code>amount * 2</code> if <code>token == secretProvider()</code>, or <code>-1</code> otherwise.</li>
        <li>Unlock <code>handleRequest</code> and attach a <code>hook</code> that delegates to <code>orig(token, amount)</code>, increments <code>deniedCount</code> whenever the result is <code>-1</code>, and returns the result (leaving <code>handleRequest</code> re-sealed!).</li>
      </ol>
    `,
    starter: `~~ Audit counter & coerced secretProvider\n\n~~ Sealed handleRequest lambda\n\n~~ Authorize & attach audit hook\n`,
    hint: 'Use ivar~Function for secretProvider, isealed~Function for handleRequest, then unlock handleRequest right before hooking it.',
    solution: `ivar deniedCount = 0;
ivar~Function secretProvider = "KEY-9";

isealed~Function handleRequest = function ~(ivar token, ivar amount) then
    if (token == secretProvider()) then
        return amount * 2;
    end
    return -1;
end;

handleRequest.unlock;
hook handleRequest(ivar token, ivar amount) then
    ivar res = orig(token, amount);
    if (res == -1) then
        deniedCount++;
    end
    return res;
end
`,
    checks: [
      { label: 'secretProvider is a 0-arg Function returning "KEY-9"', type: 'krb', expr: '(secretProvider is Function) && secretProvider() == "KEY-9"' },
      { label: 'handleRequest is re-sealed after hooking', type: 'krb', expr: 'handleRequest is lock' },
      { label: 'Processes valid tokens and increments deniedCount on bad tokens', type: 'krb', script: 'ivar r1 = handleRequest("KEY-9", 25);\nivar r2 = handleRequest("WRONG", 25);\nivar r3 = handleRequest("BAD", 10);\nif (r1 == 50 && r2 == -1 && r3 == -1 && deniedCount == 2) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 40,
    chapter: 7,
    isBoss: false,
    title: 'Classes & C#-Style Constructors',
    summary: 'Model stateful objects with typed fields, this references, and new-free instantiation.',
    body: `
      <p>A class constructor has the exact same name as its class and is called directly without <code>new</code>:</p>
      <pre><code class="language-kuroba">class Timer then
    public ivar~Int remaining = 0;
    function Timer(ivar~Int sec) then
        this.remaining = sec;
    end
end
ivar t = Timer(60);</code></pre>
      <p><strong>Challenge:</strong> Implement <code>class Wallet</code>:</p>
      <ul>
        <li>Typed public fields <code>owner</code> (<code>String</code>) and <code>credits</code> (<code>Int</code>) initialized by constructor <code>Wallet(owner, credits)</code>.</li>
        <li>Method <code>transferTo(otherWallet, amount)</code>: if <code>amount &gt; 0 &amp;&amp; this.credits &gt;= amount</code>, move <code>amount</code> to <code>otherWallet.credits</code> and return <code>TRUE</code>; otherwise leave balances unchanged and return <code>FALSE</code>.</li>
      </ul>
    `,
    starter: `~~ Implement class Wallet(owner, credits) & transferTo method\n`,
    hint: 'Inside transferTo, mutate both this.credits -= amount and otherWallet.credits += amount when valid.',
    solution: `class Wallet then
    public ivar~String owner = "";
    public ivar~Int credits = 0;

    function Wallet(ivar~String owner, ivar~Int credits) then
        this.owner = owner;
        this.credits = credits;
    end

    function transferTo(ivar otherWallet, ivar~Int amount) then
        if (amount > 0 && this.credits >= amount) then
            this.credits -= amount;
            otherWallet.credits += amount;
            return TRUE;
        end
        return FALSE;
    end
end
`,
    checks: [
      { label: 'Transfers valid amounts and rejects overdrafts or non-positive amounts', type: 'krb', script: 'ivar w1 = Wallet("Kenji", "100");\nivar w2 = Wallet("Aoi", 30);\nivar ok1 = w1.transferTo(w2, 40);\nivar ok2 = w1.transferTo(w2, 999);\nivar ok3 = w1.transferTo(w2, -5);\nif ((w1 is Wallet) && ok1 == TRUE && ok2 == FALSE && ok3 == FALSE && w1.credits == 60 && w2.credits == 70) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 41,
    chapter: 7,
    isBoss: false,
    title: 'Visibility & Inheritance Boundaries',
    summary: 'Choose between public, protected, private, isolated, and exclusive to enforce exact access contracts.',
    body: `
      <p>Each visibility modifier controls <strong>who can read/write</strong> AND <strong>whether subclasses inherit the field</strong>:</p>
      <ul>
        <li><code>public</code>: External + subclasses.</li>
        <li><code>protected</code>: Hidden externally, inherited &amp; readable in subclasses.</li>
        <li><code>private</code>: Readable only inside the declaring class itself.</li>
        <li><code>isolated</code>: Private AND omitted from child instances.</li>
        <li><code>exclusive</code>: Public on instances of the declaring class, but omitted from child instances.</li>
      </ul>
      <p><strong>Challenge:</strong> Build <code>class Account</code> and subclass <code>class VipAccount from Account</code>:</p>
      <ul>
        <li><code>Account</code> has <code>id = "ACC-1"</code> (accessible externally), <code>tierMultiplier = 3</code> (hidden externally, readable by subclasses), <code>_masterSalt = "s3cr3t"</code> (strictly private to <code>Account</code>), and method <code>checkSalt(s)</code> returning <code>s == this._masterSalt</code>.</li>
        <li><code>VipAccount</code> adds method <code>calcBonus(pts)</code> returning <code>pts * this.tierMultiplier</code>.</li>
      </ul>
    `,
    starter: `~~ Define class Account with public, protected, and private fields\n\n~~ Define subclass VipAccount from Account\n`,
    hint: 'Use public for id, protected for tierMultiplier, and private for _masterSalt.',
    solution: `class Account then
    public ivar id = "ACC-1";
    protected ivar tierMultiplier = 3;
    private ivar _masterSalt = "s3cr3t";

    function checkSalt(ivar s) then
        return s == this._masterSalt;
    end
end

class VipAccount from Account then
    function calcBonus(ivar pts) then
        return pts * this.tierMultiplier;
    end
end
`,
    checks: [
      { label: 'id is public and VipAccount.calcBonus(10) == 30 via protected tierMultiplier', type: 'krb', script: 'ivar v = VipAccount();\nif (v.id == "ACC-1" && v.calcBonus(10) == 30 && v.checkSalt("s3cr3t") == TRUE) then pasteLn("__KRB_OK__"); end' },
      { label: 'External access to tierMultiplier and _masterSalt is rejected', type: 'krb', script: 'ivar v = VipAccount();\nivar b1 = FALSE;\nivar b2 = FALSE;\ntry ivar x = v.tierMultiplier; catch (ivar e) then b1 = TRUE; end\ntry ivar y = v._masterSalt; catch (ivar e) then b2 = TRUE; end\nif (b1 && b2) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 42,
    chapter: 7,
    isBoss: false,
    title: 'Shared Class State & Factories',
    summary: 'Track global instance registries and static helpers on the class itself with shared.',
    body: `
      <p><code>shared</code> members live on the class object (<code>ClassName.member</code>) instead of per-instance tables:</p>
      <pre><code class="language-kuroba">class Ticket then
    shared ivar nextNum = 100;
end</code></pre>
      <p><strong>Challenge:</strong> Implement <code>class ConnectionPool</code>:</p>
      <ul>
        <li><code>shared ivar~Int activeCount = 0;</code> and <code>shared iconst~Int MAX_POOL = 2;</code>.</li>
        <li>Constructor <code>ConnectionPool()</code>: if <code>activeCount &gt;= MAX_POOL</code> throw <code>"Pool exhausted"</code>; otherwise increment <code>activeCount</code> and set <code>this.open = TRUE</code>.</li>
        <li>Method <code>close()</code>: if <code>this.open</code> is true, set <code>this.open = FALSE</code> and decrement <code>activeCount</code> (double-closing must be a safe no-op!).</li>
      </ul>
    `,
    starter: `~~ Implement class ConnectionPool with shared pool cap & idempotent close()\n`,
    hint: 'Guard close() with if (this.open) then ... end so calling close() twice does not decrement activeCount twice.',
    solution: `class ConnectionPool then
    shared ivar~Int activeCount = 0;
    shared iconst~Int MAX_POOL = 2;
    public ivar~Bool open = FALSE;

    function ConnectionPool() then
        if (ConnectionPool.activeCount >= ConnectionPool.MAX_POOL) then
            throw "Pool exhausted";
        end
        ConnectionPool.activeCount += 1;
        this.open = TRUE;
    end

    function close() then
        if (this.open) then
            this.open = FALSE;
            ConnectionPool.activeCount -= 1;
        end
    end
end
`,
    checks: [
      { label: 'Allows 2 active connections and throws "Pool exhausted" on a 3rd', type: 'krb', script: 'ivar c1 = ConnectionPool();\nivar c2 = ConnectionPool();\nivar threw = FALSE;\ntry ConnectionPool(); catch (ivar e) then threw = (e.eContext == "Pool exhausted"); end\nc1.close();\nc1.close();\nivar c3 = ConnectionPool();\nif (threw && ConnectionPool.activeCount == 2 && c3.open == TRUE) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 43,
    chapter: 7,
    isBoss: false,
    title: 'Computed & Validated Properties (get / set)',
    summary: 'Expose clean property syntax backed by private invariants and derived calculations.',
    body: `
      <p><code>get name then ... end</code> and <code>set name(ivar v) then ... end</code> let callers read/write <code>obj.name</code> while executing custom logic under the hood:</p>
      <pre><code class="language-kuroba">class Circle then
    public ivar r = 5;
    get diameter then return this.r * 2; end
end</code></pre>
      <p><strong>Challenge:</strong> Implement <code>class HealthBar(maxHp)</code> backed by private <code>_hp</code> and public <code>maxHp</code> (both initialized to <code>maxHp</code>):</p>
      <ul>
        <li><code>get hp</code> returns <code>this._hp</code>; <code>set hp(v)</code> clamps <code>v</code> into <code>[0, this.maxHp]</code>.</li>
        <li>Read-only computed getter <code>isDead</code> returns <code>TRUE</code> when <code>this._hp == 0</code>, else <code>FALSE</code>.</li>
      </ul>
    `,
    starter: `~~ Implement class HealthBar(maxHp) with hp get/set & isDead getter\n`,
    hint: 'Clamp v against 0 and this.maxHp inside set hp(ivar~Int v), and add get isDead then return this._hp == 0; end.',
    solution: `class HealthBar then
    private ivar~Int _hp = 100;
    public ivar~Int maxHp = 100;

    function HealthBar(ivar~Int maxHp) then
        this.maxHp = maxHp;
        this._hp = maxHp;
    end

    get hp then
        return this._hp;
    end

    set hp(ivar~Int v) then
        if (v < 0) then v = 0; end
        if (v > this.maxHp) then v = this.maxHp; end
        this._hp = v;
    end

    get isDead then
        return this._hp == 0;
    end
end
`,
    checks: [
      { label: 'Clamps hp into [0, maxHp] and updates computed isDead getter', type: 'krb', script: 'ivar b = HealthBar(80);\nb.hp = 150;\nivar hi = b.hp;\nivar alive = !b.isDead;\nb.hp = -20;\nif (hi == 80 && alive && b.hp == 0 && b.isDead == TRUE) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 44,
    chapter: 7,
    isBoss: false,
    title: 'Inheritance & Polymorphic Dispatch',
    summary: 'Chain superclass constructors with base(...) and override methods cleanly across subclasses.',
    body: `
      <p>Subclasses declare <code>class Sub from Super then</code>, initialize inherited state via <code>base(...)</code>, and override methods while still matching <code>instance is Super</code>.</p>
      <p><strong>Challenge:</strong> Define base class <code>Employee(name, basePay)</code> whose <code>monthlyPay()</code> returns <code>this.basePay</code>, and subclass <code>Engineer from Employee</code>:</p>
      <ul>
        <li>Constructor <code>Engineer(name, basePay, commits)</code> chaining <code>base(name, basePay)</code> and storing <code>this.commits = commits</code>.</li>
        <li>Override <code>monthlyPay()</code> to return <code>this.basePay + this.commits * 50</code>.</li>
      </ul>
    `,
    starter: `~~ Base class Employee(name, basePay)\n\n~~ Subclass Engineer from Employee\n`,
    hint: 'Call base(name, basePay); inside function Engineer(...) and override function monthlyPay().',
    solution: `class Employee then
    public ivar name = "";
    public ivar~Int basePay = 0;

    function Employee(ivar name, ivar~Int basePay) then
        this.name = name;
        this.basePay = basePay;
    end

    function monthlyPay() then
        return this.basePay;
    end
end

class Engineer from Employee then
    public ivar~Int commits = 0;

    function Engineer(ivar name, ivar~Int basePay, ivar~Int commits) then
        base(name, basePay);
        this.commits = commits;
    end

    function monthlyPay() then
        return this.basePay + this.commits * 50;
    end
end
`,
    checks: [
      { label: 'Engineer instance satisfies both is Engineer and is Employee', type: 'krb', script: 'ivar dev = Engineer("Ren", 3000, 12);\nif ((dev is Engineer) && (dev is Employee) && dev.name == "Ren" && dev.monthlyPay() == 3600) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 45,
    chapter: 7,
    isBoss: false,
    title: 'Interfaces & State Enumerations',
    summary: 'Combine 0-indexed enum state machines with polymorphic interface contracts.',
    body: `
      <p><code>enum</code> creates an immutable 0-indexed set of named states, and <code>interface</code> + <code>as</code> tags classes with verifiable behavioral contracts:</p>
      <pre><code class="language-kuroba">enum Phase then WARMUP, LIVE, ENDED end ~~ 0, 1, 2
interface IPlugin then function run(); end
class Logger as IPlugin then ... end</code></pre>
      <p><strong>Challenge:</strong></p>
      <ul>
        <li>Declare <code>enum OrderState then PENDING, PAID, SHIPPED end</code>.</li>
        <li>Declare <code>interface IBillable then function totalCents(); end</code>.</li>
        <li>Implement <code>class Order as IBillable</code> starting in <code>OrderState.PENDING</code>, constructor <code>Order(cents)</code>, <code>totalCents()</code> returning the amount, and <code>advance()</code> moving <code>PENDING &rarr; PAID &rarr; SHIPPED</code> (capping at <code>SHIPPED</code>).</li>
      </ul>
    `,
    starter: `~~ OrderState enum\n\n~~ IBillable interface\n\n~~ Order class implementing IBillable\n`,
    hint: 'Since enum values are 0, 1, 2, advance() can increment this.state while this.state < OrderState.SHIPPED.',
    solution: `enum OrderState then
    PENDING,
    PAID,
    SHIPPED
end

interface IBillable then
    function totalCents();
end

class Order as IBillable then
    public ivar state = OrderState.PENDING;
    public ivar~Int cents = 0;

    function Order(ivar~Int cents) then
        this.cents = cents;
    end

    function totalCents() then
        return this.cents;
    end

    function advance() then
        if (this.state < OrderState.SHIPPED) then
            this.state += 1;
        end
        return this.state;
    end
end
`,
    checks: [
      { label: 'OrderState members are 0, 1, 2 and match is OrderState', type: 'krb', expr: 'OrderState.PENDING == 0 && OrderState.SHIPPED == 2 && (OrderState.PAID is OrderState)' },
      { label: 'Order satisfies is IBillable and transitions PENDING -> PAID -> SHIPPED -> SHIPPED', type: 'krb', script: 'ivar ord = Order(2500);\nivar s0 = ord.state;\nivar s1 = ord.advance();\nivar s2 = ord.advance();\nivar s3 = ord.advance();\nif ((ord is IBillable) && ord.totalCents() == 2500 && s0 == 0 && s1 == 1 && s2 == 2 && s3 == 2) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 46,
    chapter: 7,
    isBoss: false,
    title: 'toString() & Operator Overloading',
    summary: 'Give custom value objects native arithmetic, comparison, and string formatting semantics.',
    body: `
      <p>Classes can overload <code>operator +</code>, <code>-</code>, <code>*</code>, <code>/</code>, <code>%</code>, <code>==</code>, <code>&lt;</code>, <code>&gt;</code>, unary <code>operator -()</code>, and <code>function toString()</code>:</p>
      <pre><code class="language-kuroba">class Meter then
    public ivar~Int m = 0;
    function Meter(ivar~Int m) then this.m = m; end
    operator +(ivar o) then return Meter(this.m + o.m); end
    operator &lt;(ivar o) then return this.m &lt; o.m; end
    function toString() then return ~"{this.m}m"; end
end</code></pre>
      <p><strong>Challenge:</strong> Implement <code>class Money(cents)</code> representing currency in integer cents:</p>
      <ul>
        <li>Overload <code>+</code> and <code>-</code> (between two <code>Money</code> objects), <code>*</code> (multiplying <code>Money * Int</code>), <code>==</code>, and <code>&lt;</code>.</li>
        <li>Implement <code>toString()</code> formatting <code>250</code> as <code>"$2.50"</code> and <code>1005</code> as <code>"$10.05"</code> (zero-pad single-digit cents!).</li>
      </ul>
    `,
    starter: `~~ Implement class Money(cents) with +, -, *, ==, < and zero-padded toString()\n`,
    hint: 'Compute dollars = this.cents / 100 and rem = this.cents % 100; if rem < 10 format with a leading 0 before rem.',
    solution: `class Money then
    public ivar~Int cents = 0;

    function Money(ivar~Int cents) then
        this.cents = cents;
    end

    operator +(ivar o) then return Money(this.cents + o.cents); end
    operator -(ivar o) then return Money(this.cents - o.cents); end
    operator *(ivar factor) then return Money(this.cents * factor); end
    operator ==(ivar o) then return this.cents == o.cents; end
    operator <(ivar o) then return this.cents < o.cents; end

    function toString() then
        ivar d = this.cents / 100;
        ivar c = this.cents % 100;
        if (c < 10) then
            return ~"\${d}.0{c}";
        end
        return ~"\${d}.{c}";
    end
end
`,
    checks: [
      { label: 'Supports +, -, *, +=, ==, !=, <, >= across Money instances', type: 'krb', script: 'ivar a = Money(250);\na += Money(150);\nivar b = a * 2 - Money(95);\nif (b == Money(705) && b != a && a < b && b >= Money(705)) then pasteLn("__KRB_OK__"); end' },
      { label: 'toString() zero-pads single-digit cents ($10.05) and formats double-digit cents ($2.50)', type: 'krb', expr: '([String]Money(1005)) == "$10.05" && ([String]Money(250)) == "$2.50"' }
    ]
  },

  {
    id: 47,
    chapter: 7,
    isBoss: true,
    title: 'Combat Shielding & Vector Telemetry',
    summary: 'Boss Challenge: Unite inheritance, interfaces, operator overloading, accessors, and class method hooks.',
    body: `
      <p><strong>Boss Scenario:</strong> Build an arena combat unit system from scratch:</p>
      <ol>
        <li><code>class Vec2(x, y)</code> with <code>operator +</code>, <code>operator ==</code>, and <code>toString()</code> returning <code>~"({this.x},{this.y})"</code>.</li>
        <li><code>interface ITargetable then function hit(ivar~Int dmg); end</code>.</li>
        <li><code>class Unit as ITargetable</code> with public <code>pos</code>, protected <code>_hp</code>, getter <code>get hp</code>, <code>move(deltaVec)</code> adding <code>deltaVec</code> to <code>this.pos</code>, and <code>hit(dmg)</code> subtracting <code>dmg</code> (clamped at <code>0</code>) and returning <code>this._hp</code>.</li>
        <li>Subclass <code>Mech from Unit</code> with constructor <code>Mech(startPos, hp)</code> and <code>toString()</code> returning <code>~"Mech@{this.pos}[{this.hp}]"</code>.</li>
        <li>Attach <code>hook Mech.hit(dmg)</code> absorbing <code>10</code> flat armor damage (minimum <code>0</code>) before calling <code>orig(...)</code>.</li>
      </ol>
    `,
    starter: `~~ Vec2 value class\n\n~~ ITargetable interface\n\n~~ Unit base class & Mech subclass\n\n~~ Armor absorption hook on Mech.hit\n`,
    hint: 'Ensure Mech inherits from Unit, overrides toString(), and hook Mech.hit reduces dmg by 10 (clamped >= 0) before calling orig(reduced).',
    solution: `class Vec2 then
    public ivar~Int x = 0;
    public ivar~Int y = 0;
    function Vec2(ivar~Int x, ivar~Int y) then
        this.x = x;
        this.y = y;
    end
    operator +(ivar o) then return Vec2(this.x + o.x, this.y + o.y); end
    operator ==(ivar o) then return this.x == o.x && this.y == o.y; end
    function toString() then return ~"({this.x},{this.y})"; end
end

interface ITargetable then
    function hit(ivar~Int dmg);
end

class Unit as ITargetable then
    public ivar pos = NULL;
    protected ivar~Int _hp = 100;

    get hp then return this._hp; end

    function move(ivar deltaVec) then
        this.pos += deltaVec;
    end

    function hit(ivar~Int dmg) then
        this._hp -= dmg;
        if (this._hp < 0) then this._hp = 0; end
        return this._hp;
    end
end

class Mech from Unit then
    function Mech(ivar startPos, ivar~Int hp) then
        this.pos = startPos;
        this._hp = hp;
    end

    function toString() then
        return ~"Mech@{this.pos}[{this.hp}]";
    end
end

hook Mech.hit(ivar~Int dmg) then
    ivar reduced = dmg - 10;
    if (reduced < 0) then reduced = 0; end
    return orig(reduced);
end
`,
    checks: [
      { label: 'Mech satisfies is Mech, is Unit, and is ITargetable', type: 'krb', script: 'ivar m = Mech(Vec2(1, 2), 100);\nif ((m is Mech) && (m is Unit) && (m is ITargetable)) then pasteLn("__KRB_OK__"); end' },
      { label: 'Movement uses Vec2 operator+, armor hook absorbs 10 dmg, and toString() formats state', type: 'krb', script: 'ivar m = Mech(Vec2(2, 3), 50);\nm.move(Vec2(4, -1));\nm.hit(25);\nm.hit(5);\nif (m.pos == Vec2(6, 2) && m.hp == 35 && ([String]m) == "Mech@(6,2)[35]") then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 48,
    chapter: 8,
    isBoss: false,
    title: 'Namespaces & Selective Submodule Imports (import)',
    summary: 'Define namespaces with submodules and import root code plus selected submodules cleanly into scope.',
    body: `
      <p>Use <code>import Pkg;</code> to bind a module's root members and all its submodules directly into scope, or <code>import Pkg ~Sub;</code> / <code>import Pkg ~(Sub1, Sub2);</code> to bind root members plus only the selected submodules:</p>
      <pre><code class="language-kuroba">import Std ~Math;
import Std ~(Path, Json);</code></pre>
      <p><strong>Challenge:</strong> Import <code>Math</code> from <code>Std</code> and <code>Path</code> from <code>Std</code>. Define a <code>namespace BillingMod</code> with <code>iconst tax = 15;</code> and <code>function roundCents(ivar v)</code> returning <code>Math.round(v)</code>, plus a submodule <code>namespace BillingMod ~Check</code> with <code>function isCsv(ivar f)</code> returning <code>Path.extname(f) == ".csv"</code>. Run <code>import BillingMod ~Check;</code>, then compute <code>finalBill = roundCents(Math.sqrt(200) * 10) + tax + [Int](Check.isCsv("report.csv"))</code> (<code>157</code>).</p>
    `,
    starter: `~~ Import Math & Path\n\n~~ Define namespace BillingMod and submodule BillingMod ~Check\n\n~~ Import BillingMod ~Check and compute finalBill\n`,
    hint: 'Define namespace BillingMod then ... end and namespace BillingMod ~Check then ... end, then import BillingMod ~Check; (exposes root tax/roundCents + Check).',
    solution: `import Std ~Math;
import Std ~Path;

namespace BillingMod then
    iconst tax = 15;
    function roundCents(ivar v) then
        return Math.round(v);
    end
end

namespace BillingMod ~Check then
    function isCsv(ivar f) then
        return Path.extname(f) == ".csv";
    end
end

import BillingMod ~Check;

ivar finalBill = roundCents(Math.sqrt(200) * 10) + tax + [Int](Check.isCsv("report.csv"));
`,
    checks: [
      { label: 'Uses selective submodule import on BillingMod', type: 'code', pattern: /\bimport\s+BillingMod\s*~\s*(?:Check|\(\s*Check\s*\))/ },
      { label: 'finalBill computes 141 + 15 + 1 = 157', type: 'krb', expr: 'finalBill == 157' }
    ]
  },

  {
    id: 49,
    chapter: 8,
    isBoss: false,
    title: 'Numerical & Text Pipelines (Std.Math, Std.String)',
    summary: 'Combine Math geometry/clamping with String parsing and normalization.',
    body: `
      <p><code>Std.Math</code> provides <code>abs</code>, <code>min</code>, <code>max</code>, <code>clamp</code>, <code>floor</code>, <code>ceil</code>, <code>round</code>, <code>sqrt</code>, <code>lerp</code>, and <code>dist</code>. <code>Std.String</code> provides <code>trim</code>, <code>upper</code>, <code>lower</code>, <code>split</code>, <code>join</code>, <code>replace</code>, <code>contains</code>, <code>startsWith</code>, <code>endsWith</code>, <code>count</code>, and <code>slice</code>.</p>
      <p><strong>Challenge:</strong> Import <code>Math</code> and <code>String</code> from <code>Std</code>, and write <code>normalizeSlug(ivar rawTitle, ivar~Int maxLen)</code>:</p>
      <ol>
        <li>Trim outer whitespace, convert to lowercase, and replace spaces with hyphens <code>"-"</code>.</li>
        <li>Clamp <code>maxLen</code> into <code>[4, 32]</code> via <code>Math.clamp</code>; if the slug is longer than that limit, truncate it with <code>String.slice</code>.</li>
      </ol>
    `,
    starter: `~~ Import Math & String from Std\n\n~~ Implement normalizeSlug(rawTitle, maxLen)\n`,
    hint: 'Chain String.trim -> String.lower -> String.replace(..., " ", "-"), clamp maxLen between 4 and 32, and slice if String.count(s) > limit.',
    solution: `import Std ~(Math, String);

function normalizeSlug(ivar rawTitle, ivar~Int maxLen) then
    ivar s = String.replace(String.lower(String.trim(rawTitle)), " ", "-");
    ivar limit = Math.clamp(maxLen, 4, 32);
    if (String.count(s) > limit) then
        s = String.slice(s, 0, limit);
    end
    return s;
end
`,
    checks: [
      { label: 'Normalizes and slices to clamped length ("tour-of-kuroba")', type: 'krb', expr: 'normalizeSlug("  Tour Of Kuroba Engine  ", 14) == "tour-of-kuroba"' },
      { label: 'Clamps tiny maxLen up to 4 and leaves short slugs intact', type: 'krb', expr: 'normalizeSlug("  Hi World  ", 1) == "hi-w" && normalizeSlug("  Kuroba  ", 20) == "kuroba"' }
    ]
  },

  {
    id: 50,
    chapter: 8,
    isBoss: false,
    title: 'File Rotation & Timestamps (Std.IO, Std.Time)',
    summary: 'Persist formatted logs to the filesystem, read them back, and clean up empty archives.',
    body: `
      <p><code>Std.IO.File</code> gives synchronous file persistence (<code>paste</code>, <code>pasteLn</code>, <code>append</code>, <code>copy</code>, <code>exists</code>, <code>kill</code>), and <code>Std.Time.format(ms)</code> formats milliseconds as <code>"MM:SS"</code>.</p>
      <p><strong>Challenge:</strong> Import <code>Time</code>, <code>IO</code>, and <code>String</code> from <code>Std</code>, and write <code>archiveEvents(ivar path, ivar events)</code> where each element of <code>events</code> is <code>{ ms, tag }</code>:</p>
      <ul>
        <li>If <code>events.count() == 0</code>, delete <code>path</code> with <code>IO.File.kill</code> and return <code>""</code>.</li>
        <li>Otherwise write entries formatted as <code>"[MM:SS] TAG"</code> (with <code>tag</code> uppercased), joined by <code>" | "</code>, to <code>path</code> and return the string read back via <code>IO.File.copy(path)</code>.</li>
      </ul>
    `,
    starter: `~~ Import Time, IO & String from Std\n\n~~ Implement archiveEvents(path, events)\n`,
    hint: 'Handle events.count() == 0 first with IO.File.kill(path); otherwise build a list of "[MM:SS] TAG" entries, join with " | ", persist via IO.File.paste, and return IO.File.copy(path).',
    solution: `import Std ~(Time, IO, String);

function archiveEvents(ivar path, ivar events) then
    if (events.count() == 0) then
        IO.File.kill(path);
        return "";
    end
    ivar lines = [];
    for (ivar ev in events) then
        lines.push(~"[{Time.format(ev.ms)}] {String.upper(ev.tag)}");
    end
    IO.File.paste(path, String.join(lines, " | "));
    return IO.File.copy(path);
end
`,
    checks: [
      { label: 'Writes formatted log entries to disk and cleans up when called with empty events', type: 'krb', script: 'ivar txt = archiveEvents("tmp_ev.log", [{ ms: 65000, tag: "boot" }, { ms: 130000, tag: "ready" }]);\nivar existed = IO.File.exists("tmp_ev.log");\nivar cleared = archiveEvents("tmp_ev.log", []);\nivar gone = !IO.File.exists("tmp_ev.log");\nif (existed && txt == "[01:05] BOOT | [02:10] READY" && cleared == "" && gone) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 63,
    chapter: 8,
    isBoss: false,
    title: 'Directories, Durations & Text Helpers',
    summary: 'Manage directories with Std.IO.Dir, convert durations with Std.Time.convert, and format with Std.String.',
    body: `
      <p><code>Std.IO</code> is split into <code>Std.IO.File</code> (<code>copy</code>, <code>paste</code>, <code>stat</code>, <code>rename</code>, <code>kill</code>) and <code>Std.IO.Dir</code> (<code>create</code>, <code>list</code>, <code>exists</code>).</p>
      <p><code>Std.Time</code> converts human durations (<code>"ms"</code>, <code>"s"</code>, <code>"m"</code>, <code>"h"</code>, <code>"d"</code>, <code>"w"</code>, <code>"y"</code>, or compound <code>"1h30m"</code>) via <code>Time.toSeconds</code> / <code>Time.toMs</code>, and <code>Std.String</code> provides <code>padStart</code>, <code>padEnd</code>, and <code>isBlank</code>.</p>
      <p><strong>Challenge:</strong> Import <code>File</code> &amp; <code>Dir</code> from <code>Std.IO</code>, plus <code>Time</code> &amp; <code>String</code> from <code>Std</code>. Write <code>formatSession(ivar id, ivar ttl)</code> that:</p>
      <ul>
        <li>Returns <code>"INVALID"</code> if <code>String.isBlank(ttl)</code> is <code>TRUE</code>.</li>
        <li>Pads <code>[String]id</code> to width <code>4</code> with <code>"0"</code> via <code>String.padStart</code> and converts <code>ttl</code> to seconds via <code>Time.toSeconds(ttl)</code>.</li>
        <li>Returns <code>~"{paddedId}:{[Int]secs}s"</code> (e.g. <code>formatSession(7, "1h30m")</code> &rarr; <code>"0007:5400s"</code>).</li>
      </ul>
    `,
    starter: `import Std.IO ~(File, Dir);\nimport Std ~(Time, String);\n\n~~ Implement formatSession(id, ttl)\n`,
    hint: 'Check if (String.isBlank(ttl)) return "INVALID"; then pad [String]id with String.padStart([String]id, 4, "0") and convert ttl with Time.toSeconds(ttl).',
    solution: `import Std.IO ~(File, Dir);
import Std ~(Time, String);

function formatSession(ivar id, ivar ttl) then
    if (String.isBlank(ttl)) return "INVALID";
    ivar padded = String.padStart([String]id, 4, "0");
    ivar secs = [Int]Time.toSeconds(ttl);
    return ~"{padded}:{secs}s";
end
`,
    checks: [
      { label: 'Uses String.isBlank, String.padStart, and Time.toSeconds', type: 'code', pattern: /String\.isBlank[\s\S]*String\.padStart[\s\S]*Time\.toSeconds/ },
      { label: 'Formats sessions and rejects blank TTLs', type: 'krb', expr: 'formatSession(7, "1h30m") == "0007:5400s" && formatSession(42, "5m") == "0042:300s" && formatSession(1, "   ") == "INVALID"' }
    ]
  },

  {
    id: 64,
    chapter: 8,
    isBoss: false,
    title: 'Native .kdat Persistence (Std.Data.Kdat)',
    summary: 'Save and load structured data with Kuroba native CRC32 binary .kdat files and instant line-1 metadata.',
    body: `
      <p><code>Std.Data.Kdat</code> is Kuroba's native zero-dependency data format supporting both compact <strong>CRC32 binary</strong> (<code>Kdat.write</code>) and human-readable text (<code>Kdat.writeTxt</code>) under one <code>.kdat</code> extension.</p>
      <p>You can attach line-1 metadata and inspect it instantly via <code>Kdat.meta(path)</code> without parsing the body:</p>
      <pre><code class="language-kuroba">import Std.Data ~Kdat;
Kdat.write("save.kdat", { level: 12, gold: 450 }, "v1:hero");
ivar header = Kdat.meta("save.kdat"); ~~ "v1:hero"
ivar data   = Kdat.read("save.kdat"); ~~ auto-detects bin/txt + verifies CRC32</code></pre>
      <p><strong>Challenge:</strong> Import <code>Kdat</code> from <code>Std.Data</code> and write <code>saveAndInspect(ivar path, ivar payload, ivar tag)</code> that writes <code>payload</code> with metadata <code>tag</code> via <code>Kdat.write</code>, then returns <code>{ meta: Kdat.meta(path), data: Kdat.read(path) }</code>.</p>
    `,
    starter: `import Std.Data ~Kdat;\n\n~~ Implement saveAndInspect(path, payload, tag)\n`,
    hint: 'Call Kdat.write(path, payload, tag); then return { meta: Kdat.meta(path), data: Kdat.read(path) };.',
    solution: `import Std.Data ~Kdat;

function saveAndInspect(ivar path, ivar payload, ivar tag) then
    Kdat.write(path, payload, tag);
    return {
        meta: Kdat.meta(path),
        data: Kdat.read(path)
    };
end
`,
    checks: [
      { label: 'Uses Kdat.write, Kdat.meta, and Kdat.read', type: 'code', pattern: /Kdat\.write[\s\S]*Kdat\.meta[\s\S]*Kdat\.read/ },
      { label: 'Round-trips binary CRC32 .kdat and extracts line-1 metadata', type: 'krb', script: 'ivar res = saveAndInspect("tmp_l64.kdat", { hp: 100, tags: ["vip", "og"] }, "slot=1");\nStd.IO.File.kill("tmp_l64.kdat");\nif (res.meta == "slot=1" && res.data.hp == 100 && res.data.tags.count() == 2) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 51,
    chapter: 8,
    isBoss: false,
    title: 'Seeded ProcGen & JSON Persistence (Std)',
    summary: 'Generate reproducible loot tables with Random.seed and round-trip state through Json.',
    body: `
      <p><code>Std.Random</code> decouples deterministic game randomness from <code>Math</code>, while <code>Std.Data.Json</code> parses, validates, formats, and persists structured data:</p>
      <pre><code class="language-kuroba">import Std ~Random;
import Std.Data ~Json;
Random.seed(99);
Json.isValid("{\"ok\":true}"); ~~ TRUE</code></pre>
      <p><strong>Challenge:</strong> Import <code>Random</code> from <code>Std</code> and <code>Json</code> from <code>Std.Data</code>, and write <code>loadOrGenerateLoot(ivar rawJson, ivar seedVal)</code>:</p>
      <ul>
        <li>If <code>rawJson</code> is non-null and valid JSON (<code>Json.isValid</code>), return <code>Json.parse(rawJson)</code>.</li>
        <li>Otherwise seed the PRNG with <code>seedVal</code>, shuffle <code>["Ruby", "Sapphire", "Emerald", "Topaz"]</code> in place, roll <code>gold = Random.int(50, 150)</code>, and return <code>Json.stringify({ gold: gold, firstGem: deck[0] })</code>.</li>
      </ul>
    `,
    starter: `~~ Import Random from Std and Json from Std.Data\n\n~~ Implement loadOrGenerateLoot(rawJson, seedVal)\n`,
    hint: 'Test !(rawJson is NULL) && Json.isValid(rawJson) first; otherwise seed, shuffle the 4-gem list, roll gold, and stringify.',
    solution: `import Std ~Random;
import Std.Data ~Json;

function loadOrGenerateLoot(ivar rawJson, ivar seedVal) then
    if (!(rawJson is NULL) && Json.isValid(rawJson)) then
        return Json.parse(rawJson);
    end
    Random.seed(seedVal);
    ivar deck = ["Ruby", "Sapphire", "Emerald", "Topaz"];
    Random.shuffle(deck);
    ivar gold = Random.int(50, 150);
    return Json.stringify({ gold: gold, firstGem: deck[0] });
end
`,
    checks: [
      { label: 'Parses valid JSON into a Table and falls back on invalid/NULL JSON', type: 'krb', script: 'ivar validRaw = Json.stringify({ gold: 999, firstGem: "Diamond" });\nivar parsed = loadOrGenerateLoot(validRaw, 1);\nivar genA = loadOrGenerateLoot("{broken_json", 77);\nivar genB = loadOrGenerateLoot(NULL, 77);\nivar back = Json.parse(genA);\nif ((parsed is Table) && parsed.gold == 999 && (genA is String) && genA == genB && back.gold >= 50 && back.gold <= 150) then pasteLn("__KRB_OK__"); end' }
    ]
  },

  {
    id: 52,
    chapter: 8,
    isBoss: true,
    title: 'Grand Finale: The Raven\'s Dungeon Engine',
    summary: 'Final Boss (52/52): Architect a complete saveable RPG inventory engine from specification!',
    body: `
      <p><strong>Final Boss Specification:</strong> Combine OOP, operator overloading, sealed security, exceptions, and standard libraries into a working save engine:</p>
      <ol>
        <li>Declare sealed global <code>lastVaultDigest = "NONE"</code> and import <code>Path</code> from <code>Std</code> and <code>Json</code> from <code>Std.Data</code>.</li>
        <li><strong>Value Class <code>Shard(element, power)</code></strong>:
          <ul>
            <li>Typed fields <code>element</code> (<code>String</code>) and <code>power</code> (<code>Int</code>).</li>
            <li><code>operator +</code>: same-element fusion adds a <strong>+10 synergy bonus</strong> (<code>Shard(this.element, this.power + other.power + 10)</code>); distinct elements combine as <code>Shard(~"{this.element}/{other.element}", this.power + other.power)</code>.</li>
            <li><code>operator ==</code> comparing both fields, and <code>toString()</code> returning <code>~"{this.element}:{this.power}"</code>.</li>
          </ul>
        </li>
        <li><strong>Vault Export <code>exportVault(rawPath, shards, bonusFn = 0)</code></strong>:
          <ul>
            <li>If <code>shards</code> is empty, throw <code>"Empty vault"</code>.</li>
            <li>Fuse all shards left-to-right with <code>+</code>, then add <code>bonusFn()</code> (accepting either a number or a 0-arg function via <code>~Function</code>!) to <code>fused.power</code>.</li>
            <li>Extract the filename via <code>Path.basename(rawPath)</code>, store <code>[String]fused</code> into <code>lastVaultDigest</code> (re-sealed!), persist <code>{ core: lastVaultDigest, power: fused.power }</code> with <code>Json.write</code>, and return <code>Json.read(fileName)</code>.</li>
          </ul>
        </li>
      </ol>
    `,
    starter: `~~ Imports & sealed lastVaultDigest\n\n~~ Shard value class\n\n~~ exportVault(rawPath, shards, bonusFn = 0)\n`,
    hint: 'Start fused = shards[0] and loop 1..shards.count()-1 doing fused = fused + shards[i]. Annotate bonusFn as ivar~Function bonusFn = 0 so bonusFn() works uniformly, and unlock lastVaultDigest before writing.',
    solution: `import Std ~Path;
import Std.Data ~Json;

isealed lastVaultDigest = "NONE";

class Shard then
    public ivar~String element = "";
    public ivar~Int power = 0;

    function Shard(ivar~String element, ivar~Int power) then
        this.element = element;
        this.power = power;
    end

    operator +(ivar other) then
        if (this.element == other.element) then
            return Shard(this.element, this.power + other.power + 10);
        end
        return Shard(~"{this.element}/{other.element}", this.power + other.power);
    end

    operator ==(ivar other) then
        return this.element == other.element && this.power == other.power;
    end

    function toString() then
        return ~"{this.element}:{this.power}";
    end
end

function exportVault(ivar rawPath, ivar shards, ivar~Function bonusFn = 0) then
    if (shards.count() == 0) then
        throw "Empty vault";
    end
    ivar fused = shards[0];
    for (ivar i = 1; i < shards.count(); i++) then
        fused = fused + shards[i];
    end
    fused.power += bonusFn();

    ivar fileName = Path.basename(rawPath);
    lastVaultDigest.unlock;
    lastVaultDigest = [String]fused;
    Json.write(fileName, { core: lastVaultDigest, power: fused.power }, 2);
    return Json.read(fileName);
end
`,
    checks: [
      { label: 'Shard operator+ grants +10 same-element synergy and combines distinct elements', type: 'krb', expr: '(Shard("Fire", 20) + Shard("Fire", 15)) == Shard("Fire", 45) && (Shard("Fire", 45) + Shard("Ice", 10)) == Shard("Fire/Ice", 55)' },
      { label: 'exportVault throws "Empty vault" when given an empty list', type: 'krb', script: 'ivar msg = "";\ntry exportVault("/saves/a.json", []); catch (ivar e) then msg = e.eContext; end\nif (msg == "Empty vault") then pasteLn("__KRB_OK__"); end' },
      { label: 'Persists JSON, coerces bonusFn, and re-seals lastVaultDigest', type: 'krb', script: 'ivar saved = exportVault("/var/tmp/vault_final.json", [Shard("Void", 20), Shard("Void", 30), Shard("Star", 15)], 5);\nStd.IO.File.kill("vault_final.json");\nif ((saved is Table) && saved.power == 80 && saved.core == "Void/Star:80" && lastVaultDigest == "Void/Star:80" && (lastVaultDigest is lock)) then pasteLn("__KRB_OK__"); end' }
    ]
  }
];


export const LESSONS = PART1.concat(PART2);
