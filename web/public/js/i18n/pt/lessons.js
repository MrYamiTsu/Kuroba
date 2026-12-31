window.__krbI18nRegister('pt', 'lessons', {
  "chapters": {
    "1": {
      "title": "Variáveis, Constantes e Selamento",
      "shortTitle": "01 • Variáveis e Selamento"
    },
    "2": {
      "title": "Sistema de Tipos e Contratos em Tempo de Execução",
      "shortTitle": "02 • Tipos e Contratos"
    },
    "3": {
      "title": "Operadores e Controle de Fluxo",
      "shortTitle": "03 • Controle de Fluxo"
    },
    "4": {
      "title": "Coleções e Mutações Aninhadas",
      "shortTitle": "04 • Coleções"
    },
    "5": {
      "title": "Exceções e Tolerância a Falhas",
      "shortTitle": "05 • Exceções"
    },
    "6": {
      "title": "Funções, Closures e Hooks",
      "shortTitle": "06 • Funções e Hooks"
    },
    "7": {
      "title": "Programação Orientada a Objetos",
      "shortTitle": "07 • Classes e POO"
    },
    "8": {
      "title": "Módulos e Bibliotecas Padrão",
      "shortTitle": "08 • Módulos e Std"
    }
  },
  "lessons": {
    "1": {
      "title": "Saída no Console e Comentários de Pena",
      "summary": "Controle quebras de linha entre paste e pasteLn, e documente código com comentários ~~.",
      "body": "<p>Toda instrução em Kuroba termina com <code>;</code>. Duas instruções nativas escrevem na saída padrão:</p>\n      <ul>\n        <li><code>paste(val)</code> imprime sem adicionar quebra de linha, fazendo com que a próxima impressão continue na mesma linha.</li>\n        <li><code>pasteLn(val)</code> imprime e finaliza a linha com uma quebra de linha.</li>\n      </ul>\n      <p>Comentários de linha única começam com <code>~~</code>, e comentários de bloco multilinha usam <code>~~{{ ... }}</code>:</p>\n      <pre><code class=\"language-kuroba\">~~ Build one line from two calls:\npaste(\"Mode: \");\npasteLn(\"Turbo\"); ~~ Outputs \"Mode: Turbo\"</code></pre>\n      <p><strong>Desafio:</strong> Escreva um script que imprima <strong>duas linhas exatas</strong>:</p>\n      <pre><code>Booting: OK\nCore Online</code></pre>\n      <p><em>Restrição:</em> Monte a primeira linha usando tanto <code>paste(...)</code> quanto <code>pasteLn(...)</code>.</p>",
      "hint": "Imprima \"Booting: \" sem quebra de linha, finalize essa linha com \"OK\" e depois imprima \"Core Online\" em sua própria linha.",
      "checks": [
        "Combina paste(...) e pasteLn(...) no seu script",
        "A saída no console corresponde ao banner de inicialização de duas linhas"
      ]
    },
    "2": {
      "title": "Interpolação de Strings de Pena",
      "summary": "Formate expressões computadas diretamente dentro de strings sem concatenação manual.",
      "body": "<p>Prefixar um literal de string com <code>~</code> o transforma em um template interpolado onde qualquer expressão dentro de <code>{...}</code> é avaliada diretamente:</p>\n      <pre><code class=\"language-kuroba\">ivar item = \"Potion\";\nivar qty = 3;\nivar unitCost = 25;\npasteLn(~\"{qty}x {item} = {qty * unitCost}g\");\n~~ 3x Potion = 75g</code></pre>\n      <p><strong>Desafio:</strong> Declare <code>pilot = \"Raven\"</code>, <code>sector = 9</code>, <code>baseFuel = 90</code> e <code>reserveFuel = 45</code>. Usando interpolação de strings, construa uma variável chamada <code>beacon</code> exibindo o piloto, o setor e a porcentagem combinada de combustível:</p>\n      <pre><code>[Sector 9] Raven - Fuel: 135%</code></pre>\n      <p>Imprima <code>beacon</code> no console.</p>",
      "hint": "Você pode avaliar operações aritméticas diretamente dentro de {...} em um literal de string ~\"...\".",
      "checks": [
        "Usa interpolação de strings de pena",
        "Calcula a soma do combustível dinamicamente dentro de beacon",
        "Imprime a linha formatada de beacon"
      ]
    },
    "3": {
      "title": "Mutabilidade vs. Imutabilidade",
      "summary": "Escolha a palavra-chave de vinculação certa para valores que evoluem versus invariantes que nunca devem mudar.",
      "body": "<p>Kuroba separa estado mutável de invariantes fixas:</p>\n      <pre><code class=\"language-kuroba\">ivar hp = 100;       ~~ Mutable: can be reassigned\niconst MAX_HP = 100; ~~ Constant: locked forever</code></pre>\n      <p>Tentar modificar uma vinculação <code>iconst</code> dispara um <code>[TypeError]</code> imediato em tempo de execução.</p>\n      <p><strong>Desafio:</strong> Escreva um pequeno trecho de física atendendo a estas regras:</p>\n      <ul>\n        <li><code>GRAVITY</code> deve ser uma constante imutável igual a <code>10</code>.</li>\n        <li><code>velocity</code> deve ser uma variável mutável iniciando em <code>25</code> e depois aumentada pelo <strong>dobro</strong> de <code>GRAVITY</code> (chegando a <code>45</code>).</li>\n      </ul>",
      "hint": "Declare GRAVITY com iconst e velocity com ivar, depois atualize velocity somando GRAVITY * 2.",
      "checks": [
        "GRAVITY está travada como constante com valor 10",
        "velocity é mutável e atinge 45"
      ]
    },
    "4": {
      "title": "Declarações Paralelas e por Difusão",
      "summary": "Condense configurações verbosas de variáveis em declarações de múltiplos alvos e difusão de valores.",
      "body": "<p>Vários identificadores em uma única declaração podem receber valores correspondentes separados por vírgula ou compartilhar uma única expressão difundida:</p>\n      <pre><code class=\"language-kuroba\">ivar min, max = 1, 99;       ~~ Distinct values\nivar north, south, east = 0; ~~ Broadcasts 0 to all three</code></pre>\n      <p><strong>Desafio:</strong> Usando <strong>no máximo 2 instruções de declaração no total</strong> (um <code>ivar</code> e um <code>iconst</code>), declare:</p>\n      <ul>\n        <li>Variáveis mutáveis <code>cols</code> (<code>80</code>) e <code>rows</code> (<code>24</code>).</li>\n        <li>Constantes imutáveis <code>BORDER_TOP</code>, <code>BORDER_BOTTOM</code> e <code>BORDER_SIDE</code> todas iguais a <code>1</code>.</li>\n      </ul>",
      "hint": "Agrupe as duas dimensões mutáveis em uma instrução ivar e difunda 1 nas três constantes de borda iconst em uma segunda instrução.",
      "checks": [
        "Usa no máximo uma palavra-chave ivar e uma palavra-chave iconst",
        "cols == 80 e rows == 24 permanecem mutáveis",
        "Todas as três constantes de borda são iguais a 1 e estão travadas"
      ]
    },
    "5": {
      "title": "Estado Selado e Desbloqueio Único",
      "summary": "Modifique estado protegido com segurança por meio de janelas explícitas de desbloqueio e bloqueio manual.",
      "body": "<p>Uma variável <code>isealed</code> rejeita escritas até que você autorize uma única mutação com <code>unlock</code>. Assim que uma atribuição acontece, ela <strong>se sela novamente de forma automática</strong>:</p>\n      <pre><code class=\"language-kuroba\">isealed stage = 1;\nstage.unlock;\nstage = 2;    ~~ Succeeds, and 'stage' is immediately sealed again!\n\nstage.unlock;\nstage.lock;   ~~ Cancels an unlock manually without writing</code></pre>\n      <p><strong>Desafio:</strong> Implemente uma sequência de rotação de chaves:</p>\n      <ul>\n        <li>Declare as variáveis seladas <code>accessCode = 100</code> e <code>backupCode = 777</code>.</li>\n        <li>Rotacione <code>accessCode</code> duas vezes: primeiro para <code>200</code>, depois para <code>950</code>, garantindo que termine selada.</li>\n        <li>Desbloqueie <code>backupCode</code> e depois cancele o desbloqueio manualmente sem modificar seu valor, para que permaneça <code>777</code> e bloqueada.</li>\n      </ul>",
      "hint": "Lembre-se de que o resselamento automático é acionado após a primeira atribuição a accessCode, então uma segunda escrita precisa do seu próprio unlock. Use lock para cancelar um unlock não utilizado.",
      "checks": [
        "Usa unlock e lock manual",
        "accessCode atinge 950 e termina selada",
        "backupCode continua 777 e termina selada"
      ]
    },
    "6": {
      "title": "Trocas Atômicas e Higiene de Escopo",
      "summary": "Rotacione três variáveis usando trocas no local e elimine credenciais temporárias sensíveis da memória.",
      "body": "<p>O operador nativo de troca <code>&lt;-&gt;</code> permuta dois alvos de forma atômica sem alocar uma variável temporária, enquanto <code>kill</code> remove uma variável mutável do escopo por completo:</p>\n      <pre><code class=\"language-kuroba\">ivar x = 1;\nivar y = 2;\nx &lt;-&gt; y;\n\nivar otp = \"9912\";\nkill otp; ~~ Referencing 'otp' afterwards raises ReferenceError</code></pre>\n      <p><strong>Desafio:</strong> Comece declarando <code>gold = \"BronzeRunner\"</code>, <code>silver = \"GoldRunner\"</code>, <code>bronze = \"SilverRunner\"</code> e <code>leakedSession = \"SESSION_SECRET_99\"</code>. Depois, usando <strong>apenas trocas <code>&lt;-&gt;</code></strong> (sem reatribuições com <code>=</code> após a declaração!), coloque cada corredor em sua variável correspondente e destrua <code>leakedSession</code> do escopo.</p>",
      "hint": "Duas trocas bastam para rotacionar um ciclo de 3! Tente trocar gold com silver primeiro e observe o que silver e bronze passam a armazenar.",
      "checks": [
        "Usa trocas <-> para rotacionar o pódio",
        "Nenhuma reatribuição com = após as declarações ivar iniciais",
        "gold, silver e bronze armazenam seus corredores correspondentes",
        "leakedSession foi removida da memória"
      ]
    },
    "7": {
      "title": "Protocolo de Handshake da Eclusa",
      "summary": "Desafio Chefe: Orquestre constantes, estado selado da eclusa, destruição de credenciais e formatação de telemetria.",
      "body": "<p><strong>Cenário Chefe:</strong> Escreva a sequência de acoplamento da estação orbital <code>STATION_ID</code> (uma constante imutável igual a <code>\"ORB-4\"</code>):</p>\n      <ul>\n        <li>Declare duas travas invertidas: <code>innerClamp = \"DEPRESSURIZED\"</code> e <code>outerClamp = \"PRESSURIZED\"</code>, depois troque seus estados no local.</li>\n        <li>Declare a variável selada <code>airlockLog = \"IDLE\"</code>.</li>\n        <li>Calcule uma variável mutável temporária <code>handshakeKey = 320 + 84</code>, use-a para atualizar <code>airlockLog</code> para <code>\"ORB-4|PRESSURIZED|404\"</code> via interpolação e <strong>destrua</strong> <code>handshakeKey</code> da memória em seguida.</li>\n        <li>Imprima <code>airlockLog</code> no console.</li>\n      </ul>",
      "hint": "Declare STATION_ID como iconst, troque as travas com <->, desbloqueie airlockLog antes de escrever a string interpolada, execute kill em handshakeKey e chame pasteLn(airlockLog).",
      "checks": [
        "STATION_ID é uma constante imutável igual a \"ORB-4\"",
        "As travas foram trocadas no local",
        "airlockLog está resselada com a string formatada do handshake",
        "A variável temporária handshakeKey foi destruída",
        "O console imprime \"ORB-4|PRESSURIZED|404\""
      ]
    },
    "8": {
      "title": "Tipagem por Contrato e Coerção Automática",
      "summary": "Transforme entradas desordenadas de strings/números em variáveis fortemente tipadas que impõem seu tipo em reatribuições.",
      "body": "<p>Anexar <code>~Type</code> (<code>Int</code>, <code>Float</code>, <code>String</code>, <code>Bool</code>) a uma variável converte automaticamente os valores recebidos e mantém esse contrato ativo em toda atribuição futura:</p>\n      <pre><code class=\"language-kuroba\">ivar~Int retries = \"3\";    ~~ Stored as Int 3\nretries = 4.9;             ~~ Truncated to Int 4\nivar~Bool online = \"TRUE\"; ~~ Stored as Bool TRUE</code></pre>\n      <p><strong>Desafio:</strong> Comece com os valores brutos de configuração <code>rawPlayers = \"12\"</code>, <code>rawTick = \"62.5\"</code> e <code>rawRanked = 1</code>. Declare variáveis com contrato de tipo <code>maxPlayers</code> (<code>Int</code>), <code>tickRate</code> (<code>Float</code>) e <code>rankedMode</code> (<code>Bool</code>) inicializadas a partir dessas entradas brutas e depois aumente <code>maxPlayers</code> em <code>4</code>.</p>",
      "hint": "Anexe ~Int, ~Float e ~Bool ao declarar maxPlayers, tickRate e rankedMode a partir das variáveis brutas.",
      "checks": [
        "maxPlayers impõe um contrato Int em reatribuições futuras",
        "maxPlayers é igual a 16",
        "tickRate é Float 62.5 e rankedMode é Bool TRUE"
      ]
    },
    "9": {
      "title": "Contratos Estritos Não-Nuláveis",
      "summary": "Proteja variáveis críticas para que NULL seja rejeitado em tempo de execução em vez de se propagar silenciosamente.",
      "body": "<p>Uma variável tipada normal como <code>ivar~String host</code> ainda permite <code>NULL</code>. Envolver o tipo entre parênteses <code>~(Type)</code> impõe um <strong>contrato estrito não-nulável</strong>:</p>\n      <pre><code class=\"language-kuroba\">ivar~String optionalTag = NULL;  ~~ OK (nullable)\nivar~(String) primaryHost = \"db.local\";\n~~ primaryHost = NULL;           ~~ [TypeError]!</code></pre>\n      <p><strong>Desafio:</strong> Declare uma configuração de banco de dados com:</p>\n      <ul>\n        <li><code>dbHost</code> não-nulável igual a <code>\"127.0.0.1\"</code>.</li>\n        <li><code>dbPort</code> não-nulável coagido de <code>\"5432\"</code> para <code>Int</code>.</li>\n        <li>Variável <code>String</code> nulável <code>dbPassword</code> inicializada como <code>NULL</code>.</li>\n      </ul>",
      "hint": "Use ~(String) e ~(Int) para os dois parâmetros obrigatórios, e ~String nulável para dbPassword.",
      "checks": [
        "dbHost == \"127.0.0.1\", dbPort == 5432 (Int) e dbPassword é NULL",
        "Tanto dbHost quanto dbPort rejeitam atribuições NULL em tempo de execução"
      ]
    },
    "10": {
      "title": "Conversão de Prefixo Sob Demanda",
      "summary": "Converta operandos dentro de expressões aritméticas sem alterar as variáveis originais.",
      "body": "<p>Em Kuroba, se qualquer lado de <code>+</code> for uma <code>String</code>, <code>+</code> realiza concatenação de strings (<code>\"10\" + 5</code> &rarr; <code>\"105\"</code>). Para calcular numericamente sem modificar as variáveis de origem, converta expressões individuais com <code>[Type]</code>:</p>\n      <pre><code class=\"language-kuroba\">ivar a = \"8\";\nivar b = \"2.5\";\nivar prod = [Int]a * [Float]b; ~~ 20.0 (a is still \"8\")</code></pre>\n      <p><strong>Desafio:</strong> Declare três variáveis <code>String</code>: <code>subtotal = \"250\"</code>, <code>shipping = \"50\"</code> e <code>discount = \"12.5\"</code>. Usando conversões de prefixo dentro da expressão, calcule <code>grandTotal</code> como <code>subtotal + shipping - discount</code> (<code>Float</code> <code>287.5</code>) mantendo todas as três variáveis originais como <code>String</code>.</p>",
      "hint": "Converta cada variável String dentro da expressão para Float antes de somar e subtrair.",
      "checks": [
        "subtotal, shipping e discount permanecem Strings intactas",
        "grandTotal é Float 287.5"
      ]
    },
    "11": {
      "title": "Retipagem Dinâmica no Local",
      "summary": "Migre uma variável ativa de um contrato de tipo imposto para outro em pleno voo.",
      "body": "<p>E se uma variável começar como um código numérico e depois precisar se tornar um rótulo formatado? Prefixar o próprio alvo da atribuição altera o contrato da variável no local:</p>\n      <pre><code class=\"language-kuroba\">ivar~Int slot = 1;\n[String]slot = \"ARCHIVED\"; ~~ 'slot' now enforces ~String!</code></pre>\n      <p><strong>Desafio:</strong> Declare <code>signal</code> com um contrato <code>Int</code> inicializado em <code>404</code>. Dobre seu valor numérico (<code>808</code>) e depois faça a transição de <code>signal</code> no local para que seu contrato se torne <code>String</code> contendo <code>\"ERR-808\"</code>.</p>",
      "hint": "Dobre signal primeiro, depois prefixe o alvo da atribuição com [String] para que signal mude de ~Int para ~String.",
      "checks": [
        "signal agora é String \"ERR-808\"",
        "signal agora impõe um contrato String em atribuições subsequentes"
      ]
    },
    "12": {
      "title": "Introspecção em Tempo de Execução com is",
      "summary": "Inspecione tipos em tempo de execução, nulidade e estados de bloqueio de variáveis sem causar falhas.",
      "body": "<p>O operador <code>is</code> testa o tipo em tempo de execução de um valor ou o estado de bloqueio de uma variável, retornando <code>TRUE</code> ou <code>FALSE</code>:</p>\n      <pre><code class=\"language-kuroba\">pasteLn(3.14 is Float);    ~~ TRUE\npasteLn(NULL is NULL);     ~~ TRUE\npasteLn(MY_CONST is lock); ~~ TRUE</code></pre>\n      <p><strong>Desafio:</strong> Declare <code>latency = 14.2</code>, <code>fallbackIp = NULL</code>, a variável selada <code>API_SECRET = \"k9-secret\"</code> e a variável mutável <code>tempBuffer = 0</code>. Depois calcule um booleano <code>auditPassed</code> usando verificações <code>is</code> que validem todas as quatro condições de uma vez: <code>latency</code> é <code>Float</code>, <code>fallbackIp</code> é <code>NULL</code>, <code>API_SECRET</code> está bloqueada e <code>tempBuffer</code> está desbloqueada.</p>",
      "hint": "Combine as quatro expressões is (is Float, is NULL, is lock, is unlock) com &&.",
      "checks": [
        "Usa is Float, is NULL, is lock e is unlock",
        "API_SECRET está bloqueada e auditPassed é TRUE"
      ]
    },
    "13": {
      "title": "Validador da Caixa-Preta de Voo",
      "summary": "Desafio Chefe: Coaja telemetria bruta, imponha segurança não-nulável, retipe códigos de status e sele a caixa-preta.",
      "body": "<p><strong>Cenário Chefe:</strong> Processe telemetria bruta de aeronave do zero:</p>\n      <ul>\n        <li>Comece com as strings brutas <code>rawFlight = \"KR-77\"</code>, <code>rawAlt = \"10400\"</code> e <code>rawClimb = \"250.5\"</code>.</li>\n        <li>Crie uma string estrita <strong>não-nulável</strong> <code>flightCode</code> a partir de <code>rawFlight</code>.</li>\n        <li>Calcule uma variável tipada <code>Float</code> chamada <code>targetAltitude</code> igual à soma numérica de <code>rawAlt</code> e <code>rawClimb</code> (<code>10650.5</code>).</li>\n        <li>Inicie <code>statusReg</code> como um <code>Int</code> tipado igual a <code>1</code>; quando <code>targetAltitude &gt; 10000</code>, retipe <code>statusReg</code> no local para uma <code>String</code> contendo <code>\"CRUISE\"</code>.</li>\n        <li>Declare a variável selada <code>blackboxSeal = \"EMPTY\"</code>, atualize-a para <code>\"KR-77@10650.5:CRUISE\"</code> (terminando selada) e imprima-a.</li>\n      </ul>",
      "hint": "Imponha ~(String) em flightCode, converta rawAlt e rawClimb para Float, retipe statusReg com [String] e desbloqueie blackboxSeal antes de escrever.",
      "checks": [
        "flightCode é não-nulável e igual a \"KR-77\"",
        "targetAltitude é Float 10650.5 e statusReg foi retipada para String \"CRUISE\"",
        "blackboxSeal é igual a \"KR-77@10650.5:CRUISE\" e está bloqueada",
        "Imprime o resumo selado da caixa-preta"
      ]
    },
    "14": {
      "title": "Aritmética de Relógio e Operadores Compostos",
      "summary": "Use divisão inteira, módulo % e atualizações compostas para converter segundos brutos em componentes de relógio.",
      "body": "<p>A divisão inteira <code>/</code> entre dois <code>Int</code> trunca em direção a zero, e <code>%</code> retorna o resto. Operadores compostos (<code>+=</code>, <code>-=</code>, <code>*=</code>, <code>/=</code>, <code>%=</code>) e <code>++</code> / <code>--</code> modificam variáveis de forma concisa:</p>\n      <pre><code class=\"language-kuroba\">ivar total = 130;\nivar dozens = total / 12;   ~~ 10\nivar leftover = total % 12; ~~ 10</code></pre>\n      <p><strong>Desafio:</strong> Inicialize <code>totalSeconds = 3665</code>, adicione uma penalidade de <code>62</code> segundos, subtraia <code>1</code> segundo de bônus (chegando a <code>3726</code>) e depois decomponha <code>totalSeconds</code> nas variáveis inteiras <code>hours</code>, <code>minutes</code> (<code>0..59</code>) e <code>seconds</code> (<code>0..59</code>).</p>",
      "hint": "1 hora tem 3600 segundos. Extraia hours com / 3600 e depois divida o resto % 3600 em minutes e seconds.",
      "checks": [
        "totalSeconds atualizado para 3726",
        "Decomposto corretamente: hours == 1, minutes == 2, seconds == 6"
      ]
    },
    "15": {
      "title": "Precedência Booleana e Regras de Acesso",
      "summary": "Traduza regras reais de autorização em lógica booleana precisa.",
      "body": "<p>O NOT lógico <code>!</code> tem maior precedência, seguido por <code>&amp;&amp;</code> (AND) e depois <code>||</code> (OR). Use parênteses sempre que agrupar uma condição OR dentro de uma regra AND:</p>\n      <pre><code class=\"language-kuroba\">~~ Wrong: a && b || c  means (a && b) || c\n~~ Right: a && (b || c)</code></pre>\n      <p><strong>Desafio:</strong> Implemente <code>canDeploy(ivar testsGreen, ivar isHotfix, ivar hasApproval, ivar freezeActive)</code> retornando um <code>Bool</code>:</p>\n      <ul>\n        <li>Quando <code>freezeActive</code> for verdadeiro, o deploy é permitido <strong>apenas</strong> se tanto <code>isHotfix</code> quanto <code>hasApproval</code> forem verdadeiros.</li>\n        <li>Caso contrário, o deploy exige que <code>testsGreen</code> seja verdadeiro E pelo menos um entre <code>hasApproval</code> ou <code>isHotfix</code>.</li>\n      </ul>",
      "hint": "Trate freezeActive primeiro (retornando isHotfix && hasApproval); caso contrário, retorne testsGreen && (hasApproval || isHotfix).",
      "checks": [
        "Janela normal: exige testsGreen e (hasApproval ou isHotfix)",
        "Janela de congelamento: bloqueia deploys normais e permite hotfixes aprovados"
      ]
    },
    "16": {
      "title": "Condicionais de Múltiplos Ramos (if / elif / else)",
      "summary": "Ordene verificações de limite com cuidado em cadeias encadeadas de if / elif / else.",
      "body": "<p>Em uma cadeia <code>if ... elif ... else ... end</code>, Kuroba executa o <strong>primeiro</strong> ramo cuja condição for verdadeira e ignora o restante:</p>\n      <pre><code class=\"language-kuroba\">if (ms &lt; 20) then\n    tier = \"Ultra\";\nelif (ms &lt; 60) then\n    tier = \"Good\";\nelse\n    tier = \"Lag\";\nend</code></pre>\n      <p><strong>Desafio:</strong> Implemente <code>shippingFee(ivar weightKg)</code> seguindo esta tabela progressiva de tarifas:</p>\n      <ul>\n        <li><code>weightKg &lt;= 0</code> &rarr; <code>0</code></li>\n        <li><code>0 &lt; weightKg &lt;= 2</code> &rarr; <code>5</code></li>\n        <li><code>2 &lt; weightKg &lt;= 10</code> &rarr; <code>12</code></li>\n        <li>Acima de <code>10</code> kg &rarr; <code>25</code></li>\n      </ul>",
      "hint": "Verifique os menores limites superiores primeiro (<= 0, depois <= 2, depois <= 10 e então else).",
      "checks": [
        "Trata pesos nulos/negativos -> 0",
        "Retorna 5 para (0..2], 12 para (2..10] e 25 acima de 10"
      ]
    },
    "17": {
      "title": "Correspondência de Padrões com switch / case",
      "summary": "Despache opcodes de forma limpa com switch e capture entradas desconhecidas com o fallback ~.",
      "body": "<p><code>switch</code> avalia uma expressão uma única vez e a compara com blocos <code>case</code>, caindo em <code>case ~ then</code> quando nada mais corresponder:</p>\n      <pre><code class=\"language-kuroba\">switch grade then\n    case \"A\" then bonus = 100; break; end\n    case \"B\" then bonus = 50; break; end\n    case ~ then bonus = 0; end\nend</code></pre>\n      <p><strong>Desafio:</strong> Escreva uma função <code>execOpcode(ivar op, ivar a, ivar b)</code> usando um bloco <code>switch</code> sobre <code>op</code>:</p>\n      <ul>\n        <li><code>\"ADD\"</code> &rarr; <code>a + b</code></li>\n        <li><code>\"SUB\"</code> &rarr; <code>a - b</code></li>\n        <li><code>\"MUL\"</code> &rarr; <code>a * b</code></li>\n        <li>Qualquer outro opcode &rarr; <code>-1</code></li>\n      </ul>",
      "hint": "Compare cada string de opcode dentro de switch op then e use case ~ then para opcodes desconhecidos.",
      "checks": [
        "Usa switch e o fallback case ~",
        "Avalia ADD, SUB, MUL e opcodes desconhecidos corretamente"
      ]
    },
    "18": {
      "title": "switch multivalor e curingas parciais",
      "summary": "Combine múltiplas coordenadas de uma vez com switch x, y, curingas parciais ~ e o fallback universal case ~.",
      "body": "<p>Um único bloco <code>switch</code> pode comparar até <strong>16 valores separados por vírgulas</strong>. Use <code>~</code> em qualquer posição como curinga parcial (valor ignorado) e um <code>case ~ then</code> isolado como fallback universal:</p>\n      <pre><code class=\"language-kuroba\">switch x, y then\n    case 0, 0 then return \"origin\"; end\n    case 0, ~ then return \"y-axis\"; end\n    case ~, 0 then return \"x-axis\"; end\n    case ~ then return \"other\"; end\nend</code></pre>\n      <p><strong>Desafio:</strong> Escreva uma função <code>classifyPoint(x, y)</code> usando <code>switch x, y</code> que retorne:</p>\n      <ul>\n        <li><code>\"origin\"</code> quando <code>x == 0</code> e <code>y == 0</code>,</li>\n        <li><code>\"y-axis\"</code> quando <code>x == 0</code> e <code>y</code> for qualquer outro valor,</li>\n        <li><code>\"x-axis\"</code> quando <code>y == 0</code> e <code>x</code> for qualquer outro valor,</li>\n        <li><code>\"field\"</code> para todos os outros pontos via <code>case ~ then</code>.</li>\n      </ul>",
      "hint": "Use switch x, y then com case 0, 0, case 0, ~, case ~, 0 e case ~ then.",
      "checks": [
        "Usa switch multivalor com curingas parciais ~",
        "Classifica corretamente (0,0), (0,5), (3,0) e (4,7)"
      ]
    },
    "19": {
      "title": "Convergência Iterativa (while e do ... while)",
      "summary": "Simule processos passo a passo cujo número de iterações não é conhecido antecipadamente.",
      "body": "<p>Use <code>while (cond) then ... end</code> quando um laço puder executar zero ou mais vezes, e <code>do then ... while (cond);</code> quando o corpo precisar executar pelo menos uma vez:</p>\n      <pre><code class=\"language-kuroba\">ivar n = 100;\nwhile (n &gt; 1) then\n    n /= 2;\nend</code></pre>\n      <p><strong>Desafio:</strong> Implemente o contador de passos de Collatz <code>collatzSteps(ivar n)</code>: enquanto <code>n &gt; 1</code>, divida <code>n</code> par por <code>2</code> ou substitua <code>n</code> ímpar por <code>n * 3 + 1</code>. Retorne quantos passos foram necessários para chegar a <code>1</code> (<code>1</code> leva <code>0</code> passos; <code>6</code> leva <code>8</code> passos).</p>",
      "hint": "Teste a paridade com n % 2 == 0 dentro de um laço while (n > 1) e incremente um contador de passos a cada iteração.",
      "checks": [
        "collatzSteps(1) == 0, collatzSteps(6) == 8, collatzSteps(27) == 111"
      ]
    },
    "20": {
      "title": "Controle de Laço com for, skip e break",
      "summary": "Filtre sequências ruidosas de forma limpa com skip; e interrompa em limites de emergência com break;.",
      "body": "<p>Dentro de laços <code>for</code> e <code>while</code>, <code>skip;</code> avança imediatamente para a próxima iteração, enquanto <code>break;</code> sai do laço por completo:</p>\n      <pre><code class=\"language-kuroba\">for (ivar i = 0; i &lt; 10; i++) then\n    if (i == 4) then skip; end\n    if (i == 8) then break; end\nend</code></pre>\n      <p><strong>Desafio:</strong> Escreva <code>scanReactor(ivar limit)</code> percorrendo inteiros <code>tick</code> de <code>1</code> até <code>limit</code> (inclusivo) acumulando em <code>energy = 0</code>:</p>\n      <ul>\n        <li>Pule ticks de calibração divisíveis por <code>4</code> usando <code>skip;</code>.</li>\n        <li>Adicione <code>tick * 5</code> a <code>energy</code> nos ticks válidos.</li>\n        <li>Assim que <code>energy</code> exceder estritamente <code>100</code>, pare imediatamente com <code>break;</code> e retorne <code>energy</code>.</li>\n      </ul>",
      "hint": "Verifique a divisibilidade por 4 primeiro (skip;), depois some tick * 5 a energy e verifique se energy > 100 para executar break;.",
      "checks": [
        "Usa for, skip; e break;",
        "scanReactor(5) == 55 e scanReactor(20) interrompe antecipadamente em 120"
      ]
    },
    "21": {
      "title": "Pontuador de Ondas da Masmorra",
      "summary": "Desafio Chefe: Combine laços, correspondência de padrões, skip e encerramento antecipado.",
      "body": "<p><strong>Cenário Chefe:</strong> Implemente <code>scoreDungeon(ivar waves, ivar cursedWave)</code> simulando as ondas de <code>1</code> até <code>waves</code>:</p>\n      <ul>\n        <li>Comece com <code>hp = 100</code> e <code>gold = 0</code>.</li>\n        <li>Se o número da onda atual for igual a <code>cursedWave</code>, pule essa onda por completo!</li>\n        <li>Classifique a onda por <code>w % 4</code> usando <code>switch</code>:\n          <ul>\n            <li><code>0</code> (Onda de chefe): custa <code>35</code> de HP e concede <code>50</code> de ouro.</li>\n            <li><code>2</code> (Onda de armadilha): custa <code>20</code> de HP e concede <code>10</code> de ouro.</li>\n            <li>Todas as outras ondas: custam <code>5</code> de HP e concedem <code>15</code> de ouro.</li>\n          </ul>\n        </li>\n        <li>Se <code>hp &lt;= 0</code> após receber o dano da onda, saia do laço imediatamente sem conceder o ouro dessa onda e retorne o <code>gold</code> ganho até então.</li>\n      </ul>",
      "hint": "Subtraia o dano da onda de hp e verifique hp <= 0 para executar break ANTES de somar a recompensa de ouro daquela onda.",
      "checks": [
        "Usa switch / case ~ e skip",
        "Sobrevive a 8 ondas quando a onda 4 é pulada -> 130 de ouro",
        "Interrompe antes de conceder ouro em onda fatal (12 ondas, sem pular -> 130 de ouro)"
      ]
    },
    "22": {
      "title": "Listas Dinâmicas",
      "summary": "Manipule arrays indexados em 0 com .push(), .pop(), .peek() e .count().",
      "body": "<p>Listas crescem e encolhem dinamicamente:</p>\n      <pre><code class=\"language-kuroba\">ivar bag = [\"Torch\", \"Rope\"];\nbag.push(\"Key\");       ~~ Appends at end\nivar top = bag.peek(); ~~ Reads \"Key\" without removing\nivar out = bag.pop();  ~~ Removes and returns \"Key\"</code></pre>\n      <p><strong>Desafio:</strong> Escreva <code>rotateLeft(ivar items)</code>: se <code>items</code> tiver 2 ou mais elementos, remova o primeiro elemento (<code>items.pop(0)</code>) e adicione-o ao final, retornando <code>items</code>. Depois crie <code>belt = [\"Sword\", \"Potion\", \"Bomb\", \"Map\"]</code> e chame <code>rotateLeft(belt)</code>.</p>",
      "hint": "Verifique items.count() >= 2, depois extraia o índice 0 com items.pop(0) e adicione-o com items.push(...).",
      "checks": [
        "Rotaciona belt -> [\"Potion\", \"Bomb\", \"Map\", \"Sword\"]",
        "Trata listas vazias e com um único item com segurança sem falhar"
      ]
    },
    "23": {
      "title": "Pilhas LIFO vs. Filas FIFO",
      "summary": "Escolha contratos ~Stack vs ~Queue para controlar a ordem de remoção em .pop() e .peek().",
      "body": "<p>Declarar uma coleção como <code>ivar~Stack</code> remove do <strong>final</strong> (Last-In, First-Out), enquanto <code>ivar~Queue</code> remove do <strong>início</strong> (First-In, First-Out):</p>\n      <pre><code class=\"language-kuroba\">ivar~Stack s = [1, 2, 3];\ns.pop(); ~~ 3\n\nivar~Queue q = [1, 2, 3];\nq.pop(); ~~ 1</code></pre>\n      <p><strong>Desafio:</strong> Construa uma fila de impressão e um histórico de desfazer:</p>\n      <ul>\n        <li>Declare uma fila FIFO <code>spooler</code> contendo <code>[\"Spec.pdf\", \"Diagram.png\", \"Invoice.txt\"]</code> e uma pilha LIFO vazia <code>undoStack</code>.</li>\n        <li>Remova o primeiro trabalho de <code>spooler</code> para <code>firstPrinted</code> e empilhe-o em <code>undoStack</code>.</li>\n        <li>Remova o segundo trabalho de <code>spooler</code> e empilhe-o em <code>undoStack</code>.</li>\n        <li>Desfaça o trabalho concluído mais recentemente removendo de <code>undoStack</code> para <code>lastUndone</code>.</li>\n      </ul>",
      "hint": "Use ~Queue para spooler (FIFO) e ~Stack para undoStack (LIFO).",
      "checks": [
        "firstPrinted == \"Spec.pdf\" e spooler.peek() == \"Invoice.txt\"",
        "lastUndone == \"Diagram.png\" e undoStack ainda contém \"Spec.pdf\""
      ]
    },
    "24": {
      "title": "Tabelas Associativas e Chaves Dinâmicas",
      "summary": "Conte frequências e construa mapas de consulta usando literais Table e indexação por colchetes [key].",
      "body": "<p>Tabelas armazenam pares chave-valor. Use <code>tbl.field</code> quando a chave for um identificador conhecido e <code>tbl[keyExpr]</code> quando a chave vier de uma variável! Ler uma chave ausente retorna <code>NULL</code>:</p>\n      <pre><code class=\"language-kuroba\">ivar counts = {};\nivar word = \"oak\";\nif (counts[word] is NULL) then\n    counts[word] = 1;\nelse\n    counts[word] += 1;\nend</code></pre>\n      <p><strong>Desafio:</strong> Escreva <code>tallyVotes(ivar ballots)</code> retornando uma <code>Table</code> de frequências mapeando cada nome de candidato à sua contagem de votos. Depois armazene <code>tallyVotes([\"Aoi\", \"Kenji\", \"Aoi\", \"Ren\", \"Aoi\", \"Kenji\"])</code> em <code>tally</code>.</p>",
      "hint": "Percorra ballots; se res[name] is NULL inicialize com 1, caso contrário incremente res[name] += 1.",
      "checks": [
        "Retorna uma Table de frequências precisa para os candidatos",
        "Funciona em listas de entrada arbitrárias"
      ]
    },
    "25": {
      "title": "Iteração Unificada (for ... in)",
      "summary": "Percorra listas indexadas e tabelas chave-valor de forma limpa com laços for-in de 1 e 2 variáveis.",
      "body": "<p><code>for (... in ...)</code> funciona de forma uniforme em listas e tabelas:</p>\n      <pre><code class=\"language-kuroba\">for (ivar idx, val in myList) then ... end\nfor (ivar key, val in myTable) then ... end</code></pre>\n      <p><strong>Desafio:</strong> Declare <code>stock = { potion: 4, elixir: 0, arrow: 20, brokenShard: 3, map: 0 }</code> e <code>unitPrices = { potion: 25, elixir: 100, arrow: 2, map: 15 }</code>. Itere sobre <code>stock</code> usando um laço <code>for ... in</code> de chave-valor para calcular:</p>\n      <ul>\n        <li><code>inventoryValue</code>: valor total em ouro (<code>qty * price</code>, tratando entradas sem preço como <code>0</code>).</li>\n        <li><code>outOfStockCount</code>: quantas entradas em <code>stock</code> têm quantidade <code>0</code>.</li>\n      </ul>",
      "hint": "Faça um laço for (ivar item, qty in stock) then: conte qty == 0 e verifique !(unitPrices[item] is NULL) antes de multiplicar qty * unitPrices[item].",
      "checks": [
        "Usa um laço for (... in ...) de chave-valor",
        "inventoryValue == 140 e outOfStockCount == 2"
      ]
    },
    "26": {
      "title": "Estruturas Aninhadas e Inversão no Local",
      "summary": "Inverta uma lista no local com <-> e atualize células profundamente aninhadas de matrizes/tabelas.",
      "body": "<p>Subscritos encadeados como <code>grid[r][c]</code> ou <code>squad[i].stats.atk</code> podem ser lidos e modificados diretamente. Ao trocar posições indexadas com <code>&lt;-&gt;</code>, use variáveis de índice simples como <code>arr[left] &lt;-&gt; arr[right];</code>:</p>\n      <pre><code class=\"language-kuroba\">ivar i = 0;\nivar j = 2;\nrow[i] &lt;-&gt; row[j];</code></pre>\n      <p><strong>Desafio:</strong></p>\n      <ul>\n        <li>Crie uma matriz 3x3 <code>board = [[1, 0, 1], [0, 0, 0], [1, 0, 1]]</code> e altere sua célula central para <code>9</code>.</li>\n        <li>Escreva <code>reverseInPlace(ivar list)</code> invertendo qualquer <code>List</code> no local usando <code>&lt;-&gt;</code> (retornando a mesma instância da lista).</li>\n      </ul>",
      "hint": "Use dois ponteiros left = 0 e right = list.count() - 1; enquanto left < right, troque list[left] <-> list[right] e depois avance ambos os ponteiros.",
      "checks": [
        "Usa <-> para trocar elementos da lista no local",
        "A célula central de board é 9",
        "reverseInPlace modifica a mesma instância de List corretamente"
      ]
    },
    "27": {
      "title": "Fila de Matchmaking e Ranking de Esquadrões",
      "summary": "Desafio de Chefe: Retire jogadores de uma fila FIFO, calcule pontuações dos esquadrões e ordene os esquadrões em ordem decrescente.",
      "body": "<p><strong>Cenário de Chefe:</strong> Seis jogadores aguardam em uma fila de matchmaking FIFO <code>lobby</code>: <code>Kenji (1200)</code>, <code>Aoi (1350)</code>, <code>Ren (1600)</code>, <code>Sora (1500)</code>, <code>Mika (1100)</code>, <code>Taro (1750)</code> (cada entrada como <code>{ name, mmr }</code>):</p>\n      <ol>\n        <li>Esvazie <code>lobby</code> dois jogadores por vez em <code>teams</code>, inserindo <code>{ label: ~\"{p1.name}&amp;{p2.name}\", rating: p1.mmr + p2.mmr }</code>.</li>\n        <li>Ordene <code>teams</code> em ordem <strong>decrescente</strong> de <code>rating</code> no próprio local usando <code>&lt;-&gt;</code> (lembre-se de armazenar variáveis de índice como <code>ivar next = j + 1;</code> antes de indexar dentro de <code>&lt;-&gt;</code>).</li>\n        <li>Imprima o <code>label</code> da dupla classificada em 1º lugar.</li>\n      </ol>",
      "hint": "Enquanto lobby.count() >= 2, remova dois jogadores e insira a tabela da dupla em teams. Em seguida, ordene teams em ordem decrescente com laços aninhados e teams[j] <-> teams[next].",
      "checks": [
        "lobby foi completamente esvaziada e 3 equipes foram formadas",
        "teams estão ordenadas em ordem decrescente: Ren&Sora (3100), Mika&Taro (2850), Kenji&Aoi (2550)",
        "Imprime a dupla classificada em 1º lugar \"Ren&Sora\""
      ]
    },
    "28": {
      "title": "Recuperação de Falhas com try / catch",
      "summary": "Mantenha pipelines em lote ativos quando registros individuais causarem falhas em tempo de execução.",
      "body": "<p>Erros em tempo de execução no Kuroba podem ser interceptados com <code>try ... catch (ivar err) then ... end</code>, onde <code>err</code> é uma <code>Table</code> contendo <code>eName</code> (classe do erro) e <code>eContext</code> (mensagem de diagnóstico):</p>\n      <pre><code class=\"language-kuroba\">try\n    ivar v = myList[999];\ncatch (ivar err) then\n    pasteLn(~\"Caught {err.eName}\"); ~~ Caught IndexError\nend</code></pre>\n      <p><strong>Desafio:</strong> Declare uma lista vazia <code>faultLog</code> e escreva <code>batchAverage(ivar batches)</code> onde cada elemento é <code>{ sum, count }</code>. Some <code>b.sum / b.count</code> em todos os lotes válidos; sempre que um lote dividir por zero, capture o erro, insira <code>err.eName</code> em <code>faultLog</code> e continue! Execute-a sobre <code>[{ sum: 100, count: 4 }, { sum: 50, count: 0 }, { sum: 90, count: 3 }, { sum: 10, count: 0 }]</code> armazenando o resultado em <code>totalAvg</code>.</p>",
      "hint": "Coloque try / catch DENTRO do laço sobre batches para que um item com falha não interrompa os itens restantes.",
      "checks": [
        "totalAvg soma os lotes válidos (25 + 30 = 55)",
        "faultLog registrou ambas as falhas \"MathError\""
      ]
    },
    "29": {
      "title": "Limpeza Garantida com finally",
      "summary": "Garanta que mutexes e contadores sejam sempre restaurados mesmo quando uma operação falhar.",
      "body": "<p>Um bloco <code>finally</code> é executado independentemente de o corpo do <code>try</code> terminar normalmente ou lançar uma exceção:</p>\n      <pre><code class=\"language-kuroba\">try\n    riskyCall();\ncatch (ivar e) then\n    handle(e);\nfinally\n    cleanup(); ~~ Always runs\nend</code></pre>\n      <p><strong>Desafio:</strong> Declare as globais <code>mutexHeld = FALSE</code> e <code>completedRuns = 0</code>, e escreva <code>withLock(ivar divisor)</code> usando <code>try / catch / finally</code>:</p>\n      <ul>\n        <li>Defina <code>mutexHeld = TRUE</code> na entrada, calcule <code>120 / divisor</code> (retornando <code>0</code> se um erro for capturado).</li>\n        <li>Em <code>finally</code>, sempre redefina <code>mutexHeld = FALSE</code> e incremente <code>completedRuns++</code>.</li>\n        <li>Chame <code>withLock(4)</code> e <code>withLock(0)</code> no final do seu script.</li>\n      </ul>",
      "hint": "Armazene o resultado em uma variável local dentro de try/catch, redefina mutexHeld e incremente completedRuns em finally, e então retorne o resultado após end.",
      "checks": [
        "Usa try, catch e finally",
        "withLock(4) == 30, withLock(0) == 0, e mutexHeld é sempre liberado"
      ]
    },
    "30": {
      "title": "Validação de Domínio com throw",
      "summary": "Rejeite entradas inválidas com mensagens descritivas de throw antes que o estado possa ser corrompido.",
      "body": "<p><code>throw &lt;expr&gt;;</code> lança uma exceção de usuário cuja mensagem vai para <code>err.eContext</code>:</p>\n      <pre><code class=\"language-kuroba\">if (port &lt; 1 || port &gt; 65535) then\n    throw \"Port out of range\";\nend</code></pre>\n      <p><strong>Desafio:</strong> Implemente <code>registerUser(ivar username, ivar age)</code>:</p>\n      <ul>\n        <li>Se <code>username</code> for <code>NULL</code> ou <code>\"\"</code>, lance <code>\"Missing username\"</code>.</li>\n        <li>Se <code>age &lt; 13</code>, lance <code>\"Underage\"</code>.</li>\n        <li>Caso contrário, retorne <code>{ user: username, age: age, verified: TRUE }</code>.</li>\n      </ul>",
      "hint": "Verifique (username is NULL) || username == \"\" primeiro e depois verifique age < 13.",
      "checks": [
        "Entradas válidas retornam { user, age, verified: TRUE }",
        "Lança mensagens exatas para username NULL/vazio e age < 13"
      ]
    },
    "31": {
      "title": "Cofre de Custódia Atômico",
      "summary": "Desafio de Chefe: Proteja um saldo de custódia selado com segurança de rollback e registro de auditoria.",
      "body": "<p><strong>Cenário de Chefe:</strong> Declare a variável selada <code>escrowVault = 1000</code> e a lista vazia <code>txHistory</code>, depois construa <code>settleEscrow(ivar amount, ivar feeDivisor)</code>:</p>\n      <ul>\n        <li>Dentro de <code>try</code>: se <code>amount &lt;= 0</code> lance <code>\"Invalid escrow\"</code>; calcule o inteiro <code>fee = amount / feeDivisor</code>; se <code>amount + fee &gt; escrowVault</code> lance <code>\"Escrow depleted\"</code>.</li>\n        <li>Quando válido, desbloqueie e deduza <code>amount + fee</code> de <code>escrowVault</code>, e insira <code>\"OK\"</code> em <code>txHistory</code>; em caso de qualquer erro no <code>catch</code>, insira <code>err.eName</code> em <code>txHistory</code> sem alterar <code>escrowVault</code>.</li>\n        <li>Em <code>finally</code>, garanta sempre que <code>escrowVault</code> esteja bloqueado.</li>\n        <li>Execute quatro chamadas: <code>(200, 10)</code>, <code>(100, 0)</code>, <code>(900, 10)</code> e <code>(-5, 2)</code>.</li>\n      </ul>",
      "hint": "Calcule fee e valide a suficiência ANTES de desbloquear escrowVault, e chame escrowVault.lock; dentro de finally.",
      "checks": [
        "escrowVault é igual a 780 e permanece selado",
        "txHistory registrou [\"OK\", \"MathError\", \"Exception\", \"Exception\"]"
      ]
    },
    "32": {
      "title": "Assinaturas Tipadas e Argumentos Padrão",
      "summary": "Projete funções flexíveis com parâmetros coagidos e valores padrão sensatos.",
      "body": "<p>Funções nomeadas usam <code>function name(...) then ... end</code>. Parâmetros aceitam contratos de tipo (<code>ivar~Int</code>) e valores literais padrão opcionais:</p>\n      <pre><code class=\"language-kuroba\">function padScore(ivar~String label, ivar~Int pts = 100) then\n    return ~\"{label}:{pts}\";\nend</code></pre>\n      <p><strong>Desafio:</strong> Escreva <code>craftPotion(herb, potency, multiplier)</code>:</p>\n      <ul>\n        <li><code>herb</code> deve ser uma <code>String</code> <strong>não anulável</strong>.</li>\n        <li><code>potency</code> e <code>multiplier</code> coagem entradas para <code>Int</code> e têm valores padrão <code>25</code> e <code>1</code>.</li>\n        <li>Retorne <code>~\"{herb}+{potency * multiplier}\"</code>.</li>\n      </ul>",
      "hint": "Use ~(String) não anulável no primeiro parâmetro e ~Int com padrões = no segundo e terceiro.",
      "checks": [
        "Suporta 1, 2 ou 3 argumentos e coage strings numéricas",
        "Rejeita NULL para o parâmetro não anulável herb"
      ]
    },
    "33": {
      "title": "Lambdas com Til e Closures Léxicas",
      "summary": "Construa fábricas de funções com estado usando closures anônimas function ~(...).",
      "body": "<p>Lambdas anônimas usam <code>function ~(...) then ... end</code> e capturam variáveis locais do escopo externo em um ambiente de closure privado:</p>\n      <pre><code class=\"language-kuroba\">function makeScaler(ivar k) then\n    return function ~(ivar x) then return x * k; end;\nend</code></pre>\n      <p><strong>Desafio:</strong> Escreva <code>makeRateLimiter(ivar maxCalls)</code> retornando uma lambda de 0 argumentos que retorna <code>TRUE</code> em suas primeiras <code>maxCalls</code> invocações e <code>FALSE</code> depois disso, com estado isolado por limitador.</p>",
      "hint": "Mantenha um contador local remaining dentro de makeRateLimiter; dentro da lambda retornada, decremente-o enquanto for > 0.",
      "checks": [
        "Usa sintaxe de lambda com til",
        "Aplica cotas de chamadas independentes por instância de closure"
      ]
    },
    "34": {
      "title": "Coerção de Funções de Primeira Classe",
      "summary": "Normalize valores estáticos mistos e callbacks dinâmicos em provedores chamáveis uniformes de 0 argumentos.",
      "body": "<p>Quando um valor é atribuído a <code>ivar~Function</code> (ou convertido com <code>[Function]expr</code>), funções existentes permanecem como estão, enquanto qualquer valor que não seja função é automaticamente encapsulado em uma <strong>função getter de 0 argumentos</strong> que retorna esse valor!</p>\n      <pre><code class=\"language-kuroba\">ivar~Function src = 500; ~~ Becomes function ~() -> 500\npasteLn(src());          ~~ 500</code></pre>\n      <p><strong>Desafio:</strong> Escreva <code>readConfig(source, fallback)</code> onde ambos os parâmetros aceitam <em>ou</em> uma função de 0 argumentos OU um valor bruto (com <code>fallback</code> padronizado como <code>\"DEFAULT\"</code>). Invoque <code>source()</code>; se retornar <code>NULL</code>, retorne <code>fallback()</code> em vez disso.</p>",
      "hint": "Anote ambos os parâmetros com ~Function para que dentro do corpo da função tanto source() quanto fallback() sejam garantidamente chamáveis.",
      "checks": [
        "Funciona perfeitamente com literais brutos, lambdas e fallbacks NULL"
      ]
    },
    "35": {
      "title": "Semântica de Funções Nulas",
      "summary": "Detecte callbacks sem efeito (no-op) de forma limpa usando as regras unificadas de função nula do Kuroba.",
      "body": "<p>Qualquer função de <strong>0 argumentos</strong> que não retorne valor (corpo vazio, <code>return;</code>, <code>return NULL;</code> ou <code>ivar~Function cb = NULL;</code>) avalia como <code>TRUE</code> tanto em <code>cb is NULL</code> quanto em <code>cb == NULL</code>, mantendo ainda <code>cb is Function</code> verdadeiro!</p>\n      <pre><code class=\"language-kuroba\">function emptyHook() then end\npasteLn(emptyHook is Function); ~~ TRUE\npasteLn(emptyHook is NULL);     ~~ TRUE</code></pre>\n      <p><strong>Desafio:</strong> Escreva <code>countActiveHooks(ivar hooks)</code> recebendo uma <code>List</code> de valores mistos e retornando quantas entradas são <strong>Functions chamáveis que NÃO são funções nulas</strong>.</p>",
      "hint": "Para cada item h em hooks, verifique tanto (h is Function) quanto !(h is NULL).",
      "checks": [
        "Distingue callbacks ativos de NULL, funções no-op de 0 argumentos e não-funções"
      ]
    },
    "36": {
      "title": "Protegendo Lambdas com iconst e isealed",
      "summary": "Proteja referências críticas de funções contra substituição não autorizada.",
      "body": "<p>Funções nomeadas são sempre mutáveis (<code>function f()</code>), portanto, quando um callback de API precisa ser à prova de adulteração ou exigir autorização explícita para mudar, vincule uma lambda com til a <code>iconst</code> ou <code>isealed</code>:</p>\n      <pre><code class=\"language-kuroba\">iconst~Function verifySig = function ~(ivar s) then return s != \"\"; end;\nisealed~Function router = function ~() then return \"v1\"; end;</code></pre>\n      <p><strong>Desafio:</strong> Declare dois vínculos de lambda:</p>\n      <ul>\n        <li><code>coreChecksum</code>: uma lambda <strong>imutável</strong> recebendo <code>(a, b)</code> e retornando <code>a * 31 + b</code>.</li>\n        <li><code>pricingRule</code>: uma lambda <strong>selada</strong> retornando inicialmente <code>p</code> inalterado, depois autorizada e rotacionada uma vez para que <code>pricingRule(p)</code> retorne <code>p - 10</code> (terminando selada!).</li>\n      </ul>",
      "hint": "Use iconst~Function para coreChecksum e isealed~Function para pricingRule, depois desbloqueie pricingRule antes de substituí-la.",
      "checks": [
        "coreChecksum é permanentemente bloqueada e calcula a * 31 + b",
        "pricingRule(50) == 40 e está selada novamente"
      ]
    },
    "37": {
      "title": "Interceptação em Tempo de Execução (hook & orig)",
      "summary": "Envolva uma função existente de forma não invasiva para limitar entradas e auditar resultados via orig(...).",
      "body": "<p><code>hook target(...) then ... end</code> intercepta chamadas a uma função existente sem alterar seu código-fonte. Dentro do corpo do hook, <code>orig(...)</code> invoca a implementação anterior:</p>\n      <pre><code class=\"language-kuroba\">hook sendPacket(ivar payload) then\n    if (payload == \"\") then return FALSE; end\n    return orig(payload);\nend</code></pre>\n      <p><strong>Desafio:</strong> Primeiro defina uma função simples <code>computeBonus(ivar level)</code> retornando <code>level * 10</code>. Em seguida, anexe um <code>hook</code> em <code>computeBonus</code> que limita <code>level</code> ao intervalo <code>[0, 10]</code> antes de delegar para <code>orig(level)</code>, e soma um valor fixo de <code>+5</code> ao resultado!</p>",
      "hint": "Ajuste level dentro de hook computeBonus(ivar level), e então retorne orig(level) + 5;.",
      "checks": [
        "Define computeBonus retornando level * 10 e a envolve com hook + orig(...)",
        "Limita entradas e adiciona +5: (-3 -> 5, 4 -> 45, 99 -> 105)"
      ]
    },
    "38": {
      "title": "Concorrência cooperativa (async, await, yield)",
      "summary": "Inicie fibras concorrentes com async function, intercale a execução com yield e aguarde resultados com await.",
      "body": "<p>Prefixar uma função com <code>async</code> faz com que chamá-la retorne uma <code>Task</code> agendada no loop de eventos cooperativo do Kuroba:</p>\n      <ul>\n        <li><code>yield;</code> pausa a fibra atual e passa o controle para a próxima tarefa pronta.</li>\n        <li><code>await task</code> aguarda a conclusão de uma <code>Task</code> e retorna seu valor — ou relança seu erro em <code>try / catch</code>.</li>\n      </ul>\n      <pre><code class=\"language-kuroba\">async function compute(ivar n) then\n    yield;\n    return n * 2;\nend\nivar t = compute(21); ~~ t is Task\nivar res = await t;   ~~ 42</code></pre>\n      <p><strong>Desafio:</strong></p>\n      <ol>\n        <li>Declare uma lista global <code>ivar~List trace = [];</code>.</li>\n        <li>Escreva uma <code>async function pulse(ivar tag)</code> que adicione <code>~\"{tag}1\"</code> em <code>trace</code>, chame <code>yield;</code>, adicione <code>~\"{tag}2\"</code> em <code>trace</code> e retorne <code>tag</code>.</li>\n        <li>Escreva uma <code>async function runPair()</code> que inicie <code>pulse(\"A\")</code> e <code>pulse(\"B\")</code> simultaneamente, aguarde ambas com <code>await</code> e retorne <code>~\"{rA}+{rB}\"</code>.</li>\n      </ol>",
      "hint": "Inicie ambas as tarefas antes do await: ivar tA = pulse(\"A\"); ivar tB = pulse(\"B\"); depois ivar rA = await tA; ivar rB = await tB;.",
      "checks": [
        "Usa async function, yield e await",
        "Intercala A e B cooperativamente em trace e retorna \"A+B\""
      ]
    },
    "39": {
      "title": "Gateway de Webhook Autenticado",
      "summary": "Desafio de Chefe: Combine coerção ~Function, lambdas seladas e hooks em tempo de execução.",
      "body": "<p><strong>Cenário de Chefe:</strong> Construa um pipeline de gateway de API:</p>\n      <ol>\n        <li>Declare <code>deniedCount = 0</code> e uma variável <code>Function</code> coagida <code>secretProvider</code> inicializada com <code>\"KEY-9\"</code>.</li>\n        <li>Declare uma lambda selada <code>handleRequest(token, amount)</code> retornando <code>amount * 2</code> se <code>token == secretProvider()</code>, ou <code>-1</code> caso contrário.</li>\n        <li>Desbloqueie <code>handleRequest</code> e anexe um <code>hook</code> que delega para <code>orig(token, amount)</code>, incrementa <code>deniedCount</code> sempre que o resultado for <code>-1</code> e retorna o resultado (deixando <code>handleRequest</code> novamente selada!).</li>\n      </ol>",
      "hint": "Use ivar~Function para secretProvider, isealed~Function para handleRequest, depois desbloqueie handleRequest logo antes de aplicar o hook.",
      "checks": [
        "secretProvider é uma Function de 0 argumentos retornando \"KEY-9\"",
        "handleRequest é novamente selada após o hook",
        "Processa tokens válidos e incrementa deniedCount em tokens inválidos"
      ]
    },
    "40": {
      "title": "Classes e Construtores no Estilo C#",
      "summary": "Modele objetos com estado usando campos tipados, referências this e instanciação sem new.",
      "body": "<p>Um construtor de classe tem exatamente o mesmo nome de sua classe e é chamado diretamente sem <code>new</code>:</p>\n      <pre><code class=\"language-kuroba\">class Timer then\n    public ivar~Int remaining = 0;\n    function Timer(ivar~Int sec) then\n        this.remaining = sec;\n    end\nend\nivar t = Timer(60);</code></pre>\n      <p><strong>Desafio:</strong> Implemente <code>class Wallet</code>:</p>\n      <ul>\n        <li>Campos públicos tipados <code>owner</code> (<code>String</code>) e <code>credits</code> (<code>Int</code>) inicializados pelo construtor <code>Wallet(owner, credits)</code>.</li>\n        <li>Método <code>transferTo(otherWallet, amount)</code>: se <code>amount &gt; 0 &amp;&amp; this.credits &gt;= amount</code>, transfira <code>amount</code> para <code>otherWallet.credits</code> e retorne <code>TRUE</code>; caso contrário, mantenha os saldos inalterados e retorne <code>FALSE</code>.</li>\n      </ul>",
      "hint": "Dentro de transferTo, altere tanto this.credits -= amount quanto otherWallet.credits += amount quando válido.",
      "checks": [
        "Transfere quantias válidas e rejeita saldo insuficiente ou quantias não positivas"
      ]
    },
    "41": {
      "title": "Visibilidade e Limites de Herança",
      "summary": "Escolha entre public, protected, private, isolated e exclusive para impor contratos exatos de acesso.",
      "body": "<p>Cada modificador de visibilidade controla <strong>quem pode ler/escrever</strong> E <strong>se subclasses herdam o campo</strong>:</p>\n      <ul>\n        <li><code>public</code>: Externo + subclasses.</li>\n        <li><code>protected</code>: Oculto externamente, herdado e legível em subclasses.</li>\n        <li><code>private</code>: Legível apenas dentro da própria classe declarante.</li>\n        <li><code>isolated</code>: Privado E omitido de instâncias filhas.</li>\n        <li><code>exclusive</code>: Público em instâncias da classe declarante, mas omitido de instâncias filhas.</li>\n      </ul>\n      <p><strong>Desafio:</strong> Construa <code>class Account</code> e a subclasse <code>class VipAccount from Account</code>:</p>\n      <ul>\n        <li><code>Account</code> possui <code>id = \"ACC-1\"</code> (acessível externamente), <code>tierMultiplier = 3</code> (oculto externamente, legível por subclasses), <code>_masterSalt = \"s3cr3t\"</code> (estritamente privado para <code>Account</code>) e o método <code>checkSalt(s)</code> retornando <code>s == this._masterSalt</code>.</li>\n        <li><code>VipAccount</code> adiciona o método <code>calcBonus(pts)</code> retornando <code>pts * this.tierMultiplier</code>.</li>\n      </ul>",
      "hint": "Use public para id, protected para tierMultiplier e private para _masterSalt.",
      "checks": [
        "id é público e VipAccount.calcBonus(10) == 30 via protected tierMultiplier",
        "Acesso externo a tierMultiplier e _masterSalt é rejeitado"
      ]
    },
    "42": {
      "title": "Estado Compartilhado de Classe e Fábricas",
      "summary": "Acompanhe registros globais de instâncias e auxiliares estáticos na própria classe com shared.",
      "body": "<p>Membros <code>shared</code> residem no objeto da classe (<code>ClassName.member</code>) em vez de nas tabelas individuais de cada instância:</p>\n      <pre><code class=\"language-kuroba\">class Ticket then\n    shared ivar nextNum = 100;\nend</code></pre>\n      <p><strong>Desafio:</strong> Implemente <code>class ConnectionPool</code>:</p>\n      <ul>\n        <li><code>shared ivar~Int activeCount = 0;</code> e <code>shared iconst~Int MAX_POOL = 2;</code>.</li>\n        <li>Construtor <code>ConnectionPool()</code>: se <code>activeCount &gt;= MAX_POOL</code> lance <code>\"Pool exhausted\"</code>; caso contrário, incremente <code>activeCount</code> e defina <code>this.open = TRUE</code>.</li>\n        <li>Método <code>close()</code>: se <code>this.open</code> for verdadeiro, defina <code>this.open = FALSE</code> e decremente <code>activeCount</code> (fechar duas vezes deve ser uma operação segura sem efeito!).</li>\n      </ul>",
      "hint": "Proteja close() com if (this.open) then ... end para que chamar close() duas vezes não decremente activeCount duas vezes.",
      "checks": [
        "Permite 2 conexões ativas e lança \"Pool exhausted\" na 3ª"
      ]
    },
    "43": {
      "title": "Propriedades Computadas e Validadas (get / set)",
      "summary": "Exponha uma sintaxe limpa de propriedades apoiada por invariantes privadas e cálculos derivados.",
      "body": "<p><code>get name then ... end</code> e <code>set name(ivar v) then ... end</code> permitem que chamadores leiam/escrevam <code>obj.name</code> enquanto executam lógica personalizada por baixo dos panos:</p>\n      <pre><code class=\"language-kuroba\">class Circle then\n    public ivar r = 5;\n    get diameter then return this.r * 2; end\nend</code></pre>\n      <p><strong>Desafio:</strong> Implemente <code>class HealthBar(maxHp)</code> apoiada pelo campo privado <code>_hp</code> e público <code>maxHp</code> (ambos inicializados com <code>maxHp</code>):</p>\n      <ul>\n        <li><code>get hp</code> retorna <code>this._hp</code>; <code>set hp(v)</code> limita <code>v</code> ao intervalo <code>[0, this.maxHp]</code>.</li>\n        <li>O getter computado somente leitura <code>isDead</code> retorna <code>TRUE</code> quando <code>this._hp == 0</code>, caso contrário <code>FALSE</code>.</li>\n      </ul>",
      "hint": "Limite v entre 0 e this.maxHp dentro de set hp(ivar~Int v), e adicione get isDead then return this._hp == 0; end.",
      "checks": [
        "Limita hp em [0, maxHp] e atualiza o getter computado isDead"
      ]
    },
    "44": {
      "title": "Herança e Despacho Polimórfico",
      "summary": "Encadeie construtores de superclasse com base(...) e sobrescreva métodos de forma limpa entre subclasses.",
      "body": "<p>Subclasses declaram <code>class Sub from Super then</code>, inicializam o estado herdado via <code>base(...)</code> e sobrescrevem métodos mantendo <code>instance is Super</code> verdadeiro.</p>\n      <p><strong>Desafio:</strong> Defina a classe base <code>Employee(name, basePay)</code> cujo método <code>monthlyPay()</code> retorna <code>this.basePay</code>, e a subclasse <code>Engineer from Employee</code>:</p>\n      <ul>\n        <li>Construtor <code>Engineer(name, basePay, commits)</code> encadeando <code>base(name, basePay)</code> e armazenando <code>this.commits = commits</code>.</li>\n        <li>Sobrescreva <code>monthlyPay()</code> para retornar <code>this.basePay + this.commits * 50</code>.</li>\n      </ul>",
      "hint": "Chame base(name, basePay); dentro de function Engineer(...) e sobrescreva function monthlyPay().",
      "checks": [
        "A instância de Engineer satisfaz tanto is Engineer quanto is Employee"
      ]
    },
    "45": {
      "title": "Interfaces e Enumerações de Estado",
      "summary": "Combine máquinas de estado enum indexadas em 0 com contratos polimórficos de interface.",
      "body": "<p><code>enum</code> cria um conjunto imutável de estados nomeados indexados em 0, e <code>interface</code> + <code>as</code> marca classes com contratos comportamentais verificáveis:</p>\n      <pre><code class=\"language-kuroba\">enum Phase then WARMUP, LIVE, ENDED end ~~ 0, 1, 2\ninterface IPlugin then function run(); end\nclass Logger as IPlugin then ... end</code></pre>\n      <p><strong>Desafio:</strong></p>\n      <ul>\n        <li>Declare <code>enum OrderState then PENDING, PAID, SHIPPED end</code>.</li>\n        <li>Declare <code>interface IBillable then function totalCents(); end</code>.</li>\n        <li>Implemente <code>class Order as IBillable</code> iniciando em <code>OrderState.PENDING</code>, construtor <code>Order(cents)</code>, <code>totalCents()</code> retornando o valor, e <code>advance()</code> movendo <code>PENDING &rarr; PAID &rarr; SHIPPED</code> (limitando em <code>SHIPPED</code>).</li>\n      </ul>",
      "hint": "Como os valores do enum são 0, 1, 2, advance() pode incrementar this.state enquanto this.state < OrderState.SHIPPED.",
      "checks": [
        "Os membros de OrderState são 0, 1, 2 e correspondem a is OrderState",
        "Order satisfaz is IBillable e transita PENDING -> PAID -> SHIPPED -> SHIPPED"
      ]
    },
    "46": {
      "title": "toString() e Sobrecarga de Operadores",
      "summary": "Dê a objetos de valor personalizados semântica nativa de aritmética, comparação e formatação de strings.",
      "body": "<p>Classes podem sobrecarregar <code>operator +</code>, <code>-</code>, <code>*</code>, <code>/</code>, <code>%</code>, <code>==</code>, <code>&lt;</code>, <code>&gt;</code>, o unário <code>operator -()</code> e <code>function toString()</code>:</p>\n      <pre><code class=\"language-kuroba\">class Meter then\n    public ivar~Int m = 0;\n    function Meter(ivar~Int m) then this.m = m; end\n    operator +(ivar o) then return Meter(this.m + o.m); end\n    operator &lt;(ivar o) then return this.m &lt; o.m; end\n    function toString() then return ~\"{this.m}m\"; end\nend</code></pre>\n      <p><strong>Desafio:</strong> Implemente <code>class Money(cents)</code> representando moeda em centavos inteiros:</p>\n      <ul>\n        <li>Sobrecarregue <code>+</code> e <code>-</code> (entre dois objetos <code>Money</code>), <code>*</code> (multiplicando <code>Money * Int</code>), <code>==</code> e <code>&lt;</code>.</li>\n        <li>Implemente <code>toString()</code> formatando <code>250</code> como <code>\"$2.50\"</code> e <code>1005</code> como <code>\"$10.05\"</code> (preencha centavos de um único dígito com zero à esquerda!).</li>\n      </ul>",
      "hint": "Calcule dollars = this.cents / 100 e rem = this.cents % 100; se rem < 10 formate com um 0 à esquerda antes de rem.",
      "checks": [
        "Suporta +, -, *, +=, ==, !=, <, >= entre instâncias de Money",
        "toString() preenche centavos de um dígito com zero ($10.05) e formata centavos de dois dígitos ($2.50)"
      ]
    },
    "47": {
      "title": "Blindagem de Combate e Telemetria Vetorial",
      "summary": "Desafio de Chefe: Una herança, interfaces, sobrecarga de operadores, acessores e hooks de métodos de classe.",
      "body": "<p><strong>Cenário de Chefe:</strong> Construa um sistema de unidades de combate em arena do zero:</p>\n      <ol>\n        <li><code>class Vec2(x, y)</code> com <code>operator +</code>, <code>operator ==</code> e <code>toString()</code> retornando <code>~\"({this.x},{this.y})\"</code>.</li>\n        <li><code>interface ITargetable then function hit(ivar~Int dmg); end</code>.</li>\n        <li><code>class Unit as ITargetable</code> com <code>pos</code> público, <code>_hp</code> protegido, getter <code>get hp</code>, <code>move(deltaVec)</code> somando <code>deltaVec</code> a <code>this.pos</code>, e <code>hit(dmg)</code> subtraindo <code>dmg</code> (limitado em <code>0</code>) e retornando <code>this._hp</code>.</li>\n        <li>Subclasse <code>Mech from Unit</code> com construtor <code>Mech(startPos, hp)</code> e <code>toString()</code> retornando <code>~\"Mech@{this.pos}[{this.hp}]\"</code>.</li>\n        <li>Anexe <code>hook Mech.hit(dmg)</code> absorvendo <code>10</code> de dano fixo de armadura (mínimo <code>0</code>) antes de chamar <code>orig(...)</code>.</li>\n      </ol>",
      "hint": "Garanta que Mech herde de Unit, sobrescreva toString() e que hook Mech.hit reduza dmg em 10 (limitado >= 0) antes de chamar orig(reduced).",
      "checks": [
        "Mech satisfaz is Mech, is Unit e is ITargetable",
        "Movimento usa Vec2 operator+, hook de armadura absorve 10 de dano e toString() formata o estado"
      ]
    },
    "48": {
      "title": "Namespaces e Importações Seletivas de Submódulos (import)",
      "summary": "Defina namespaces com submódulos e importe código raiz junto com submódulos selecionados de forma limpa no escopo.",
      "body": "<p>Use <code>import Pkg;</code> para vincular os membros raiz de um módulo e todos os seus submódulos diretamente no escopo, ou <code>import Pkg ~Sub;</code> / <code>import Pkg ~(Sub1, Sub2);</code> para vincular os membros raiz mais apenas os submódulos selecionados:</p>\n      <pre><code class=\"language-kuroba\">import Std ~Math;\nimport Std ~(Path, Json);</code></pre>\n      <p><strong>Desafio:</strong> Importe <code>Math</code> de <code>Std</code> e <code>Path</code> de <code>Std</code>. Defina um <code>namespace BillingMod</code> com <code>iconst tax = 15;</code> e <code>function roundCents(ivar v)</code> retornando <code>Math.round(v)</code>, além de um submódulo <code>namespace BillingMod ~Check</code> com <code>function isCsv(ivar f)</code> retornando <code>Path.extname(f) == \".csv\"</code>. Execute <code>import BillingMod ~Check;</code> e então calcule <code>finalBill = roundCents(Math.sqrt(200) * 10) + tax + [Int](Check.isCsv(\"report.csv\"))</code> (<code>157</code>).</p>",
      "hint": "Defina namespace BillingMod then ... end e namespace BillingMod ~Check then ... end, depois faça import BillingMod ~Check; (expõe tax/roundCents da raiz + Check).",
      "checks": [
        "Usa importação seletiva de submódulo em BillingMod",
        "finalBill calcula 141 + 15 + 1 = 157"
      ]
    },
    "49": {
      "title": "Pipelines Numéricos e de Texto (Std.Math, Std.String)",
      "summary": "Combine geometria/limitação de Math com análise e normalização de String.",
      "body": "<p><code>Std.Math</code> fornece <code>abs</code>, <code>min</code>, <code>max</code>, <code>clamp</code>, <code>floor</code>, <code>ceil</code>, <code>round</code>, <code>sqrt</code>, <code>lerp</code> e <code>dist</code>. <code>Std.String</code> fornece <code>trim</code>, <code>upper</code>, <code>lower</code>, <code>split</code>, <code>join</code>, <code>replace</code>, <code>contains</code>, <code>startsWith</code>, <code>endsWith</code>, <code>count</code> e <code>slice</code>.</p>\n      <p><strong>Desafio:</strong> Importe <code>Math</code> e <code>String</code> de <code>Std</code> e escreva <code>normalizeSlug(ivar rawTitle, ivar~Int maxLen)</code>:</p>\n      <ol>\n        <li>Remova espaços em branco externos, converta para minúsculas e substitua espaços por hifens <code>\"-\"</code>.</li>\n        <li>Limite <code>maxLen</code> ao intervalo <code>[4, 32]</code> via <code>Math.clamp</code>; se o slug for maior que esse limite, trunque-o com <code>String.slice</code>.</li>\n      </ol>",
      "hint": "Encadeie String.trim -> String.lower -> String.replace(..., \" \", \"-\"), limite maxLen entre 4 e 32, e faça slice se String.count(s) > limit.",
      "checks": [
        "Normaliza e fatia para o comprimento limitado (\"tour-of-kuroba\")",
        "Limita maxLen muito pequeno para cima até 4 e mantém slugs curtos intactos"
      ]
    },
    "50": {
      "title": "Rotação de Arquivos e Timestamps (Std.IO, Std.Time)",
      "summary": "Persista logs formatados no sistema de arquivos, leia-os de volta e limpe arquivos vazios.",
      "body": "<p><code>Std.IO</code> oferece persistência síncrona de arquivos (<code>filePaste</code>, <code>filePasteLn</code>, <code>fileAppend</code>, <code>fileCopy</code>, <code>fileExists</code>, <code>fileKill</code>), e <code>Std.Time.format(ms)</code> formata milissegundos como <code>\"MM:SS\"</code>.</p>\n      <p><strong>Desafio:</strong> Importe <code>Time</code>, <code>IO</code> e <code>String</code> de <code>Std</code> e escreva <code>archiveEvents(ivar path, ivar events)</code> onde cada elemento de <code>events</code> é <code>{ ms, tag }</code>:</p>\n      <ul>\n        <li>Se <code>events.count() == 0</code>, exclua <code>path</code> com <code>IO.File.kill</code> e retorne <code>\"\"</code>.</li>\n        <li>Caso contrário, escreva as entradas formatadas como <code>\"[MM:SS] TAG\"</code> (com <code>tag</code> em maiúsculas), unidas por <code>\" | \"</code>, em <code>path</code> e retorne a string lida de volta via <code>IO.File.copy(path)</code>.</li>\n      </ul>",
      "hint": "Trate events.count() == 0 primeiro com IO.File.kill(path); caso contrário, construa uma lista de entradas \"[MM:SS] TAG\", una com \" | \", persista via IO.File.paste e retorne IO.File.copy(path).",
      "checks": [
        "Grava entradas de log formatadas em disco e limpa quando chamado com eventos vazios"
      ]
    },
    "51": {
      "title": "Geração Procedural com Semente e Persistência JSON (Std)",
      "summary": "Gere tabelas de saque reproduzíveis com Random.seed e faça ida e volta de estado através de Json.",
      "body": "<p><code>Std.Random</code> desacopla a aleatoriedade determinística de jogos de <code>Math</code>, enquanto <code>Std.Json</code> analisa, valida, formata e persiste dados estruturados:</p>\n      <pre><code class=\"language-kuroba\">import Std ~Random;\nimport Std ~Json;\nRandom.seed(99);\nJson.isValid(\"{\"ok\":true}\"); ~~ TRUE</code></pre>\n      <p><strong>Desafio:</strong> Importe <code>Random</code> de <code>Std</code> e <code>Json</code> de <code>Std</code> e escreva <code>loadOrGenerateLoot(ivar rawJson, ivar seedVal)</code>:</p>\n      <ul>\n        <li>Se <code>rawJson</code> não for nulo e for JSON válido (<code>Json.isValid</code>), retorne <code>Json.parse(rawJson)</code>.</li>\n        <li>Caso contrário, inicialize a semente do PRNG com <code>seedVal</code>, embaralhe <code>[\"Ruby\", \"Sapphire\", \"Emerald\", \"Topaz\"]</code> no local, sorteie <code>gold = Random.int(50, 150)</code> e retorne <code>Json.stringify({ gold: gold, firstGem: deck[0] })</code>.</li>\n      </ul>",
      "hint": "Teste !(rawJson is NULL) && Json.isValid(rawJson) primeiro; caso contrário, defina a semente, embaralhe a lista de 4 gemas, sorteie gold e serialize com stringify.",
      "checks": [
        "Analisa JSON válido em uma Table e usa fallback para JSON inválido/NULL"
      ]
    },
    "52": {
      "title": "Grande Final: O Motor de Masmorra do Corvo",
      "summary": "Chefe Final (52/52): Projete um motor completo de inventário de RPG salvável a partir da especificação!",
      "body": "<p><strong>Especificação do Chefe Final:</strong> Combine POO, sobrecarga de operadores, segurança selada, exceções e bibliotecas padrão em um motor de salvamento funcional:</p>\n      <ol>\n        <li>Declare a global selada <code>lastVaultDigest = \"NONE\"</code> e importe <code>Path</code> e <code>Json</code> de <code>Std</code>.</li>\n        <li><strong>Classe de Valor <code>Shard(element, power)</code></strong>:\n          <ul>\n            <li>Campos tipados <code>element</code> (<code>String</code>) e <code>power</code> (<code>Int</code>).</li>\n            <li><code>operator +</code>: fusão do mesmo elemento adiciona um <strong>bônus de sinergia +10</strong> (<code>Shard(this.element, this.power + other.power + 10)</code>); elementos distintos combinam-se como <code>Shard(~\"{this.element}/{other.element}\", this.power + other.power)</code>.</li>\n            <li><code>operator ==</code> comparando ambos os campos, e <code>toString()</code> retornando <code>~\"{this.element}:{this.power}\"</code>.</li>\n          </ul>\n        </li>\n        <li><strong>Exportação do Cofre <code>exportVault(rawPath, shards, bonusFn = 0)</code></strong>:\n          <ul>\n            <li>Se <code>shards</code> estiver vazia, lance <code>\"Empty vault\"</code>.</li>\n            <li>Funda todos os shards da esquerda para a direita com <code>+</code> e depois some <code>bonusFn()</code> (aceitando um número ou uma função de 0 argumentos via <code>~Function</code>!) a <code>fused.power</code>.</li>\n            <li>Extraia o nome do arquivo via <code>Path.basename(rawPath)</code>, armazene <code>[String]fused</code> em <code>lastVaultDigest</code> (selado novamente!), persista <code>{ core: lastVaultDigest, power: fused.power }</code> com <code>Json.write</code> e retorne <code>Json.read(fileName)</code>.</li>\n          </ul>\n        </li>\n      </ol>",
      "hint": "Comece com fused = shards[0] e percorra 1..shards.count()-1 fazendo fused = fused + shards[i]. Anote bonusFn como ivar~Function bonusFn = 0 para que bonusFn() funcione uniformemente, e desbloqueie lastVaultDigest antes de escrever.",
      "checks": [
        "Shard operator+ concede +10 de sinergia para o mesmo elemento e combina elementos distintos",
        "exportVault lança \"Empty vault\" ao receber uma lista vazia",
        "Persiste JSON, coage bonusFn e sela novamente lastVaultDigest"
      ]
    },
    "53": {
      "title": "Selamento contado e infinito (.unlock(n) / .lock(~))",
      "summary": "Conceda N escritas com unlock(n), empilhe travas com lock(n) ou ative acesso infinito com ~.",
      "body": "<p>Passe uma contagem entre parênteses após <code>unlock</code> ou <code>lock</code> para controlar escritas ou camadas de trava:</p><ul><li><code>x.unlock(n);</code> libera <code>n</code> escritas antes de selar automaticamente.</li><li><code>x.lock(n);</code> empilha <code>n</code> travas (removidas por <code>n</code> unlocks ou <code>unlock(n)</code>).</li><li><code>x.unlock(~);</code> libera escritas infinitas até <code>x.lock;</code>; <code>x.lock(~);</code> resiste a unlocks finitos até <code>x.unlock(~);</code>.</li></ul><p><strong>Desafio:</strong></p><ul><li>Declare <code>isealed score = 0;</code> e use <code>score.unlock(2);</code> para definir <code>10</code> e depois <code>25</code> (deve terminar selada).</li><li>Declare <code>isealed vault = 1;</code>, aplique <code>vault.unlock(~);</code>, atualize para <code>2</code> e <code>9</code>, e sele novamente com <code>vault.lock;</code>.</li></ul>",
      "hint": "Use score.unlock(2); seguido de duas atribuições. Para vault, vault.unlock(~); libera escritas ilimitadas até vault.lock;.",
      "checks": [
        "Usa unlock(2) contado e unlock(~) infinito",
        "score termina em 25 e selada",
        "vault termina em 9 e selada"
      ]
    },
    "54": {
      "title": "Tipo Range e variáveis limitadas",
      "summary": "Crie intervalos inclusivos (0..100, 0..~), teste pertinência com in e restrinja variáveis numéricas.",
      "body": "<p><code>Range</code> é um tipo de primeira classe para intervalos inclusivos, com <code>~</code> para limites abertos (<code>.min</code> e <code>.max</code> retornam <code>NULL</code> quando abertos):</p><pre><code class=\"language-kuroba\">ivar~Range zone = 0..100;\nivar~Range openHi = 10..~;\npasteLn(42 in zone);     ~~ TRUE\npasteLn(openHi.max);     ~~ NULL\n\nivar~Int[zone] hp = 80;  ~~ Lança RangeError fora de 0..100</code></pre><p><strong>Desafio:</strong></p><ul><li>Declare <code>ivar~Range safe = 1..50;</code> e <code>ivar~Range high = 51..~;</code>.</li><li>Declare <code>ivar~Bool inSafe = 25 in safe;</code> e <code>ivar~Bool inHigh = 80 in high;</code>.</li><li>Declare uma variável limitada <code>ivar~Int[safe] level = 10;</code> e atualize para <code>40</code>.</li></ul>",
      "hint": "Use ivar~Int[safe] level = 10; e depois level = 40;.",
      "checks": [
        "Usa literais Range (..), in e restrição [safe]",
        "Testes de pertinência e limite aberto .max == NULL",
        "level vale 40 e respeita os limites de safe"
      ]
    },
    "55": {
      "title": "Comparações encadeadas e ternário (? :)",
      "summary": "Encadeie comparações no estilo Python (1 <= x < 10) e escolha valores inline com cond ? a : b.",
      "body": "<p>Kuroba suporta comparações encadeadas (operandos do meio são avaliados apenas uma vez) e o operador ternário associativo à direita:</p><pre><code class=\"language-kuroba\">ivar temp = 22;\nivar ok = 18 <= temp <= 25;                    ~~ TRUE\nivar label = temp >= 30 ? \"Hot\" : temp >= 18 ? \"Mild\" : \"Cold\";</code></pre><p><strong>Desafio:</strong> Com <code>ivar score = 85;</code>:</p><ul><li>Calcule <code>ivar~Bool passing = 60 <= score <= 100;</code> com comparação encadeada.</li><li>Calcule <code>ivar~String rank</code> com ternários encadeados: <code>\"S\"</code> se <code>score >= 90</code>, <code>\"A\"</code> se <code>score >= 80</code>, senão <code>\"B\"</code>.</li></ul>",
      "hint": "Escreva 60 <= score <= 100 para passing, e score >= 90 ? \"S\" : score >= 80 ? \"A\" : \"B\" para rank.",
      "checks": [
        "Usa comparação encadeada e ternário ? :",
        "passing é TRUE e rank é \"A\""
      ]
    },
    "56": {
      "title": "Coalescência nula (??, ??=) e encadeamento opcional (?.)",
      "summary": "Defina valores padrão para NULL sem sobrescrever 0 ou FALSE, e acesse objetos anuláveis com segurança via ?.",
      "body": "<p>Três operadores tornam o tratamento de <code>NULL</code> conciso e seguro:</p><ul><li><code>a ?? b</code> retorna <code>a</code> salvo se for estritamente <code>NULL</code> (preserva <code>0</code>, <code>\"\"</code> e <code>FALSE</code>).</li><li><code>x ??= b</code> atribui <code>b</code> apenas se <code>x</code> for <code>NULL</code>.</li><li><code>obj?.prop</code>, <code>list?.[0]</code> e <code>fn?.()</code> curto-circuitam para <code>NULL</code> quando o alvo for <code>NULL</code>.</li></ul><p><strong>Desafio:</strong></p><ul><li>Declare <code>ivar player = NULL;</code> e <code>ivar dmg = player?.weapon?.damage ?? 5;</code>.</li><li>Declare <code>ivar zero = 0 ?? 99;</code> (deve permanecer <code>0</code>).</li><li>Declare <code>ivar tag = NULL;</code>, aplique <code>tag ??= \"guest\";</code> e depois <code>tag ??= \"other\";</code> (deve permanecer <code>\"guest\"</code>).</li></ul>",
      "hint": "player?.weapon?.damage resulta em NULL, então ?? 5 retorna 5. tag ??= \"other\" é ignorado porque tag já não é NULL.",
      "checks": [
        "Usa ?., ?? e ??=",
        "dmg é 5, zero permanece 0 e tag é \"guest\""
      ]
    },
    "57": {
      "title": "Cláusulas else em laços e intervalos infinitos (0..~)",
      "summary": "Execute lógica de fallback quando um laço termina sem break, e itere intervalos abertos até break.",
      "body": "<p>Todo laço <code>for</code>, <code>for ... in</code> ou <code>while</code> aceita um bloco <code>else</code> executado <strong>somente se nenhum <code>break;</code> ocorreu</strong>. Você também pode iterar sobre <code>0..~</code> como contador infinito até <code>break;</code>:</p><pre><code class=\"language-kuroba\">for (ivar n in 0..~) then\n    if (n == 4) then break; end\nend</code></pre><p><strong>Desafio:</strong></p><ul><li>Percorra <code>for (ivar i in 1..5)</code> buscando <code>99</code>: no bloco <code>else</code>, defina <code>status = \"missing\";</code>.</li><li>Percorra <code>for (ivar n in 1..~)</code> acumulando <code>sum += n</code> e saia assim que <code>n == 4</code> (<code>sum</code> deve ser <code>10</code>).</li></ul>",
      "hint": "No segundo laço, some n em sum ANTES de testar if (n == 4) then break; end.",
      "checks": [
        "Usa for ... else e intervalo aberto ..~",
        "status é \"missing\" e sum é 10"
      ]
    },
    "58": {
      "title": "Desestruturação de List, Table e instâncias",
      "summary": "Desempacote elementos e propriedades com [...], {...}, curinga ~, renomeação as, padrões e ..rest.",
      "body": "<p>Declarações com desestruturação desempacotam listas, tabelas e instâncias em uma única linha (com <code>ivar</code>, <code>iconst</code> ou <code>isealed</code>):</p><pre><code class=\"language-kuroba\">ivar [~, second, ..tail] = [10, 20, 30, 40];\nivar { name as heroName, hp = 100, pos as [x, y] } = player;</code></pre><p><strong>Desafio:</strong></p><ul><li>De <code>ivar nums = [10, 20, 30, 40];</code>, desestruture <code>[~, second, ..rest]</code>.</li><li>De <code>ivar user = {\"name\": \"Kuro\", \"pos\": [3, 7]};</code>, desestruture <code>{ name as alias, role = \"player\", pos as [px, py] }</code>.</li></ul>",
      "hint": "Use ivar [~, second, ..rest] = nums; e ivar { name as alias, role = \"player\", pos as [px, py] } = user;.",
      "checks": [
        "Usa ~, ..rest e as na desestruturação",
        "A desestruturação de lista gera second=20 e rest.count()==2",
        "A desestruturação aninhada gera alias, role, px e py"
      ]
    },
    "59": {
      "title": "Funções com retorno múltiplo (return a, b;)",
      "summary": "Retorne vários valores separados por vírgula e desempacote-os diretamente em variáveis.",
      "body": "<p>Funções (incluindo <code>async function</code>) podem retornar múltiplos valores com <code>return a, b;</code>:</p><ul><li><code>ivar x, y = getPos();</code> desempacota cada valor em ordem.</li><li><code>ivar first = getPos();</code> captura apenas o primeiro valor.</li><li>Declarar mais variáveis do que valores retornados copia o último valor (emitindo um aviso em execução).</li></ul><p><strong>Desafio:</strong></p><ul><li>Escreva <code>function divmod(ivar a, ivar b)</code> retornando <code>a / b, a % b;</code>.</li><li>Desempacote <code>ivar q, r = divmod(17, 5);</code> e capture <code>ivar onlyQ = divmod(17, 5);</code>.</li></ul>",
      "hint": "Use return a / b, a % b; em divmod, depois ivar q, r = divmod(17, 5);.",
      "checks": [
        "Usa return múltiplo com vírgula",
        "q == 3, r == 2 e onlyQ == 3"
      ]
    },
    "60": {
      "title": "Guardas em uma linha e filtragem for (iconst ...)",
      "summary": "Escreva guardas concisas sem then/end, variáveis de loop somente leitura e compreensões filtradas com skip.",
      "body": "<p>Guardas de uma única instrução podem ser escritas em <strong>uma linha</strong> sem <code>then</code> nem <code>end</code>. Condições complexas exigem parênteses, flags simples não:</p><pre><code class=\"language-kuroba\">if (score &lt; 0) return 0;\nif !active skip;</code></pre><p>Em loops <code>for ... in</code> e compreensões, declare variáveis somente leitura com <code>iconst</code> e filtre com <code>skip</code>.</p><p><strong>Desafio:</strong> Escreva <code>filterPositiveDoubles(ivar nums)</code> usando <code>if (nums == NULL) return [];</code> e <code>for (iconst n in nums)</code> com <code>skip</code> para dobrar apenas números <code>&gt; 0</code>.</p>",
      "hint": "Comece com if (nums == NULL) return []; e depois return for (iconst n in nums) then if (n > 0) then n * 2 else skip; end end;",
      "checks": [
        "Usa guarda if em uma linha sem then/end",
        "Usa for (iconst ...) com filtragem skip",
        "Trata NULL e filtra/dobra valores positivos"
      ]
    },
    "61": {
      "title": "Métodos modernos de List & Table + Shorthand",
      "summary": "Ordene e edite listas com sort/splice/slice, gerencie chaves de Table e use shorthand { chave }.",
      "body": "<p>Listas suportam <code>.sort()</code>, <code>.reverse()</code>, <code>.splice(start, deleteCount?, ...items)</code>, <code>.shift()</code>, <code>.removeAt(i)</code>, <code>.slice(a, b)</code> e <code>.indexOf(val)</code>.</p><p>Tables suportam <code>.keys()</code>, <code>.values()</code>, <code>.delete(key)</code>, <code>.clear()</code> e <strong>shorthand</strong> (<code>{ name, score }</code>).</p><p><strong>Desafio:</strong> Escreva <code>normalizeScores(ivar scores, ivar owner)</code> ordenando <code>scores</code>, removendo o menor com <code>.shift()</code>, inserindo <code>100</code> no índice <code>0</code> com <code>.splice(0, 0, 100)</code>, criando <code>{ owner, scores, temp: TRUE }</code>, deletando <code>\"temp\"</code> e retornando a Table.</p>",
      "hint": "Chame scores.sort(); scores.shift(); scores.splice(0, 0, 100); depois ivar report = { owner, scores, temp: TRUE }; report.delete(\"temp\"); return report;",
      "checks": [
        "Usa .sort(), .shift(), .splice() e .delete()",
        "Retorna a Table report normalizada com 2 chaves"
      ]
    },
    "62": {
      "title": "Expressões de parâmetros padrão",
      "summary": "Avalie qualquer expressão padrão: negativos, floats, coleções novas e referências a parâmetros anteriores.",
      "body": "<p>Parâmetros padrão aceitam <strong>qualquer expressão</strong> (negativos, floats, <code>[]</code>/<code>{}</code> novos a cada chamada ou referências a parâmetros anteriores). Passar <code>NULL</code> preserva <code>NULL</code>.</p><p><strong>Desafio:</strong> Escreva <code>createHero(ivar power = 10, ivar crit = power * 1.5, ivar loot = [])</code> adicionando <code>\"Coin\"</code> em <code>loot</code> e retornando <code>{ power, crit, loot }</code>.</p>",
      "hint": "Declare os padrões na assinatura, faça loot.push(\"Coin\"); e return { power, crit, loot };.",
      "checks": [
        "Usa expressões padrão com power e um [] novo",
        "Avalia padrões novos a cada chamada sem mutação compartilhada"
      ]
    },
    "63": {
      "title": "Diretórios, durações e helpers de texto",
      "summary": "Gerencie diretórios com Std.IO.Dir, converta durações com Std.Time.convert e formate com Std.String.",
      "body": "<p><code>Std.IO</code> é dividido em <code>Std.IO.File</code> e <code>Std.IO.Dir</code>. <code>Std.Time</code> converte durações (<code>\"1h30m\"</code>) via <code>Time.toSeconds</code> / <code>Time.toMs</code>, e <code>Std.String</code> oferece <code>padStart</code>, <code>padEnd</code> e <code>isBlank</code>.</p><p><strong>Desafio:</strong> Importe <code>File</code> e <code>Dir</code> de <code>Std.IO</code>, mais <code>Time</code> e <code>String</code> de <code>Std</code>. Escreva <code>formatSession(ivar id, ivar ttl)</code> retornando <code>\"INVALID\"</code> se <code>String.isBlank(ttl)</code>, ou <code>~\"{padded}:{[Int]secs}s\"</code> com <code>padStart</code> (4 zeros) e <code>Time.toSeconds</code>.</p>",
      "hint": "Teste if (String.isBlank(ttl)) return \"INVALID\"; depois String.padStart([String]id, 4, \"0\") e Time.toSeconds(ttl).",
      "checks": [
        "Usa String.isBlank, String.padStart e Time.toSeconds",
        "Formata sessões e rejeita TTLs em branco"
      ]
    },
    "64": {
      "title": "Persistência nativa .kdat (Std.Data.Kdat)",
      "summary": "Salve e leia dados estruturados em arquivos binários .kdat com CRC32 e metadados instantâneos na linha 1.",
      "body": "<p><code>Std.Data.Kdat</code> é o formato nativo do Kuroba com suporte binário <strong>CRC32</strong> (<code>Kdat.write</code>), texto legível (<code>Kdat.writeTxt</code>) e leitura instantânea de metadados (<code>Kdat.meta(path)</code>).</p><p><strong>Desafio:</strong> Importe <code>Kdat</code> de <code>Std.Data</code> e escreva <code>saveAndInspect(ivar path, ivar payload, ivar tag)</code> salvando <code>payload</code> com metadados <code>tag</code> via <code>Kdat.write</code> e retornando <code>{ meta: Kdat.meta(path), data: Kdat.read(path) }</code>.</p>",
      "hint": "Chame Kdat.write(path, payload, tag); e depois return { meta: Kdat.meta(path), data: Kdat.read(path) };.",
      "checks": [
        "Usa Kdat.write, Kdat.meta e Kdat.read",
        "Faz round-trip binário CRC32 .kdat e extrai metadados"
      ]
    }
  }
});
