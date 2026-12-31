<img src="docs/readme/banner_en.jpg" width="100%" alt="ai-delivery-chaos — Delivery Chaos, a 3D web game of robots that learn by falling. Solo personal project, Dec 2026, built with an AI coding tool (Claude), web game. 0 to 83% delivered (table robot, day 1 vs day 30), 4 robots (four legs, two legs, wheel, stilts), no server (physics and training in the browser)">

<div align="center">

![JavaScript](https://img.shields.io/badge/JavaScript-no_framework-F7DF1E?logo=javascript&logoColor=black) ![WebAssembly](https://img.shields.io/badge/WebAssembly-C_physics_and_learning-654FF0?logo=webassembly&logoColor=white) ![three.js](https://img.shields.io/badge/three.js-r160-000000?logo=threedotjs&logoColor=white) ![PPO](https://img.shields.io/badge/reinforcement_learning-own_PPO-555555) ![Node.js](https://img.shields.io/badge/Node.js-14_automated_tests-339933?logo=nodedotjs&logoColor=white) ![GitHub Pages](https://img.shields.io/badge/GitHub_Pages-deployed-222222?logo=github&logoColor=white)

**Play it → [moriochoradio.github.io/ai-delivery-chaos](https://moriochoradio.github.io/ai-delivery-chaos/)**

[한국어](README.md) | **English**

</div>

> [!IMPORTANT]
> A solo personal project about watching an AI grow as it learns. The code and docs were made with an AI coding tool (Claude); what I did and what AI did are listed [below](#work-split-with-ai). The robots walk with neural networks that were really trained, but with [built-in help](#3-how-i-built-it) such as points for moving forward. Coins are only numbers inside the game and the customers are made up. The game's interface is in Korean.

## At a glance

<table>
<tr><th width="130" align="left">Intent</th><td>A game where legged robots learn to deliver by falling, and the stars they earn by day become the scoring rule for practice at night</td></tr>
<tr><th align="left">Period · Team</th><td>30 – 31 Dec 2026 · solo (10 commits before this README rewrite)</td></tr>
<tr><th align="left">Stack</th><td>Physics and reinforcement learning (PPO) in C compiled to WebAssembly · JavaScript (no framework) · Web Worker · three.js r160 · Node.js built-in test runner · GitHub Pages</td></tr>
<tr><th align="left">My role</th><td><b>Chose this game from the AI's proposals, created the public repository and deployed it on GitHub Pages</b></td></tr>
<tr><th align="left">Key results</th><td>On 200 mixed alleys not used in training, delivery success rose from <b>0%</b> on day 1 to <b>83%</b> for Sangdari, <b>84%</b> for Seongkeumi, <b>45%</b> for Gulleongi and <b>73%</b> for Jangdae on day 30 (2.5 kg box, middle difficulty)<br>Adding a signal light at the lift took the four-legged robot from passing <b>43% to 95%</b> of lift alleys (measured during development, 60 – 100 runs per cell)<br><b>12 automated tests</b> that need no install pass (run on 2026-12-31)</td></tr>
</table>

<p align="center">
<a href="#1-why-i-built-it">Why I built it</a> ·
<a href="#2-what-it-does">What it does</a> ·
<a href="#3-how-i-built-it">How I built it</a> ·
<a href="#4-results-and-limits">Results and limits</a> ·
<a href="#5-review">Review</a> ·
<a href="#code-and-running-it">Code and running it</a>
</p>

## 1. Why I built it

I picked it from a set of ideas for games where you watch an AI learn and grow. The aim was that accidents caused by clumsy robots are the show, and the stars lost in those accidents become the next lesson.

| Problem | Today | This project |
|---|---|---|
| **Scripted&nbsp;motion** | If a fall is animated in advance, it always looks the same | Falling, slipping and recovering all come out of the physics. No motion is scripted |
| **Pretend&nbsp;learning** | Growth that only raises a number does not mean real skill | Each night the browser really trains the neural network, and measures before and after on the same 24 test alleys |
| **Outside&nbsp;services** | Training on a server takes a connection and costs money | Physics and training both run in the browser. No install and no login |

## 2. What it does

Robots carry parcels through hillside alleys with stairs, ice, planks and a dog. Three delivery slips arrive each day, and you choose a robot for each one by looking at what the customer wants and the route. At night the robots practice with the stars they got that day, and the lower the stars, the longer the practice.

<img src="docs/images/delivery.gif" width="100%" alt="Animation. Sangdari, a dining table on four legs, stumbles over a dog, then climbs the stairs and brings the box to the customer at the door">

<img src="docs/readme/screens_en.jpg" width="100%" alt="Three game screens. 1 The four robots: from the left, Sangdari, a table on four legs; Seongkeumi, an icebox with two boots; Gulleongi, a milk crate with one big wheel and one leg; Jangdae, a mailbox on bamboo legs. 2 Delivered: Sangdari reaches the customer at the green door after the stairs. 3 The deployed page: day 1 delivery slips and a one-star review on the left, a flat drawing of the alley with Sangdari on the right">

<p align="center"><sub>The animation and pictures 1 and 2 were framed and shot with the game's drawing code. 3 is the deployed page on 2026-12-31, opened in a browser that cannot do 3D (WebGL), so it shows the flat view.</sub></p>

| User | What they can do |
|---|---|
| **Someone sending robots** | Choose a robot for each slip and get stars and a review. The counts and times in a review are measured from that delivery |
| **Someone making trouble** | Make it rain, throw banana peels, blow a gust or let the dog out during a delivery. A big disaster costs stars but brings in show money |
| **Someone raising robots** | Buy shoes, straps, bubble wrap and a helmet, and pick obstacles in the practice yard. Put day 1 and day 30 side by side in one alley, and replay the worst deliveries from the wall of shame |

<details><summary>Controls</summary>Drag the alley to turn the view, and zoom with the wheel or two fingers. Everything else is done with buttons.</details>

## 3. How I built it

The physics and the training are written in C and compiled to WebAssembly. The program used for training in advance and the browser share the same C code, so the night practice in the game is the same training, not an imitation.

```mermaid
flowchart LR
    R[Chosen from proposals<br/>Delivery Chaos] --> A[Alley and four robots<br/>physics at 200 steps a second]
    A --> B[Sense<br/>tilt · joints · ground]
    B --> C[Neural network<br/>hidden 128 · 64]
    C --> D[Move the joints<br/>40 times a second]
    D --> A
    A --> E[Stars<br/>speed · box · manners]
    E --> F[Night practice PPO<br/>Web Worker]
    F --> G[24 test alleys<br/>undo if worse]
    G --> C
    A --> P[Deploy<br/>GitHub Pages]
    classDef mine fill:#FFFFFF,stroke:#C8322B,stroke-width:3px,color:#C8322B
    classDef plain fill:#FFFFFF,stroke:#9AA0A8,stroke-width:1px,color:#2B3038
    class R,P mine
    class A,B,C,D,E,F,G plain
```

<p align="center"><sub>Thick red border = steps I decided or did · gray = parts made with the AI coding tool (Claude)</sub></p>

**How they learn.** A robot looks at 78 – 103 values such as body tilt, joints, force on the feet and ground height around it, and decides how far to bend 5 – 12 joints. As time passes, the box gets hurt or a flower bed is stepped on, points come off in proportion to what the customer cares about. The dog has its own small neural network, bred by selection over 60 generations of 64 dogs. "Day N" is a name for a share of the training done in advance (60 to 155 million steps per robot), and robots on their first day at work start at about day 5 – 10.

**Built-in help.** They did not learn from stars alone. Help included points for moving forward, a small reward for lifting the feet, starting with easy alleys, applying the stars gently at first, showing a steady beat, a small penalty for standing still, and repeating only the weak spots. No force lifts them back up. The full list is in [how they learn](docs/how-it-works.md#도와준-것) (in Korean).

### Work split with AI

| | Work |
|---|---|
| **AI&nbsp;coding&nbsp;tool** | Proposing game ideas, designing the rules, the physics and training code, robots and alleys, the screens, training and measuring, automated tests, pictures and docs, and this README rewrite. All 10 commits carry a Claude co-author line |
| **Me** | Chose this game from the AI's proposals, created the public repository, and turned on GitHub Pages to deploy it |

<table>
<tr><th width="90" align="left">Situation</th><td>When night practice used only that day's route, success on that route went from 0% to 100% overnight, but the robots forgot other routes and were no better after five days.</td></tr>
<tr><th align="left">Action</th><td>Commit <code>b2a71c0</code> gave about a third of the 48 parallel runs to that day's route and mixed all kinds in the rest. It also uses an average of the networks along the way, and goes back to yesterday's network if the test score drops by more than 12 points.</td></tr>
<tr><th align="left">Result</th><td>After five nights, on 60 sixth-day routes, Sangdari went from <b>33% to 68%</b>, Gulleongi from 37% to 50% and Jangdae from 10% to 40%. Seongkeumi fell from 43% to 35% (measured once per robot).</td></tr>
</table>

## 4. Results and limits

Delivery success on day 30, measured over 200 runs per cell in alleys not used in training, with a 2 kg box at the middle of three difficulties. Other routes and difficulties are in the [measured numbers](docs/results.md) (in Korean).

| Route | Sangdari (four legs) | Seongkeumi (two legs) | Gulleongi (wheel) | Jangdae (stilts) |
|---|---|---|---|---|
| Stairs&nbsp;up | 100% | 93% | 57% | 100% |
| Wind | 100% | 100% | 98% | 71% |
| Lift | 93% | 95% | 91% | 86% |
| Dog | 75% | 93% | 61% | 92% |
| Mixed&nbsp;alley&nbsp;(all) | **85%** | **82%** | **57%** | **75%** |

| Item | Result |
|---|---|
| Growth&nbsp;by&nbsp;day | 200 mixed alleys, 2.5 kg box: all four at 0% on day 1, then 83 · 84 · 45 · 73% on day 30. Measured again on 2026-12-31 with the networks shipped in the game, with the same values. It differs from the table above because the box weight and the network files differ (uncompressed above, compressed in the game) |
| Effect&nbsp;of&nbsp;customers | After 4 million more steps with only hurried customers, Sangdari's time through a mixed alley went from 10.6 to 7.2 seconds. After the same training Gulleongi could not finish a single one (alleys without the dog and lift, trained once each) |
| Automated&nbsp;tests | `node --test`: 7 for physics and networks and 5 for delivery rules, **12 pass** (Node 22, 2026-12-31). The 2 page tests need an install and were not run for this rewrite |

> [!WARNING]
> **Limits** — Each robot was trained only once, so training again would change the numbers. Gulleongi is weak on stairs and climbs the tallest ones (17 cm a step) only 11% of the time. Learning from customers who love their flower beds did not cure stepping on them. The browser used for this rewrite has no WebGL, so whether the 3D runs smoothly was not seen, and sound and real phones were not checked either.

## 5. Review

Small differences in the scoring rule changed the walk a lot. Before lifting the feet was rewarded, the four-legged robot climbed only 32% of the stairs, and 97% after (measured during development, 60 – 100 runs per cell). On the other hand, raising the flower-bed penalty 3.5 times made Sangdari fall while dodging, and its success on flower-bed routes dropped from 100% to 18%.

**If I did it again**, I would first train each robot several times to see how much the numbers vary, and then take another try at avoiding flower beds and at Gulleongi's stairs.

## Code and running it

| Location | Contents |
|---|---|
| [`src/c/`](src/c) | Physics, robot bodies, alleys, scoring, neural network and training. [`src/chaos.wasm.js`](src/chaos.wasm.js) holds it compiled to WebAssembly |
| [`src/house.js`](src/house.js) · [`src/worker.js`](src/worker.js) | Customers, stars, reviews, saving · the Web Workers for night practice (1 – 3 depending on the device) |
| [`src/render.js`](src/render.js) · [`src/flat.js`](src/flat.js) | 3D view · flat view when there is no WebGL |
| [`data/brains.js`](data/brains.js) · [`tools/`](tools) · [`tests/`](tests) | Pre-trained networks and dogs · training and exam tools · 14 automated tests |

```bash
git clone https://github.com/MoriochoRadio/ai-delivery-chaos.git
cd ai-delivery-chaos
python3 -m http.server                                      # then http://localhost:8000
node --test tests/sim.test.cjs tests/house.test.cjs         # 12 tests that need no install
```

Playing needs only a browser; there is nothing to install or build and no key. The page tests (`npm run test:page`) need `npm install` and xvfb on Linux, and training again needs clang.

## More

| Document | Contents |
|---|---|
| [How&nbsp;they&nbsp;learn](docs/how-it-works.md) | Physics, networks, scoring, all the help given, commands to train again (in Korean) |
| [Measured&nbsp;numbers](docs/results.md) | 15 routes × 3 difficulties, growth by day, differences by customer, what did not work (in Korean) |
| [Project&nbsp;notes](docs/프로젝트_기록.md) | The entire previous README (in Korean) |

<sub>Customers and review texts are made up · no outside AI service · 3D drawing by [three.js](https://threejs.org) r160 (MIT); the Gasoek One and Nanum Gothic fonts (OFL) are loaded from Google Fonts · code [MIT License](LICENSE) · third-party [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md)</sub>
