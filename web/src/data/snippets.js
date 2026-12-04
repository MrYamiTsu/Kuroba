export const SNIPPETS = [
        {
          title: 'Hello, Kuroba!',
          raw: `~~ Welcome to Kuroba
ivar target = "World";
pasteLn(~"Hello {target}!");`,
          output: 'Hello World!'
        },
        {
          title: 'Variables & Atomic Swap',
          raw: `~~ Hybrid typing & atomic swap
ivar a = 10;
ivar b = 99;
a <-> b;

ivar~String score = a;
pasteLn(~"New value: {score}");`,
          output: 'New value: 99'
        },
        {
          title: 'Sealed Variables (isealed)',
          raw: `~~ Sealed protection with one-shot unlock
isealed 👑 = "Arthur";

unlock 👑;
👑 = "Pendragon";

pasteLn(~"King: {👑}");`,
          output: 'King: Pendragon'
        },
        {
          title: 'Pattern Matching (switch)',
          raw: `~~ Clean branching with tilde fallback
ivar role = "admin";

switch role then
    case "admin" then
        pasteLn("Full access granted.");
        break;
    end
    case ~ then
        pasteLn("Guest session.");
    end
end`,
          output: 'Full access granted.'
        },
        {
          title: 'Loops & Skip',
          raw: `~~ Filtering iterations cleanly with skip
ivar total = 0;

for (ivar i = 1; i <= 5; i++) then
    if (i == 3) then skip; end
    total += i;
end

pasteLn(~"Sum without 3: {total}");`,
          output: 'Sum without 3: 12'
        },
        {
          title: 'Typed Collections',
          raw: `~~ Generic collections (List, Stack)
ivar~List<Int> scores = [10, 20, 30];
ivar total = 0;
for (ivar pts in scores) then
    total += pts;
end

pasteLn(~"Total score: {total}");`,
          output: 'Total score: 60'
        },
        {
          title: 'Classes & OOP',
          raw: `~~ Classes with C#-style constructors
class Player then
    public ivar name = "Hero";
    private ivar hp = 100;

    function Player(ivar name, ivar hp) then
        this.name = name;
        this.hp = hp;
    end

    function takeDamage(ivar dmg) then
        this.hp -= dmg;
        pasteLn(~"{this.name} took {dmg} dmg! (HP: {this.hp})");
    end
end

ivar p = Player("John", 80);
p.takeDamage(25);
pasteLn(~"Is Player? {p is Player}");`,
          output: 'John took 25 dmg! (HP: 55)\nIs Player? true'
        },
        {
          title: 'Closures & Lambdas',
          raw: `~~ First-class anonymous functions (~)
function makeMultiplier(ivar factor) then
    return function ~(ivar n) then
        return n * factor;
    end;
end

ivar triple = makeMultiplier(3);
pasteLn(~"Result: {triple(14)}");`,
          output: 'Result: 42'
        },
        {
          title: 'Function Hooks',
          raw: `~~ Intercept calls without editing source
function greet(ivar name) then
    return "Hello, " + name;
end

hook greet(ivar name) then
    return orig(name) + "!";
end

pasteLn(greet("Kuroba"));`,
          output: 'Hello, Kuroba!'
        },
        {
          title: 'Try / Catch Exceptions',
          raw: `~~ Trapping native errors as Tables
try
    ivar x = 100 / 0;
catch (ivar err) then
    pasteLn(~"[{err.eName}] {err.eContext}");
end`,
          output: '[MathError] Division by zero is undefined.'
        }
      ];
