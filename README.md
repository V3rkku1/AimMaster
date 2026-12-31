# AimMaster

3D first-person aim trainer in C + raylib. Playlist (30 / 60 / 120 s rounds, best + recent scores per mode):
Gridshot (3 targets, 3x3 grid), Spidershot (center / out), Microshot (3 small), Sixshot (6 at once),
Tracking (moving target, hold fire), Reflex (0.9 s targets, scored by reaction time), Site Clear (bots, below),
Strafe Track (ADAD target: bursts, stops, switches), Headshot Only (heads on bodies, a body hit is a miss),
Precision (Spidershot, target shrinks with the streak), Timed Grid (targets expire, faster as the streak grows), Target Switch (4 moving targets, 5 hits each), Spray Control, Counter-Strafe, Arena (1v1 to 5v5), Deathmatch and Team Deathmatch on your own server (online, below), 5v5 (you and four bots against five, attack and defend; online with friends), Skill Test (30 bots, one at a time), Match (first to 13, you alone against a bot team), Grenade Practice, and the Fortnite modes Creative, Edit Course, 90s Climb, Box Fight, Edit and Shoot.

Weapons like CS2 / Valorant: 1 rifle (or your custom gun), 2 pistol, 3 knife, 4 sniper; mouse wheel cycles, Q switches to the last one. Each switch plays a deploy animation, and you can fire once the gun is up (0.75 to 1.5 s by weapon, as in the two games; 0.25 s with recoil off). Knife out = faster running (250 vs 215 u/s). Knives: Karambit (index finger through the ring, blade out past the pinky; spins round the finger on draw and F inspect), Butterfly (blade and handles on real joints), M9 Bayonet, Dagger and Kukri, each with its own draw and inspect. Left click slashes (55 damage, alternating sides), right click stabs (200 = kill). Reach is 2.2 m, a knife kill gives +100 bonus and shows KNIFE in the kill feed. Pick models in the Inventory (below).
Hands are a rigged human hand and forearm (MakeHuman base mesh, CC0) with a sewn tactical glove, bare skin or tan glove, and a jacket sleeve. `assets/weapons/grips.py` fits every grip to the surface of the weapon, so the fingers close on it instead of passing through. Hand color: Gloves, Skin or Tan gloves (Loadout > Gloves). Slashes sweep across the view and leave a ribbon behind the blade, `src/knives.h` holds every knife move.
Weapon models are made by the script `assets/weapons/make.py` (Blender as a Python module): shapes, bevels, edge wear, a colour texture and a paint / roughness / metal mask. Only the shape of the AK-47 comes from outside (CC0, OpenGameArt). Knife sounds (slash, stab, draw, hit) are CC0 recordings from OpenGameArt. All embedded in the exe, credits in `assets/weapons/CREDITS.txt`. Clothes of the players on Realistic: "Tactical_Vest_male", "M_Trousers_01", "Shoes_Biker_Boots_male" by Mindfront and "mens_shirt_untuck" by Elvaerwyn, MakeHuman community, CC BY 4.0, changed.
Graphics (High): sun and sky lighting with a filmic tone curve, matte normal-mapped skin, plaster and concrete detail on walls and floors. Arena "Dust" is a sunlit sand-plaster room with a sky, closest to CS maps.
Site Clear plays on the seven maps under Combat: open sky, crates and containers, a painted bomb site and soft shadows at the foot of walls. Bots are animated mannequins (Quaternius Universal Animation Library, CC0) carrying the AKM: they hold it at low ready, shoulder it and aim at you when they see you (arms placed by two-bone IK), walk the way they strafe, flinch on a hit and drop it when killed. Their joints glow in your target color and turn red as they aim at you. You have 100 HP, a bot hit takes 34, and bots miss sometimes (more often while you move; harder bots hit more). Ctrl crouches: lower eyes to hide behind cover, slower and silent walking.
F inspects the gun. The hit sound rises in pitch with your streak. Results show a miss analysis (overflick % and left/right, high/low bias) and confetti on a new best. Every round is appended to `history.csv` (see Play below).
Settings: type a word to find anything. Settings > Game: countdown 0-3 s, round length, bot difficulty, map, custom map and its scale. Settings > Mouse shows the same feel in CS2 / Apex, Fortnite and Overwatch 2.
Modes page (top bar): three tabs, Aim Drills, Combat and Fortnite (TAB switches). Click a card to play it, or pick one with the arrow keys and press Enter.
Detailed rifle viewmodel with hands, 3D sound, modern menu, pause menu, hit markers/particles, tabbed settings (sens + cm/360, video, graphics quality MINIMAL/LOW/MEDIUM/HIGH/REALISTIC, gun model RIFLE/PISTOL/NONE, target color, gun/hit sounds, crosshair editor).

Sniper (slot 4): a green-stocked bolt-action AWP with scope and folded bipod. Right click zooms (2 levels: 40 and 10 degrees in CS2, 2.5x and 5x in Valorant), with a black scope overlay. Scoped sensitivity follows the zoom as in each game. After a shot you unscope, work the bolt (1.46 s, Valorant 1.67 s) and the scope comes back. One body shot kills in Site Clear.
Recoil (Settings > Weapons > Recoil): every gun kicks, spreads and recovers with the numbers of the game style you play, see "Movement and shooting" below. Off: aim drills shoot straight. In aim drills the first standing shot always goes exactly where you aim.
Kills on the map modes show a banner (Valorant style; the CS2 style shows a card per kill): a crest drops into a ring, one mark per kill in a chain (kills within 4 s, up to 5), the kill chime rises with the chain, gold for headshots, and the hit marker turns red. Guns sit closer and lower right so the barrel stays short of the crosshair.
HUD on the map modes: health, ammo with auto reload and R to reload early, and silhouettes of what you carry (layout per game style, see v4.4). Muzzle flashes light up the room on High.
Sounds: every gun has its own shots, made by `assets/sfx/make.py` from CC0 recordings (The Free Firearm Sound Library). Hits, kills, casings, bullets flying by, rounds and menus are synthesized by the same script. `src/snd.h` mixes them: see New in v7.0.

New in v9.9: **see a skin before you take it, and keep them all**.

- **Skins** of your games now come as pictures: your own gun wearing each of them. The page stays open, so click through as many as you like.
- **My imports** (Downloads, Loadout or Collection): every gun, knife, player and skin you ever imported, from every game. One click puts it on, without the importer. Delete what you do not want.

New in v9.8: **gun skins, a pistol, a knife, reload and footstep sounds from your games**.

- **Skin** on every gun, knife and player card of Downloads > From your games: the game's own other skins for it, put on the part they are made for. One after the other, so a gold magazine can go on a red rifle.
- **Pistol and knife**: held and moved like the built-in ones, in place of whichever you picked. **Reload and footstep** sounds too.
- **Turn**: barrel or blade the wrong way round? One click. Most come in the right way by themselves now.
- **Your own files**: `pistol.glb`, `knife.glb`, `reload.wav` and `step.wav` next to `AimMaster.exe`, switched on in Settings.

New in v9.7: **your games in AimMaster, with one button**.

- **Downloads > From your games** finds the Unreal Engine games on your computer and brings over a map, a player with their moves, a rifle, a sniper and the shot and kill sounds. All on one screen: a picture of every piece, change it, turn it off. See [From your games](#from-your-games-unreal-engine-imports).
- **Settings > Game > Imported player** switches the imported character on and off.

New in v9.6: **no more killcams, a better Deathmatch**.

- **Killcams are gone**: the replay from the killer's eyes, and the slow-motion bullet camera with its setting. After a death you see who it was, then you are back.
- **Back in 1.5 s** in Deathmatch (5.2 s before), online too. You come back with full magazines (you used to keep the half-empty ones), out of everybody's sight, about 14 to 28 m from the next enemy and looking along a way out. Shooting ends the spawn protection.
- **Change guns at any time** against bots: the buy key opens all guns, free. One click and the menu is gone. It works while you are dead too, and the gun stays until the round ends.
- **Bots** go where somebody is. From a spawn to the next fight: 5.3 s with 7 bots (8.0 before), 4.9 s with 10 (5.6), 4.5 s with 13 (4.8), measured with bots only, three minutes on each map.
- **Your place** is on top of the screen, and the results show the table of everybody.
- **Fix**: KILLED BY named the wrong bot when another one scored while you lay there.
- Shortcut: online the gun is still the one from your inventory, the host checks it.

New in v9.5: **everybody else holds the gun, stands and moves like in Valorant** (Valorant style), copied from two recordings of a replay seen from outside. This goes for bots, opponents, the killcam and online players.

- **From the hip**: upright, the stock in front of the shoulder, the gun below the chin, the face free, elbows down.
- **Down the sights**: the gun comes up to the eyes in 0.08 s, the head bows onto the stock, the elbows go out. You see it on online players too. Bots with a rifle or a sniper do it where they stand and shoot from the hip on the move.
- **Strafing**: the hips stay facing forward and the legs step wide to the side, instead of turning and running. The shoulders no longer swing with the steps, and the feet stay planted until the body has turned 70 degrees (50 before).
- **Jumping**: right knee up, left leg hanging. Shots move the body a quarter as much.
- **Drawing a pistol**: down to the holster, muzzle up beside the head, then both hands forward.
- **Fix**: the recordings are squeezed sideways to 4:3, which v9.3 and v9.4 did not take into account. All up and down movement of your own hands and guns was a third too big. On landing the view now dips 10 cm, not 13, and the gun drops 4 cm and tips 6 degrees.
- Estimates: the recordings show one rifle and one pistol, all others are held the same way. When bots aim down the sights is our own rule. Players online need v9.5 for others to see them aim.

New in v9.4: **guns move like in Valorant** (Valorant style), measured frame by frame in two more recordings, with the Vandal and the Sheriff.

- **Rifles**: on the run the gun comes 4 cm closer and 2 cm lower, dips twice in a 0.6 s loop and leans into a strafe. Standing still it does not move at all.
- **Pistols**: the same with less than half of the travel, and the same lean.
- **Jumping**: the gun lags down for a moment, rides up while you are in the air, and drops 6 cm with the muzzle down 8 degrees on landing. It is back after 0.5 s.
- **At a wall** the gun stays where it is, drawn in front of the wall. It is not lowered, pulled back or cut off; the run loop stops 0.07 s after the wall stops you.
- **Fix**: on the real layouts, where jumps are faster, every jump landed 20 % too hard for the hands.
- Checked by playing the same moves in the game: the Vandal is 3 to 12 px off on a screen 960 px wide, of up to 190 px of travel.
- Estimates: all long guns move like the Vandal and all pistols like the Sheriff. The recordings show no jump with a pistol (it uses the rifle's) and no grenade (it moves like a pistol). Down the sights a quarter of it is left.

New in v9.3: **your hands move like in Valorant** (Valorant style), traced frame by frame in a recording of the game.

- **Running**: both hands swing in their own 0.6 s loop, apart and down, the same in every direction. The knife does not lean into a strafe. Standing still they breathe in a 2 s loop.
- **Jumping**: the hands drop out of view at takeoff, come up high at the top, drop again on landing and settle. The view dips 13 cm for 0.17 s when you land (2 cm for 0.28 s before).
- **Speeding up**: half of the run speed after 0.1 s, all of it after 0.33 s (0.16 s before, a guess). Stopping keeps Riot's numbers.

New in v9.2: **bots that fight like players, your own bots, new gun sounds, seven maps, the gun stays out of walls**.

- **Deathmatch bots** run the map, look round corners, turn to noise, strafe, stop, shoot, crouch, reload out of sight and go for health packs. They fight each other too, with names, kills and deaths of their own: hold the scoreboard key for the table. The round ends when anybody gets to 40. Measured over a minute on each map: 4.1 to 5.2 m/s on average (1.5 to 3.1 before), standing about 0 to 7 % of the time (up to 50 % before).
- **Customize bots** (lobby, under BOTS): name, skill, look, gun and style (balanced, aggressive, careful) for 12 bots, a picture of each, shuffle, reset, and 3 to 15 bots in Deathmatch. In 5v5 the first four are your team, the next five the enemies. Enemies in 5v5 no longer all wear the same kit.
- **Gun sounds** are new, from the same CC0 recordings. Most of their weight was below 120 Hz, where headphones and small speakers play next to nothing; now it is a knock at 120 to 300 Hz with a sharp crack in front. The eleven guns of v9.0 have recordings of their own.
- **Hits, kills and the ace** have new sounds, made by the same script: each kill in a row is a note higher, five play a sting under an ACE banner. New ones for the line-up of the teams and for being the last one standing. All of them are our own.
- **Shooting**: the gun jumps back into the shoulder, harder for heavy guns and less down the sights, with a bigger muzzle flash and a hit marker that snaps shut.
- **The gun in your hand** is no longer cut off by a wall you stand at.
- **Seven maps** in both styles: Ascent, Bind, Haven, Split, Lotus, Icebox, Corrode. The twelve maps of our own are gone. Pit stays as the small arena for 1v1 on servers. Attackers win 43 to 58 % of the rounds between bots, 90 to 110 rounds a map and style.
- **Keep it smooth** (Settings > Video, on): below 50 FPS for four seconds the quality goes down one step.
- Shortcuts: online, bots use the skill, guns and style of the host, with the usual names and looks. Deathmatch bots throw no grenades. Everybody online needs v9.2, the map numbers changed.

New in v9.1: **the host keeps health, money and movement, doors, ropes and a zipline, right box heights, more detailed maps, guns and agents**.

- **The host keeps more**: health, armor, money, bought and dropped guns and the speed you move at are now the host's word in every online mode. A game that asks for too much is put back. In 5v5 test rounds over a slow line both sides agreed on every credit and hit point, and nobody was put back by mistake.
- **Ascent's two doors** shut and open with a switch (Use, E), and break when they are shot enough. **Lotus's stone** has to be shot to open the way. **Icebox** has its ropes, and a zipline you ride sideways: Use to hang on, forward and back to move, jump to let go.
- **Shotgun pellets** go through crates and thin walls like bullets do.
- **Box heights** on the seven maps of the real game: a crate is as high as a crate, or half of one, or two on top of each other, so you can judge every jump. Ascent's wells and kiosk, Bind's fountain, the boat, the rocks on Lotus and Icebox have their own height and shape instead of being boxes.
- **Maps** in the Valorant style: plank crates with braces, glowing radianite crates, containers with doors, paving, drains, corner stones, flower boxes, pots; washing lines on Ascent, tiles and carpets on Bind, prayer flags and gold on Haven, reliefs and light blossoms on Lotus, snow and steel on Icebox, crystals on Corrode, lanterns and signs on Split.
- **Guns**: seams, screws, names and numbers, grips with ridges, checkered wood, fire selectors and sling loops, on all 25.
- **Agents**: ten that differ in shape, not only in colour: visor, pony tail, hood and cape, heavy armor with bottles, cap; with packs, holsters, pouches and knee pads.
- Shortcuts: bots do not ride the zipline or use the switches, they shoot a shut door down. The other maps keep their crates of 2.1 m. The dressing is only drawn, bullets go through it. Agents wear their kit from Low quality up. Two people who reach a health pack at the same moment both get it. Servers of older versions are not listed.

New in v9.0: **every kind of Valorant gun, Ascent, Bind, Lotus and Icebox, real scale, the host decides hits**. All of it is for the Valorant style, except the last point and the drop key.

- **Guns**: eleven more, each with its own model, numbers and spray. Pistols Finch (like the Classic, free), Hornet (Frenzy), Rook (Bandit), Stub (Shorty); Gnat (Stinger), Mastiff (Bulldog), Gavel (Judge), Ram (Ares), Tusk (Odin), Bastion (Warden) and Lynx (Outlaw). The Moth (Ghost) now costs $500.
- **Right click**: the Finch fires three at once, the Breaker a shell that bursts after 7.5 m, the Gnat and the Mastiff bursts down the sights.
- **Wallbangs**: bullets go through crates, wood and thin walls and lose damage on the way. How far depends on the gun (low, medium, high) and on the material.
- **Real scale**: Split, Corrode, Haven and the four new maps are 30 % bigger than the other maps. Speed, jumps, damage over distance and what the bots hear now are too, so a way across takes as long as in the game.
- **Ascent, Bind, Lotus and Icebox**, traced from the public minimaps with the floor heights of the callout list Riot publishes. Bind has its two one-way gates, Lotus three sites and its two turning doors.
- **Even teams**: on the seven maps of the real game attackers win 46 to 52 % of the rounds, measured on 400 rounds of bots a map.
- **Rules**: $5000 for everybody in each round of overtime, $1000 for a lost round you saved in.
- **Your team**: T drops your weapon. In the buy menu you ask a mate for a gun or buy one for a mate. Bots with enough money buy for you. Bots also hear you run, so walk.
- **Deathmatch** (offline and online): first to 40, 9 minutes. Whoever falls leaves a health pack for 10 s: full health, armor and magazines.
- **The host decides hits**: your game shows a hit at once, the host puts the target back to where you saw it, shoots again and does the damage. It checks the gun, its rate of fire, your place, walls and team. In a test with 386 ms ping it accepted 144 of 144 hits. Shotguns now also hurt people in online Deathmatch, Team Deathmatch and Arena.
- Shortcuts: how much a wall takes from a bullet and how the Tusk speeds up are not published, these are our own numbers.

New in v8.1: **other players shoot and move like in Valorant**, after Riot's agent clips and match recordings.

- **Shots of others**: a muzzle flash at the end of the barrel with red spikes to the sides, light on the walls around it, and a thin pale tracer that starts at the muzzle and is gone after 0.05 s. It ends short of your eye, so a near miss no longer fills the screen. Silenced guns (Hush, Wasp, Moth, the silenced pistol of the CS2 style) leave no tracer and hardly a flash, so you have to listen for them. Before, there was no flash, and a thick beam started at the head.
- **Kick**: the gun jumps back and up with every shot and the shoulders give way, a little to another side each time. Snipers, the shotgun and the heavy pistols kick twice as hard and settle slower.
- **Stance**: bent forward at the hips with soft knees and the gun up at the cheek, more so on the run. The CS2 style leans half as much. With the knife they lean far into the run and the arms swing against the legs.
- **Down**: the gun leaves the hands with a little toss before it drops, and in the Valorant style the body falls faster.
- **Hits**: the body box follows the lean, so it is where you see the body. The head stays on its hitbox: 4 to 10 cm off at most in normal moves, up to 15 cm around a jump, and the hitbox reaches 20 cm.

New in v8.0: **5v5 with the bomb online, Split, Corrode and Haven like the real ones, even teams, more detail**.
- **5v5 Bomb online**: Servers page > 5 V 5 BOMB, or MODE in the lobby. Friends share a team (SWITCH TEAM puts them against each other), bots take every empty seat. Buying, the bomb, sites, overtime, dropped guns, watching a mate and the scoreboard work as against bots. Whoever leaves is replaced by a bot at once, whoever comes later gets a seat from the next round. First to 5 or 13, bots from easy to hard.
- **Split, Corrode and Haven** have the floor heights of the real maps: ramps, towers, rafters and the vent shaft with its two ropes, after the callout list Riot publishes and pictures of the game. Cover stands where and as big as measured, and each part of a map has its own walls, floors and light. Bots climb the ropes and drop off ledges.
- **Even teams**: every map has its own small handicap for the stronger side, one for each style, fitted on about 1,100 rounds of bots a map. Attackers now win 43 to 60 % of the rounds on every map, before 38 to 73 %.
- **Counter-Strike style maps** have doors, windows, shop boards, posters, cables with lamps, leaning pallets, rubble and broken plaster with bricks behind it, from Medium quality up. The Valorant style shows its painted colours from Medium up too, not only on Realistic.
- **Player models**: helmet, vest, gloves and collar from Low quality up, before only on Realistic. Minimal keeps the simple figure for slow computers.
- Shortcuts: online, only the host hears what the bots say. Every game decides its own hits, as in the other online modes. Servers of older versions are not listed.

New in v7.8: **grenades like in CS2: in your hand, with a pin, and with the numbers of the real game**.
- **In your hand**: G (or the mouse wheel) takes a grenade out, G again or X changes the kind. Hold a mouse button to pull the pin, let go to throw. Left button: full throw, right: underhand, both: in between. Changing the weapon puts the pin back. The molotov is lit with a lighter, the other four have a ring and a lever. The arms stay within what a real wrist can do.
- **Looks**: HE, flashbang, smoke, molotov and incendiary are own models, built after pictures of the grenades in CS2. You see them in flight, on the ground and in the hands of the other players, who now throw over the shoulder. Defenders carry incendiaries.
- **Throw**: 202.5, 438.75 or 675 units a second, aimed 10 degrees higher at eye level, plus 1.25 times your own speed. It leaves the hand 0.1 s after you let go. A jump throw takes your aim, place and speed of 0.1 s after the jump (218.87 units a second upwards), however exactly you hit the button.
- **Flight**: gravity 320 units, a bounce keeps 45% of the speed. HE and flash go off after 1.6 s, smoke when it lies still, fire on flat ground or after 2 s.
- **Effects**: HE up to 99 damage, falling off to nothing at 350 units, Kevlar takes a part. A flash depends on the distance and on where you look. Smoke lasts 18 s, fills the room it is in, stops at walls and is opened by an HE. Fire spreads flame by flame, burns 7 s (incendiary 5.5 s), up to 8 damage five times a second, and goes out under smoke.
- **Buying**: HE $300, flash $200, smoke $300, molotov $400, incendiary $500. Four grenades in all, two of them flashes. You run at 245 units a second with one in your hand.
- **Sounds** for the pin, the bounce, the fire and the smoke are synthesized by `assets/sfx/make.py nades`.
- Saved lineups from before v7.8 stay in the file but land somewhere else, because the flight is new. Servers of older versions are not listed.
- Shortcuts: how HE damage falls off in between, how a fire picks its next flame and how long bots stay blind are not published, these are our own. The numbers of the throw, the jump throw, gravity, the bounce, fire and smoke are from [memorin.app](https://memorin.app/mechanics/grenade-throw) and the game files in [GameTracking-CS2](https://github.com/SteamTracking/GameTracking-CS2).

New in v7.7: **six new maps, twelve animated weapon finishes, reloads and sniper kick after Riot's clips**.
- **Maps**: Lagoon (island ruins), Nightfall (city at night with neon), Drydock (a ship in the middle), Campanile (old town round a bell tower), Frostline (station in the snow) and Jade (mountain temple with three sites). Both styles offer them. They replace the four small box maps Dust, Night Yard, Harbor and Old Town.
- **Skylines**: every map has landmarks you can steer by, such as a lighthouse, cranes, high-rises, a pagoda, radio dishes or mountains. The CS2 style shows them too.
- **Even rounds**: guard spots, lanes and cover were tuned in rounds with bots only (four against four). On the new maps the attackers now win between 43% and 62%, at first it was up to 78%. Relay in the Valorant style went from 26% to 41%.
- **Finishes**: Nightbloom, Regalia, Wyrm, Lacquer, Static, Halo, Event Horizon, Hexcore, Undertow, Hanami, Damascus and Laurel, for every gun and knife. Most of them glow or move, and they colour the muzzle flash and the tracer. The patterns are drawn by the shader, so there are no pictures to load, and none is a copy of a Riot skin.
- **Reloads** of the rifle, the pistol and the sniper follow Riot's own clips: when the magazine goes, how the gun tilts, where the left hand is.
- **Sniper kick** (Valorant style), measured frame by frame: the Marshal jumps 2.95 degrees at once and is back after 0.4 s, the Operator reaches 3.2 degrees within three frames, shakes to the side and is back after 0.3 s. The casing leaves when the bolt is pulled, not when you shoot.
- Servers of v7.6 and v7.7 do not see each other, because the maps differ. Grenade lineups saved on the four old maps are dropped.
- Shortcuts: the landmarks are scenery, you cannot reach them. Bots win more as attackers in the CS2 style than in the Valorant style on the same map, because the defenders have less time to take their places there.

New in v7.6: **arms that move like arms**.
- **Arms**: each arm now has a shoulder, an upper arm, an elbow and a forearm. The shoulders stay with the view and the elbow follows from where the hand is. Every knife move is written as joints (where the wrist is, how far it bends, how far the forearm turns) instead of as a turn of the knife, so no key can ask for more than a wrist does. Bend of the wrist over all draws, inspects and attacks: 54 degrees at most. The old moves asked for up to 110 once a real shoulder was put behind them. The self-test checks the joint limits.
- **Left hand** (Valorant style, knife out): comes in with a real forearm from the lower left, wrist turned, thumb apart, fingers half open. It draws back a little when you attack and leaves the view while you look at the knife.
- **Karambit**: held in a closed fist with the handle in the palm and the index finger through the ring. It was held by the fingertips.
- **Gun inspect**: the left side first, then the muzzle goes up and the right hand alone turns the gun to its right side. The old swing to the right asked the left wrist for about 100 degrees.
- **Mods**: `hands.glb` has an 18th bone, the upper arm. Hands made for older versions still work.

New in v7.5: **knife moves after real footage, smooth weapon switch, solid barriers, a calm gun buddy**.
- **Butterfly knife**: a real two-joint knife. The blade and both handles turn on their pins, the fingers open for whatever leaves the palm, fast parts leave a trail. New draw (1.15 s) and inspect (4.5 s): shut and open, turns round the finger with the handles spread, two quick ones low down, one through the air.
- **Karambit, M9 Bayonet, Dagger, Kukri**: new draw and inspect for each. The karambit goes once round the finger, back the other way, then three fast turns.
- **Attacks**: the arm goes right across the view, holds for a moment and comes back; go on clicking and the next slash comes from the other side. The right click pulls back and thrusts. Damage, reach and timing of the hits are unchanged.
- Timing and shape of these moves were watched frame by frame in Riot's own first-person clips. The moves are put together anew on our own models, no footage is in the game.
- **Switching**: the old weapon drops out of view in 0.06 s while the next one is on its way, and a knife can be put away or attack out of any move without a jump. In the Valorant style every gun, snipers too, is up in 0.2 s. When you can fire is unchanged. Valorant itself cuts from one weapon to the next; the drop is ours.
- **Valorant style**: the free hand waits open on the left while you hold a knife, as in Valorant.
- **Barriers** (5v5 buy phase): solid, and closed up to the next wall on every map. The other team, its shadows and its marks on the round map stay hidden until the round starts.
- **Gun buddy**: hangs still. A fast turn swings it 39 degrees (115 before), firing does not shake it any more.

New in v7.4: **aiming down sights turns and zooms like Valorant**.
- **Zoom**: Valorant divides the 103 degrees of view by the zoom, the game divided the size of the picture. A 1.25x rifle now makes the picture 1.44 times as large (1.25 before), the Stag 1.84 (1.5), the Wasp 1.27 (1.15), the Heron 3.35 and 6.92 (2.5 and 5), the Kestrel 4.79 (3.5). Measured in Riot's own skin videos: Vandal 1.436, Guardian 1.841, Spectre 1.267, Operator 3.345, Marshal 4.778. The mouse turns the same angle as before, so it now looks as quick on screen as in Valorant.
- **ADS multiplier and Scoped multiplier** (Settings > Mouse, Valorant style): copy your numbers from Valorant.
- The sensitivity without zoom was right and is unchanged: 0.07 degrees per mouse count at sensitivity 1.
- Fixed: a number typed with a comma (0,4) was read as 4.
- Shortcut: how the mouse slows down in the zoom (sensitivity divided by the zoom) comes from converter sites, Riot does not publish it.

New in v7.3: **aiming like in Valorant, settings you can search, new home and lobby**.
- **Aim down sights** (Valorant style, right click): the rifle sits low in the middle, the sights under the crosshair, and a thin frame of light hangs around the crosshair, orange or in the colour of the finish. The Vandal's flash goes out to the sides. The zoom takes 0.08 s in a straight line. Positions, sizes and timing were measured in Riot's own skin videos, the shapes are ours. Zoom, speed and accuracy are unchanged.
- **Settings**: type a word (sens, fov, fps, jump) and the matching rows show up, ready to change. Nine tabs in three groups: Mouse, Crosshair, Keys / Game, Weapons, Fortnite / Video, HUD, Audio. Rows are sorted under headings, and the line at the bottom says what the row under the mouse does.
- **Home**: the chosen mode as a card with its map and bots, a Quick start list (warm-up, daily challenge, a drill for your weakest skill), and START / GO says what it starts.
- **Lobby**: the party code is large and copies with a click, team lists count their players, a free seat copies the code for the host.
- Servers of v7.2 and v7.3 see each other.
- Shortcut: the default Vandal's sight was not in the videos, so its frame of light follows the ones of other finishes.

New in v7.2: **smarter bots, even maps, easier menus**.
- **Bots** have magazines and have to reload, turn to whoever shot a mate, keep looking at the place where they lost you, and defenders read where the bomb goes.
- **Maps**: Split and Corrode no longer favour the attackers (74% and 72% of the rounds before). No start sees the other start any more on Sunkeep, Relay and Vane. About 280 flickering faces are gone, and the bomb can no longer be planted behind a wall on Split. In 8,640 test rounds with bots only (four against four) the attackers won 51%: Sunkeep 43%, Relay 43%, Terrace 47%, Ironyard 51%, Corrode 52%, Split 53%, Saltworks 56%, Vane 57%, Haven 57%.
- **Faster**: walls near you come from a grid instead of a list of all, a bot costs less than half the time, and enemies behind walls are not drawn.
- **Menus**: bot difficulty in the lobby and on the Modes page, arrows in the lobby step through the modes of a tab, small text is larger.
- **Code**: `src/main.c` is split up: `pieces.h` (building), `nav.h` (map collision, way finding), `mapdraw.h`, `menu.h`, `hud.h`, `boxfight.h`, `test.h`.
- Servers of v7.1 and v7.2 do not see each other, because the maps differ.
- Shortcut: bots do not hear you run in 5v5, it made no difference in test rounds.

New in v7.1: **smooth movement**.
- **Other players and bots**: feet stay where they come down instead of sliding, hips and shoulders turn with a start and an end, a stop ends in a real step, and a change of direction no longer snaps. The walking and running clips are filtered and played between their stored frames.
- **Bots** speed up, slow down and turn with a weight and walk straight lines instead of going from cell to cell.
- **Online** players move on a curve through their packets, not on straight pieces, and climb stairs instead of jumping up them.
- **Your own view and gun**: crouching eases in and out, stairs are a ramp for your eyes, and the gun no longer jolts at every step, at takeoff and when you stop. How far the gun trails the mouse no longer depends on the frame rate. With VSync on, every frame counts as whole screen refreshes, so tiny timing errors do not show as judder. Speeds, acceleration, jump height and accuracy are unchanged.
- Shortcut: a foot that has to be put down somewhere else in the middle of a fast strafe can still slide a little.

New in v7.0: **arena rounds from 1v1 to 5v5, moving players, Sheriff and Desert Eagle, new sound**.
- **Other players** move with a new animator (`src/body.h`): legs step where they really go, in time with the ground, the upper body aims on its own, and starting, stopping, turning, crouching, jumping, landing, reloading, throwing and dying blend into each other. Online they are drawn 50 ms in the past between two packets, so a lost or late packet does not make them jump.
- **Arena**: rounds without coming back. Two teams of 1 to 5 each, also uneven (1v2), sides change every round, 5 to 13 rounds to win. Whoever is out watches a mate. The new small map Pit is made for 1v1 and 2v2.
- **Easy online**: Servers page > 1V1, 1V2, 2V2, 3V3, 5V5 or DEATHMATCH opens a server and copies its code. A friend who has the code copied gets a JOIN button. QUICK PLAY joins an open server or opens one. With the helper service (below) no router settings are needed, codes have six characters, and servers can be public.
- **Sheriff** (Valorant style, 800, takes the place of the Anvil): a revolver. The hammer falls, the cylinder turns with every shot, and it is reloaded with a speedloader. **Desert Eagle** (CS2 style, $700): 7 rounds, one to the head through a helmet, 53 to the body. Bots buy it in saving rounds.
- **Sound**: 15 guns with three takes each and a recording from far away. Sounds reach the far ear later and duller, walls in between muffle them, the place around you echoes (rays measure the walls), bullets crack past your head, a flash leaves your ears ringing, and a limiter keeps firefights clean. New sounds for rounds, kills, headshots, casings, landing, menus.
- Shortcuts: arena seats are for people, bots do not fill them. There is no relay: if both routers change ports for every connection, the two cannot connect directly and the game says so. The Desert Eagle's jumping inaccuracy and recoil seed are not from the game's files.

New in v6.0: **lobbies, inventory and your own servers**.
- **Lobby**: the game opens in a lobby. Valorant style: a banner with a player card for each of five players, START, and two team lists for more than five. CS2 style: your party stands in a line on the chosen map, with GO. Both are own drawings after the layout of the two games.
- **Servers**: any player can host, up to nine others join. Deathmatch or Team Deathmatch, any map, 2 to 10 seats, 20 to 100 kills, password if you want one. See "Servers (online)" below. This takes the place of the 1v1 Arena (host with 2 seats for a duel).
- **Loadout and inventory**: the Valorant style has a collection with all weapons by class and a page for each with its finishes. The CS2 style has the loadout board and an inventory with filters. **Each gun and knife keeps its own finish**, and other players see it.
- **Scoreboard, kill feed, name tags, team score and end screen** for matches on a server.
- Shortcuts: 5v5 with the bomb stays against bots, it does not run on a server. There is no list of servers on the internet, only the ones in your network, the ones you played on before, and codes. When the host leaves, the server closes.

New in v5.9: **5v5 plays like Valorant**, in the Valorant style. The CS2 style and the Fortnite modes look and play as before.
- **Rules**: 30 s buy phase behind barriers (Enter: ready, go in 3 s), 4 s to plant, 45 s until the bomb goes off, 7 s to defuse with half of it kept. Money: 200 a kill, 300 to every attacker for a plant, 3000 for a win, 1900 to 2900 for a loss. A short match goes to 5 (Settings > Game).
- **Shields**: light (25 points, 400) and heavy (50 points, 1000). They take two thirds of the damage until they are gone, and what is left stays for the next round.
- **Shop** in six columns. Right click sells what you bought this round. It also shows what you have at least in the next round.
- **Five more guns to buy**, own designs with the published numbers of the gun each one stands for: Anvil (heavy pistol, 800, the Sheriff since v7.0), Wasp (SMG, 1600), Breaker (pump shotgun, 850), Stag (semi-automatic rifle, 2250) and Kestrel (light sniper, 950). Damage falls with distance as in the tables. All but the Breaker can be picked in the Loadout for the other modes too. The bots buy, drop and pick up all of them.
- **Screen**: faces in the top bar, in the kill feed and on the scoreboard (combat score, gun, money), line-up before the first round, round banner with ACE, TEAM ACE, CLUTCH, FLAWLESS and THRIFTY, match point and side switch, a damage report after you die, an end screen with the best player.
- **Team**: your teammates call out who they see and where, how much damage they did and where the attack goes. The map shows which way they look, the place you are in, and a question mark where an enemy was last seen. Z puts a marker where you aim.
- **Skill Test** (Combat tab): thirty bots, one at a time, each up for 3, 1.5 or 0.8 s (Bot difficulty: Easy, Normal, Hard).
- **Ropes** at both sites of Split: E to hold on, forward and back to climb, jump to let go.
- **Look**: a charm hangs from the gun and swings with it (duck, die, target or none), and the edge round enemies can be red, purple or yellow. Settings > Weapons and Settings > Video.
- Fixed: 5v5 picked after a Deathmatch and then the Loadout opened read past the player table and could crash. On custom maps about one bullet in 6,000 slipped through a wall where two grid cells meet.
- Shortcuts: no abilities, as before. Bots don't climb the ropes and don't sell. Easy, Normal and Hard times of the Skill Test are my estimates, no exact ones are published. In 2,160 test rounds with bots only (four against four) on the six Valorant-style maps the attackers won 56%: Relay 44%, Terrace 45%, Vane 46%, Haven 60%, Corrode 67%, Split 74%. On the three CS2 maps, with the CS2 rules, it was 46% of 1,080.

New in v5.8: **the Valorant style looks like Valorant**. Colour, light and surfaces were measured in about 150 frames of the recordings (list under "Movement and shooting") and matched on all nine Valorant layouts at quality "Realistic".
- **Painted surfaces** instead of scanned ones: stone, brick, plaster, panels, planks and paving with broad strokes, light upper edges and little grain. Bricks show only in places, the rest of a wall is plain.
- **Light**: two clean tones, warm sun, bright coloured shade, tinted corners, light blue sky with brushed clouds, no dark screen edges. Mean over the nine layouts against the recordings: mid brightness 0.44 (0.37 to 0.41), saturation 0.32 (0.25 to 0.43), red / green / blue of the shade 1.15 / 0.98 / 0.87 (1.14 / 0.99 / 0.85 on the sunny map).
- **A palette per map**, also for Dust, Night Yard, Harbor and Old Town in this style. Round the walls: tiled eaves, ivy, grass, doors, shutters with awnings, painted bands, yellow and red pipes, glowing green crates with braces, a big letter at every site, houses and trees behind the walls.
- **Players** wear clear colours, five outfits a side, and enemies have the red edge at this quality too.
- **Interface**: navy plates with square, cut corners and red main buttons, light grey map, "BUY PHASE" and round banners. A planted bomb replaces the clock with a red sign, so listen to the beeps as in the game.
- Fixed: a mode key pressed in the same frame as Play or Warm-up started that mode without its spawn, in the middle of a wall.
- Shortcuts: eaves, awnings, ivy and doors are only drawn, bullets go through them. The four levels below "Realistic" keep the simple flat look. All pictures are my own (`assets/real/paint.py`; the clouds are brushed over one CC0 sky photo), nothing comes from Riot's files. The CS2 style and the Fortnite modes look as before.

New in v5.7: **the Valorant style, copied from recordings of the game**. Four public recordings were measured frame by frame (list under "Movement and shooting"), then this game was filmed and measured the same way.
- **Shot**: the view jumps up in one frame and is back before the next bullet: 0.74 degrees for 0.09 s (Vandal), 0.71 (Hush), 1.16 for 0.15 s (Moth). It starts over with every bullet and never moves where they go. In the aim drills it is a third of that.
- **Gun**: it hardly moves on screen (about 7 pixels at 1080p, before: a visible jump). The slide and the bolt do the work: back at once, home after 85 ms. The flash is a small flame for four frames, no star. The gun sits higher and closer.
- **Drawing a rifle**: up in a quarter of a second, muzzle high, then a hand on the bolt. **Reloading**: the muzzle points up while the magazine changes.
- **HUD**: line and pointed plates round the clock, one mark per player in the team bars, round map top left, health and ammo on one line with the grenades where the abilities are, weapons on a rail at the right with the knife on top, kill feed with a yellow edge when you are in it.
- **Kill banner**: lower down, with the timing of the game: the crest shoots up and drops in, a white flash runs round the ring, a mark per kill snaps on.
- All drawings are my own; only sizes, places and times come from the recordings. The CS2 style and the Fortnite modes look as before (Fortnite no longer gets the Valorant clock).
- Estimates: the jolt of the Heron, which none of the recordings shows, and how much of a long spray the view shows. After a single shot the view keeps nothing now, as in the recordings.

New in v5.6: **movement and shooting rebuilt from the real numbers of both games**.
- **CS2 movement**: speeds per weapon, acceleration, friction, jump and crouch from the console variables of the December 2026 build. The bunny hop rules are the ones since January 2026: jumping is free, a landing costs you a quarter of your speed, and a jump within 3.9 ms of the landing keeps it (up to 286 u/s).
- **CS2 shooting**: the AK and M4 patterns come out of the game's own recoil steps and seeds. 30 AK bullets climb 11.1 degrees and wander 7.0 (measured in the game: 11.1 and 7.1). Spread builds and fades per weapon, for standing, crouching, moving, jumping and landing. The view shows 45% of the kick, the barrel and the crosshair show where the bullets go.
- **Valorant movement**: stops as fast as Riot says: 0.16 s from a full run to standing with the opposite key, 0.17 s without. Shift walks at 56%, crouching at 33%. No gain in the air.
- **Valorant shooting**: recoil and spread curves from the weapon files. The kick builds at 12 degrees a second, changes sides by chance after the 6th (Vandal) or 8th (Hush) bullet, and is gone 0.375 or 0.35 s after you let go. Walking, running, jumping and landing add their own spread.
- **Aim down sights** (hold right click, Valorant rifles): 1.25x, slower fire, less kick, tighter first shot.
- **Speed graph**: your speed over the last 4 seconds, the zone where shots are exact, every shot in green or red, and your last stop against the best possible one. Always on in Counter-Strafe, everywhere else in Settings > HUD.
- **F6** in Spray Control and Counter-Strafe changes between CS2 and Valorant, to feel the difference.
- **Real spread crosshair** (Settings > Crosshair): opens up as far as the next bullet can miss. "Recoil crosshair" is on in the CS2 style now, as in the game.
- `AimMaster.exe --feel` measures the running code against the published numbers. The self-test does the same.
- Not published, so estimates: how much of Valorant's kick the view shows (60% here), and how recovery time and tap efficiency combine. The knife and the Fortnite modes keep their old rules.

New in v5.5: **realistic graphics**.
- **Quality "Realistic"** (Settings > Video, now the default; an older "High" moves up once). The four levels below it look as before. It needs a real graphics card: go back to High or Medium if the frame rate drops.
- **Surfaces** are scans with relief and roughness: stone blocks, concrete, brick, plaster, planks, asphalt. They get worn patches, dirt at the foot of walls, and puddles on the maps with clouds.
- **Light** comes from six photographed skies, one per map: sun, ambient light and reflections all match the picture. Shading is done in linear light with the usual physically based model, and shadows are twice as sharp.
- **Buildings** have windows with glass that mirrors the sky, shutters, pipes, cables, fuse boxes, lamps and air conditioners. They are only drawn: they never stop you or a bullet, and stay flat or above reach.
- **Players** are soldiers in camouflage with vest, helmet, goggles, headset, gloves and boots. Your team is blue-grey, enemies are red-brown. The red outline of the Valorant style is off on this level.
- Shortcuts: the aim rooms and the Fortnite building pieces keep their own look. Speed was only measured on a software renderer, not on a graphics card.

New in v5.4: **5v5, a full round game with bots on both teams**.
- **5v5** (Combat tab): you and four bot teammates against five bots. One team attacks and carries the bomb, the other defends two or three sites. First to 13 with a lead of two, sides change after 12 rounds and in every round of overtime. No abilities, only guns and the four grenades: HE, flash, smoke and molotov.
- **A round**: 8 s to buy (the menu stays open to you for 20 s), 100 s to plant, 40 s until the bomb goes off. Hold Use for 3.2 s on a site to plant, for 5 s at the bomb to defuse. In the Valorant style half a defuse stays done. The bomb hurts everyone within 16 m, whichever team they are on.
- **The bomb is carried** by one player. If they die it lies on the ground, with a marker for the attackers; walk over it to take it. When you carry it, the line under the clock says so, and which site the team goes to.
- **Money** for both teams: kills, wins, a loss bonus that grows, less for running out of time. The bots buy as a team or save together. Weapons stay on the ground when somebody dies: Use swaps yours.
- **The bots** walk up on one or two ways and wait out of sight, throw smokes and flashes over the site, go in together, plant, spread out and guard the bomb. Defenders hold the ways in, rotate when they see or hear where the others are, block them with fire and smoke, and take the site back together with one defusing. They turn to steps and shots, side-step between bursts, go round fire and leave when the bomb is about to blow. Settings > Game > Bot difficulty sets both teams.
- **After you die** you watch a teammate until the round ends (click: the next one). Teammates' names show through walls, the radar shows your team and every enemy one of you sees, hold TAB for all ten players with kills, deaths, assists, and your team's money and weapons.
- 5v5 uses the nine big maps. Teammates' bullets and grenades don't hurt you or each other; your own grenades hurt you.
- **Speed**: sight lines are checked about five times and grenade paths twenty times faster on every map, with the same results.
- Shortcuts: every seat but yours is a bot, there is no 5v5 over the network. No radio commands, and no key to drop the bomb or a weapon. Bots don't use the gates on Relay. In test runs with four bots on each side the attackers won 55% of 648 rounds, from 41% on Relay to 77% on Haven.

New in v5.3: **a match against a bot team, six maps, seven modes, own weapon models, a progress page**.
- **Match** (Combat tab): rounds until someone has 13. Plant or clear the site within 100 s. You die, they defuse, or time runs out: the bots get the round. Two, three or four bots (Settings > Game > Bot difficulty). They remember where they saw or heard you, two walk up together and wait for each other, one throws a flash, then they go in at once; kill one and the others come right away. After a plant everybody still alive goes for the bomb, unless there is no time left to defuse it. They have money too: rifle and armor when they can afford both, otherwise they save and play with pistols. You keep your gear if you survive the round. No side swap at half time.
- **Maps**: Saltworks, Ironyard and Sunkeep for the CS2 style, Relay, Vane and Terrace for the Valorant style. Own layouts with two or more sites; each style lists its own maps first. Relay has two gates that carry you across the map. Vane has two doors that turn when you press Use, and bots open them too. `assets/maps/make.py` holds the rooms and writes `src/ownmaps.h`.
- **Box Fight** (Fortnite tab): a closed zone and a bot that builds, takes your walls, edits and shoots. **Edit and Shoot**: open the wall, hit the target behind it, close it again; the results show the time for each step.
- **Pump shotgun** (slot 2 in the Fortnite modes): ten pellets in a fixed pattern, five shells, loaded one by one. You have 100 shield on top of your health there.
- **Spray Control** (Aim Drills): hold fire at one spot. The dot shows where to aim next, a panel shows your last spray against the ideal one with its average error.
- **Counter-Strafe** (Aim Drills): run, stop, shoot. Shows how many milliseconds before or after the stop each shot went off.
- **Grenade Practice** (Combat tab): see where a grenade flies before you throw it. G throw, X next grenade, B back to where you threw, E save the throw, Q next saved one, F path on or off, DELETE removes it. Saved throws are in `lineups.csv`, next to `settings.txt`.
- **Weapon models** in the Valorant style: Hush (silenced rifle), Moth (silenced pistol) and Heron (bolt-action sniper) replace the CS2 models. The Breaker is the Fortnite shotgun. Own shapes and names, made by `assets/weapons/make.py`.
- **Any crosshair color**: red, green and blue sliders in Settings > Crosshair. Codes from Valorant and CS2 keep their exact color. A share code now holds the color as `RRGGBB` when it is not one of the six presets; v5.2 can't read those.
- **Progress** (home screen, skill profile > Progress per week): a graph per skill with the average level of every week, up to two years back, from `history.csv`.
- **Speed**: soldiers are posed on the graphics card instead of the processor (that was 2 to 3.5 ms per frame on our test machine), and bots that are off screen are not drawn. Settings > HUD > Show FPS also shows the average and the slowest of the last 256 frames.
- Shortcuts: the bots don't buy smokes or molotovs. Nothing in this version is traced from another game's maps or weapons.

New in v5.2: **settings in AppData, two Fortnite drills, crosshair codes, and the same feel at every frame rate**.
- **Settings and scores** are in `%APPDATA%\AimMaster` (`settings.txt`, `history.csv`), so a new version finds them wherever you unzip it. The first start copies the files that are next to the exe and leaves the old ones alone. If that folder can't be written, the game keeps using its own. The files are replaced in one step, so a crash or a full disk no longer costs your scores. Settings > Open the settings folder shows them. Your own guns, maps, music and Downloads stay next to the exe.
- **Edit Course** (Fortnite tab): a lane of walls that never ends. Edit each one open and run through. Scored by walls and by how fast each one was.
- **90s Climb** (Fortnite tab): build as high as you can between the four gold posts. Scored by levels and by how fast each one was. The rank limits of both are estimates.
- **Crosshair codes**: Settings > Crosshair > Paste code also takes a crosshair code from Valorant (`0;P;...`) or CS2 (`CS...`, and the older `CSGO-...`). It keeps length, gap, thickness, dot and outline in whole pixels and picks the nearest of our six colors (exact since v5.3). Outer lines and movement or firing error are left out.
- **Same feel at every frame rate**: movement runs in steps of 2 ms or less, and automatic fire no longer loses time between frames. The Vandal shot 7.5 times a second at 30 fps and 9.4 at 75; now it is 9.75 at any frame rate. Run distance, stopping and jump height now match too.
- **Tagging**: getting shot slows you down for half a second, by up to half in the CS2 style and 72.5% in the Valorant style. The curve is an approximation.
- **Moving shots**: when a shot was off because you were running or in the air, the game says so under the crosshair ("MOVING 58%"). Settings > HUD turns it off.
- **Fixed**: Creative could start with 0 health after dying in another mode. Bots from the last combat round stayed standing in Creative. A long hitch threw the view and the gun around. Dying to your own grenade after the last kill restarted the round twice. Targets that shrink or expire got extra time after a pause; drawing, bolt and inspect animations and growing builds jumped ahead. A grenade thrown in Creative hung in the air. Changing the game style in a pause left more rounds than the magazine holds.

New in v5.1: **new home screen, new settings, a Fortnite tab, and a fixed Creative camera**.
- **Home screen**: tabs for Aim Drills, Combat and Fortnite, every mode on screen at once without scrolling. Point at a card to read about it, click to play. Combat cards show the soldiers, maps are picked right above them.
- **Fortnite tab**: Creative has moved here from Combat, with your build keys, sensitivity and a build in the background. A click on a piece or on your setup opens its settings.
- **Settings**: nine tabs (sorted anew in v7.3). Gun models, knife, gloves and finish are only in the Loadout now. Reset Defaults asks for a second click. Your saved settings stay.
- **Settings > Fortnite**: sensitivity in Fortnite's percent, separate sensitivity while building and while editing, confirm edit on release, build keys. Settings > Mouse > Sensitivity from has Fortnite as a third game.
- **Third-person camera** (Creative, and F5 on the maps): sits behind the right shoulder with your body left of the crosshair, uses Fortnite's 80 degree view, and a wall beside you no longer pushes it into your head. Epic publishes no camera distances, so those are set by eye.
- **Placing**: pieces follow the crosshair, not the direction from your eyes. Before, the two were apart in third person. Point clearly at the tile beside yours and the piece goes there. Shots in third person hit what the crosshair is on.
- **Creative HUD**: pieces, materials and ammo are at the bottom right, so they no longer cover your character.
- Tests: ten 90s in a row, boxing in and the blueprint staying on screen, in first and third person; camera beside and in front of walls; third-person shots.

New in v5.0: **new hands and viewmodel animations**.
- **Hands**: new models for the glove, the bare hand and the sleeve, with stitching, knuckle guards, skin detail and proper joints. Each weapon and knife has its own fitted grip.
- **Reloads**: the hand takes the magazine out, brings a new one, seats it, then works the action: bolt handle on the AK, bolt on the AWP, slide on the pistol. The M4 and Vandal get a slap on the bolt release. The three sounds play when the hand makes the movement.
- **Moving parts**: the AK bolt and the pistol slide move with each shot, the slide stays back on an empty magazine, and the AWP bolt turns and pulls between shots.
- **Inspect**: guns turn to show the left side, then the right one. It does not start during a reload.
- **Mods**: `data/models/arm.glb` and `data/weapons/hand.glb` are no longer read; the hands are now `data/models/hands.glb`.
- The maps and the Vandal are the same as in v4.9.

New in v4.9: **Split, Corrode and Haven, and the Vandal** in the Valorant style.
- **Maps**: the three layouts are traced from the public minimaps: outer walls, buildings, lanes, bomb sites, heavens with their ramps and stairs, big cover. Distances are 30% longer than the real ones, because players here are bigger. In the Valorant style the map picker lists them first, then the older four. The CS2 style keeps its four maps.
- **Heights**: you walk up ramps and stairs and stand on heavens; bots hold them, find their way up and drop down. Bullets, grenades and shadows use the real floor height.
- **Site modes** (Site Clear, Bomb Plant, Peek Duel, Prefire, Sound Hunt) take another site every round. In Bomb Plant every site takes the bomb. Deathmatch has 12 bots there.
- **Radar**: the whole map with its sites, buildings and heavens.
- **Vandal**: its own model, with a curved magazine that rocks out on reload. The rifle model follows Settings > Weapons > Rifle, and the Loadout names the rifles Vandal and Hush (Phantom before v5.3).
- Shortcuts: no ropes, opening doors, teleporters or breakable walls. Small height differences are flat, crates are placed by eye. The second rifle, the pistol and the sniper still used the CS2 models then (own ones since v5.3). For a 1v1 between the two styles, the Valorant player has to pick one of the older four maps.

New in v4.8: **Cones, triple and quad edits, infinite building**.
- **Edited cones** were half as high as they should be. Raised corners now go a full wall up, so a cone with two corners raised on one side is a ramp: same height, slope and look, and it holds up the next level. A plain cone still peaks half a wall up, as in Fortnite.
- **Floor + cone edits** can be walked through: up your ramp, through the open floor half, out under the raised side of the cone. You duck by yourself where only a crouched body fits, and a floor's edge no longer stops your head. Double, triple (floor, cone, wall) and quad (and the ramp) edits work at full sprint.
- A shut floor above a ramp stops you. Before, it shoved you out sideways through the box.
- **Infinite materials**, up to 8192 pieces standing; past that the oldest one goes. Only pieces in view are drawn.
- Leaving Creative for Deathmatch or any other mode puts you back in first person.
- Tests: 224 triple and quad edit runs from four sides, in seven lanes, running and sprinting, and back down through cone and floor; the same with real key presses.

New in v4.7: **Creative movement and placing follow Fortnite**, from the Fortnite Wiki, Epic's Creative docs and player measurements.
- **Movement**: run, sprint and crouch speeds, energy, gravity, jump height, fall damage and the "splat" on 1 health as measured (numbers under Creative below). Hurdling needs the jump key and keeps your speed. Sprint-jumps cost energy, hop after hop gets lower. Sliding into a door opens it. Air turns no longer add speed. Climbing up on builds is gone: Fortnite's Creative has a separate switch for ledges on player-built walls.
- **Placing**: the crosshair picks the tile. Ramps, floors and cones reach different distances; a wall in the way keeps the piece on your side, so wall then ramp gives you the ramp behind your wall. Pressed against a tile's edge, a wall goes to the far edge of the next tile. Looking down puts a wall below a wall. Looking up from the ground still starts a ramp in front of you.
- **Yellow pieces**: built into a player, a piece waits, open to walk and shoot through, and builds once you are out of it.
- Tests: speeds and energy with real key presses, 48 runs of ten 90s at two look angles, the fall chart, hurdles, yellow walls, every placing rule above.
- Not published by Epic, so approximations: the exact tile rules, backwards speed, energy per sprint-jump, how fast repeated jumps weaken, top slide speed. Not included: boosted ledge jump, repair and upgrade, traps, Simple Build and Simple Edit.

New in v4.6: **Creative building and editing follow Fortnite**.
- **Editing** (G): the piece turns into its blue tile grid; tiles you take out are crossed, a shape that doesn't exist is red and never confirms. Let go to confirm (or G, see Settings > Fortnite), right click resets to the full piece, prompts sit beside the crosshair. Fast flicks don't skip tiles.
  - Walls 3x3: exactly Fortnite's 18 shapes and their mirror images: full, medium, low, column, medium and low half; side, middle and two windows; side and middle door, door and window, medium wall with a side or middle door; arch, half arch; both diagonals (a true diagonal edge).
  - Floors 2x2: one, two side by side, two diagonal or three tiles out, with a low railing along every cut.
  - Cones 2x2, grid flat at the base: picked tiles become raised corners.
  - Ramps 3x3, grid flat at the base: drag through the middle to turn the ramp; round the edge: 3 tiles for half stairs, 5 for an L, 7 for a U with a landing. With railings.
- **Edit before placing**: G with a piece in hand edits the blueprint. The next ones come out like that, turned with you, until you reset it. R turns it, or mirrors a wall.
- **Doors** are real: F opens and shuts, sprinting into one bursts it open, they swing away from you.
- **Low walls and railings** stop you at a walk: jump over, or press jump while running to hurdle them (v4.7; sprinting alone did it before). Stairs steps up to 45 cm are walked over.
- **Placing**: hold left click for turbo building (first repeat after 0.15 s, then every 0.05 s), a slot stays shut for 0.15 s after its piece is destroyed. Walls are 16 cm thick, floors 32.
- Bullets, movement and the mesh use the same shapes, so what you see is what stops you. Builds stay vivid from afar.
- Tests (`--selftest`): all 512 wall masks, every shape from both sides with 400 bullets and 19 walking lines, all floors, all 24 stair paths walked bottom to top, slow and flicked drags, blueprints in all 16 facing pairs, 24 runs of ten 90s, 4000 random builds, edits, breaks and jumps.
- Shortcuts: which cell the blueprint picks and the movement speeds are approximations, Epic publishes neither. Not included: repair and upgrade, traps, Simple Build and Simple Edit.

New in v4.5:
- **New guns**: AK-47 (new surfaces), M4 Carbine with a red dot (replaces the box-built "Classic Rifle"), AWP with scope and bipod (replaces the hunting rifle), 9mm Pistol, plain or silenced (quiet shot, small flash). Steel reflects a bright sky, a strip light and the sun, polymer and wood stay matte, edges are worn. The magazine comes out of every gun on reload, also the AWP and pistol.
- **New knives**: Karambit, Butterfly with channel handles that really fold round the blade, M9 Bayonet with a saw back, Dagger, and a Kukri in place of the Machete. The karambit is held with the claw up in front of the hand. The slash is now a full sweep, alternating sides.
- **Finishes** work on knives too: Fade (pink into blue) replaces Neon, Ivory runs into gold, Crimson and Graphite look anodized on steel.
- **Creative building**: pieces are real planks, bricks and corrugated metal in a frame that fly together while they build. Fixed: walls no longer throw you to the far side, bullets and the camera no longer slip through seams in cones, ramps and cones can be edited from the ground, the camera no longer dips into the floor when you look up. HUD shows the piece bar, material, and the health of the piece you aim at.
- **Loadout** previews are centred and show knives side on. Gloves look like cloth, not dark skin.
- Shortcuts: reflections on weapons are a fixed studio light, not the room you stand in. The M4 is a look: it shoots like the rifle pattern you picked. Bots carry your rifle model.

New in v4.4: **two complete game styles**, switched on the home screen (CS2 | VALORANT) or in Settings > Game > Game style. Switching also sets that game's sensitivity unit and FOV, and its default arena and gun finish unless you picked your own.

| | CS2 | Valorant |
|---|---|---|
| Look | Realistic textures, warm sun, blood | Painted surfaces, clear colours, bright shade (see v5.8), a red edge round every enemy, teal tracers for your own shots, no blood |
| HUD | Round turning radar, health and Kevlar bottom left, ammo bottom right, kill feed with a red frame, a card per kill | Fixed map of the whole level in a ring, health, shields, grenades and ammo along the bottom centre, teal and red kill feed, kill banner with a crest (see v5.7) |
| Movement | Source: air strafes, bunny hops, a landing slows you. AK 215 u/s, M4 225, pistol 240, AWP 200, knife 250 | No speed gain in the air, quick start and stop. Rifle 5.4 m/s, pistol 5.74, sniper 5.13, knife 6.75 |
| Rifle | AK-47 (or M4 pattern): 30 rounds, 600 rpm, fixed pattern to learn; the view shows 45% of the kick | Vandal: 25 rounds, 9.75 shots/s, head 160, body 40, legs 34. Hush (the Phantom's numbers): 30 rounds, 11 shots/s, head 156 (140 past 15 m). Climbs, then wanders left and right at random; right click aims down the sights |
| Accuracy | Below 34% of the run speed you shoot as if standing, above it the spread opens at once | Steps: walking 3 degrees, running 6, jumping 13. The first shot has 0.25 (Vandal) or 0.2 (Hush), more in long sprays |
| Pistol, sniper | 12 rounds; AWP zooms to 40 and 10 degrees | Moth (the Ghost's numbers), 15 rounds, head 105, body 30; Heron (the Operator's numbers) zooms 2.5x and 5x, a leg shot does not kill |
| Armor, money | Kevlar takes 22%. Kill 300, win 3500, cap 16000 | 50 shields soak up 66% until gone. Kill 200, win 3000, cap 9000 |
| Smoke | Drifting cloud | Solid ball, nearly blind inside |

- Approximations: leg damage. Bots have 100 health; Valorant damage is scaled from 150. Where the other numbers come from: "Movement and shooting" below.
- Settings > Weapons > Rifle picks Vandal or Hush (CS2 style: AK or M4 pattern). Settings > Game > Movement in aim drills turns walking off for the drills; maps always move.
- Shortcuts: both styles share the same bots, sounds and the knives (the Vandal and three maps came in v4.9, the other guns and three more maps in v5.3); the four grenades stand in for abilities. No files are taken from either game. In the 1v1 arena each player keeps their own style.

New in v4.3:
- **Warm-up** (home screen, next to Play): six drills of 30 s in a row (Gridshot, Tracking, Microshot, Target Switch, Reflex, Spidershot). Ends with a level from 0 to 100 per drill, the weakest one in red, and a button that trains it. Warm-up rounds don't touch your best scores.
- **Skill profile** (home screen, right): Flicking, Precision, Tracking, Switching, Reaction and Combat, each 0 to 100, from every round in `history.csv` (recent rounds count more). Click a skill to train it. The levels use the same estimated thresholds as the ranks.
- **Target Switch**: four moving targets, five hits each. Hold fire, stay on one until it pops, then switch.
- **Hold-fire drills** (Tracking, Strafe Track, Target Switch) have no spray kick and no pistol bloom: before, the spray pushed bullets off a target you were on. They start with the AK, also when your primary is the AWP.
- **Light** (Medium and High): the scene is drawn in high dynamic range with glow around everything that gives light, and smooth edges also in Borderless. High adds floor reflections in the aim rooms and darker corners on the maps. Moving clouds, stars on Night Yard. If the graphics card can't do it, the game draws the old way.
- **Effects**: star-shaped muzzle flash, spark streaks that bounce, dust off walls, tracers that travel, an HE fireball, volumetric-looking smoke, real flames for the molotov.
- **Bots and the 1v1 opponent** wear a helmet, headset, plate carrier, pouches and knee pads.
- **Fixes**: "Custom" gun sound never played, "Off" still played a thump. Shadow edges on walls were jagged. Pausing no longer uses up the time of targets that expire. The round length on the home screen was always 60 SEC. The results graph no longer mixes 30, 60 and 120 s rounds.
- Shortcut: reflections show the targets and the neon lines, not the gun or effects.

New in v4.2:
- **Creative** (map modes): open ground, no bots, no timer, third person over the right shoulder (F5 toggles), crosshair in the centre. Sizes are cm times 1.625, the scale of this game's player: a cell is 512 x 384 cm, player capsule 35 cm radius, 180 cm tall. Tuning values are `#define`s in `src/main.c`.
  - Keys (Settings > Keys): Q wall, E floor, C ramp, V cone, G edit; in Creative they win over last weapon, use and grenade on the same keys. Weapon keys or the wheel put the piece away.
  - Movement (measured in Fortnite unless marked as a guess): run 548 cm/s, crouched 418, backwards 85% (guess), Shift sprints at 739 for 6.67 s (gold bar; refills in 2.2 s, starting 4 s after you stop), gravity 2600, fastest fall 3700. Jump apex 216 cm, worked out from a fall damage chart; 1.2x while sprinting, which costs 10 energy (guess); hop after hop gets up to 30% lower (guess). Turning in the air steers but never adds speed. Crouch while sprinting slides (faster downhill, to 1300 at most, a guess; jump or sprint ends it). Jump while running at a low wall, railing or window hurdles it at full speed. Steps under 45 cm are walked over. Falls: 19 damage off 4 walls, 49 off 5, 99 off 6; a deadly fall leaves you on 1 health and knocked down for 1.2 s.
  - Placement: the slot under the crosshair, from your feet level (+50 cm) and facing. Floors, ramps and cones: your own tile, or the next one when the crosshair meets the ground there (ramps from 0.6 of a tile away, floors 0.75, cones a whole one). A wall in the way keeps them on your side; over it or through a hole in it reaches the next tile. Nothing to hold the next floor or cone: your own tile. Look above +15 deg: one level up (a ramp only if something holds it there); above 50 deg: your own tile; below -45 deg: ramps one level down in your own tile, the others when their slot is taken. Walls: the edge you face, a level up when the crosshair passes over its top; pressed against that edge with no wall there: the next tile's far edge; taken: the one below when you look down, the one above when you are in the air. Reach 1.5 tiles. Blue ghost = valid, red = nothing holds it up, none = the slot is taken. Right click: wood / brick / metal. R turns the ramp.
  - Materials are infinite, and so is building: past 8192 pieces the oldest one goes. A floor, ramp or cone built through you lifts you onto it. Anything else built into you turns yellow: it lets you and bullets through and starts to build once you are out of it.
  - HP grows while it builds: walls wood 90-150 in 4 s, brick 99-300 in 11.5 s, metal 110-500 in 24.5 s; floors, ramps, cones wood 84-140 in 3.5 s, brick 93-280 in 12 s, metal 103-467 in 23 s. Damage while building comes off; growth goes on. Support: pieces hold each other through shared edges (wall-floor, wall-wall stacked or at a corner, ramp ends, cone on walls). When a piece breaks, everything with no path to the ground falls, nearest first, 0.05 s apart.
  - Shortcuts: holes do not change what holds a piece up.

CS2 feel (v3.8):
- **Jumping**: CS2 jump height and gravity, Source air strafing. Stamina like CS2 (sv_stamina* values): each jump and landing costs stamina, so spamming jump hops lower and a landing slows you down. Holding jump never hops again: each jump needs a fresh press.
- **Bunny hop**: possible but hard. Press jump within one 64-tick tick of landing and you keep your speed (no friction, no landing slowdown). Bind jump to WHEEL DOWN (Settings > Keys) to make it practical, like in CS.
- **Accuracy**: 7 degrees of spread in the air (12 with the sniper) and a short penalty right after a landing.
- **Keys** (Settings > Keys): rebind move, jump (two keys), crouch, walk, weapon slots, last weapon, inspect, restart and scoreboard. Keys, mouse buttons 2-5 and the wheel work. A wheel direction bound to an action stops switching weapons.
- **Radar** top left on the maps: turns with you, shows walls, crates and enemies in sight or just after they fire.
- **Scoreboard**: hold TAB. K / D / HS% / accuracy / score, bots or the enemy below.
- **Headshot dink**: helmet ping and sparks on every headshot.
- **Bullet holes** on every wall, crate and the floor, with sparks and plaster dust; they stay 20 s.
- **Death cam**: you drop to the floor, roll over and turn to the killer, marked on screen, then respawn (2.2 s in Site Clear).
- **Viewmodel**: figure-8 walk bob with a step roll; the gun dips on takeoff, lifts while falling and nods on landing.

New in v3.9:
- **Modes**: Deathmatch (8 roaming bots that respawn out of your sight), Bomb Plant (hold E on the site for 3.2 s, then hold it 40 s while 3 bots rotate in from spawn and try to defuse; money and a buy menu), Peek Duel (bots jiggle and wide-swing), Sound Hunt (no radar, bots walk: find them by their steps), Prefire (a bot on every angle; time left is the bonus), Daily (Gridshot seeded by the date, always 60 s, today's best kept).
- **Maps**: Dust, Night Yard (moonlit, three-door divider, tall crates), Harbor and Old Town (v4.1). Settings > Game > Map (1v1: both players pick the same). Valorant style: Split, Corrode and Haven, see v4.9.
- **Grenades** on the map modes: G throws, X picks HE (up to 98 damage in 5 m), flash (blinds you if you look, bots that see it can't shoot for 3 s), smoke (blocks sight for 15 s), molotov (burns 7 s, 32 damage a second). Unlimited with a short cooldown, except in Bomb Plant.
- **Buy menu** (Bomb Plant): start with $800, +$300 a kill, +$3500 a won round, +$1900 a lost one. B opens it for the first 20 s of a round, number keys buy: rifle $2700, sniper $4750, Kevlar + helmet $1000, HE $300, flash $200 (2 max), smoke $300, molotov $400. Dying loses what you bought, so you play eco rounds with the pistol.
- **Armor and helmets**: you start with Kevlar + helmet (100), it cuts bot damage to ~78% while it lasts. Bots wear helmets: a pistol head shot does 90, rifle and sniper still one-tap.
- **Wallbangs**: bullets go through crates (not walls) at half damage, with a hole on both sides.
- **Spray**: an M4-style pattern next to the AK one (Settings > Weapons), the pistol spreads out when you spam it, and an optional crosshair that follows the spray.
- **Damage direction**: a red arc around the crosshair points to whoever hit you. Blood splats on the wall behind a bot you hit.
- **Ranks**: Bronze I to Legend per mode, from your points per second (shown on the cards and the results). The thresholds are estimates.
- **Progress graph**: the results screen plots your last 30 rounds of the mode (score and accuracy) from `history.csv`.
- **Crosshair codes**: Settings > Crosshair > Copy code / Paste code (`AM1-...`) to share a crosshair.
- **Knife inspects**: Survival tosses and catches, Dagger flips into a reverse grip, Machete turns to show its edge.

Fixed in v3.9.1:
- 1v1: the opponent's grenades now show on your screen. Their flash blinds you, their smoke blocks your view, their fire and HE are drawn (their game deals the damage).
- Deathmatch: you start out of the bots' sight, with 2 s spawn protection after every spawn. Bots fire a little slower (0.55 s) and walking bots react 0.2 s later.
- Bomb Plant: the rotators no longer get stuck on crates by the right door (both maps). The self-test now walks them to the bomb from 5 plant spots on each map.
- A key you clear in Settings > Keys stays cleared after a restart.
- Still estimates: rank thresholds (no score data to tune them yet).

Fixed in v3.9.2:
- Pause now freezes the buy timer, spawn protection, bot flash blindness and reloads.
- The knife no longer hits through walls.
- Grenades and fire from an earlier round no longer carry into a 1v1 match.
- The weapon list shows the knife name in capitals. In Bomb Plant it hides guns you haven't bought.
- Accuracy shows 0% before your first shot, the same as the results screen.
- A broken value in `settings.txt` (huge number or `nan`) no longer crashes the game.

New in v3.9.3:
- **CS2 sensitivity**: Settings > Mouse > Sensitivity from: Valorant or CS2. Type your CS2 sens as is (CS2 = Valorant x 3.18).
- No more dark screen corners (vignette removed) and no dark shading in the room corners.

New in v4.0:
- **Three weapon slots like CS2**: 1 primary (AK-47 or AWP, Settings > Graphics > Primary weapon), 2 pistol, 3 knife. In Bomb Plant the primary is whatever you bought; buying one gun drops the other.
- **The AK sprays**: full-auto in every mode. Map modes always have the spray pattern; Recoil off only removes the kick in the aim drills.
- **Moving shots miss**: running spread is now 9 degrees with the AK, 14 with the AWP and 4.5 with the pistol (was 4 for all).
- **AK model fixed**: the old blocky rifle was drawn over the AKM. Skins (Finish) now paint the AK, AWP and scanned pistol.
- **Sound mix**: shots are louder, and footsteps, knife swings, the bolt and reloads are quieter (they were up to 20 dB louder than gunshots). Softer hit and kill sounds. Shots and steps vary in pitch. Bot shots don't cut each other off, and distant ones sound muffled.
- **Display**: starts borderless at the monitor's own resolution (instant Alt-Tab). Old default (exclusive 1920x1440) is switched over. A window too big for the screen shrinks to fit instead of hiding its edges.
- **Mode select**: WASD, arrow keys or the mouse wheel.
- **Music card** shows and controls what Spotify, YouTube, SoundCloud, VLC or foobar2000 is playing (Windows).
- Speed meter (counter-strafe indicator) removed.

Fixed in v4.0.1:
- The Speed meter toggle was still in Settings > Gameplay: removed.
- Self-test now also checks running spread per weapon, the slot-1 weapon in every mode, and the music card's reading of Spotify, YouTube and VLC window titles.

New in v4.1:
- **Guns sit further out** and lower right, like CS2: less of the screen covered.
- **Butterfly knife rebuilt**: skeleton channel handles with screws, latch, pivot pins, clip-point blade with a polished bevel, swedge and choil. Draw flips it open from closed (safe handle swings out, blade and handle rotate round together, handle claps shut in the palm). F inspect: close, flip open again, then an aerial spin and catch. No free realistic butterfly model exists online (CGTrader / TurboSquid ones are paid or no-redistribute), so it is built in.
- **Loadout screen like CS2**: Main menu > Loadout shows a card per slot (Primary, Rifle, Sniper, Pistol, Knife, Gloves, Finish) with the equipped item turning in it. Click a card to pick. Primary (AK-47 / AWP) is set here too; switching it mid-game swaps the gun in your hands.
- **Two new maps**: Harbor (container yard, overcast) and Old Town (brick plaza with three arches, late afternoon). Settings > Game > Map.
- **Real surface textures on every map**: CC0 photo textures from Poly Haven (sandstone blocks, sand, concrete, asphalt, brick, plaster, pavement, wood planks, container metal) laid at real size. Barrels are the Poly Haven "Barrel 03" model.
- **Shooting feel**: view jolts up a little per shot and settles on a spring (aim is not moved), the gun snaps back into the shoulder and settles, brass casings fly out to the right and tink on the floor, a light smoke puff at the muzzle, and a low thump under every shot.
- **Real-time sun shadows** on every map (Graphics Medium and up): walls, crates, containers, barrels and bots cast soft shadows, and you, your gun and the bots darken when you stand in shade. Sky dome with a haze at the horizon and a sun (moon on Night Yard), soft vignette.
- **Your own body**: a player figure (olive uniform, glowing gloves) that walks with you, legs turning toward the way you move. Look down to see your legs and feet; it casts your shadow. **F5 = third-person camera** (testing: watch your movement, crouch and jumps; rebind in Settings > Keys). Map modes only.
- **Body fixes**: crouching bends the knees and hips (head drops as far as the crouch hitbox), knees tuck in jumps, the pistol is held out in both hands and the knife forward in the right hand. Third person: the crosshair now sits on the spot your shot lands.
- **Smoother menus**: the home screen splits the modes into two tabs, **Aim Drills** and **Combat** (arrow keys left / right pick a mode, up / down switch tabs). Combat modes show a map picker (Dust, Night Yard, Harbor, Old Town) right under Play. The results screen has **Next: <mode>** (TAB) next to Play Again (SPACE / ENTER) and Main Menu (ESC). Shorter key hints at the bottom.
- **Better sounds**: gunshots keep their real echo (close and far microphone recordings mixed), bots far away sound far away, six footstep variants on stone, and bullets thud into walls, crates and bodies. All CC0.
- **Downloads** (main menu): free CC0 models from Poly Haven, one click to download and use. Ships with a bolt-action rifle (sniper slot) and a fort map for Site Clear. Add your own links in `data/catalog.txt`. **From your games** imports from Unreal Engine games on your computer.
- **Media card** shows the song's cover: the one the player publishes to Windows (Spotify, browsers with YouTube...), else a lookup of the title on Deezer. The app's mark sits in the corner (Spotify, YouTube, YouTube Music, SoundCloud, Twitch, VLC).
- **New HUD**: one strip on top with kills, time and accuracy; health and armor bottom left; weapon slots with the grenade row and an ammo box with a tick per round bottom right.
- **Alt-Tab in Borderless** works: the window is no longer always on top, so another game comes to the front.
- **Movement**: CS2 run speed per weapon (knife 250, pistol 240, AK 215, AWP 200, scoped AWP 100), and the 34% accuracy threshold is per weapon too. Walls and crate corners slide you along instead of stopping you dead. Movement runs at a fixed 128 Hz, so it feels the same at any frame rate.
- **CS2 FOV**: switching Sensitivity to CS2 also sets CS2's FOV (106 at 16:9, 90 at 4:3 stretched); switching back sets Valorant's 103.
- **Moddable files**: the zip has a `data` folder with every texture, sound, model and the font the game uses. Swap a file for your own (same name and format) and restart; delete it to get the built-in one back. See MODDING.txt.
- **New models from the internet**: the AK-47 is a CC0 high-poly model (OpenGameArt), textured here with real wood (Poly Haven), its magazine a separate part that comes out on reload. Bots, the 1v1 opponent and your own body are now a real human figure (Quaternius Universal Base Characters, CC0) in an olive uniform with boots, hair and glowing gloves (the gloves carry the old joint glow: team color, red as a bot aims at you), on the same animations. Not replaced: the M700 sniper and scanned pistol/knives were already the best free models; no free butterfly knife or large cargo crate model exists, so those stay built in (the crates use Poly Haven wood).
- **Reload animations**: the AK tilts over, the magazine rocks out and drops, the left hand fetches a new one, rocks it in, slaps it and racks the bolt. The pistol tips, its magazine falls out of the grip and a new one is slapped in, then the slide is released. The AWP rolls over, rounds are thumbed in one by one, then the bolt closes. **R reloads early** on the map modes (CS2); in the other modes R still restarts the round. Rebind both in Settings > Keys.
- **Fixes**: Resume no longer opens Settings (the mouse jumped onto that button), the click that resumes no longer fires a shot, the AK model is thicker in your hands.
- **Buy menu like CS2 / Valorant** (Bomb Plant, B): full screen, money and buy-time bar, columns for Primary / Gear / Grenades, cards with the guns turning, click or 1-7 to buy, ESC closes.
- **1v1 Arena**: the opponent uses the same body as you: you see their real crouch, jumps, legs walking the way they move, aim up/down and the weapon they hold (AK-47, AWP, pistol or knife), and they cast a proper shadow. They flash white when hit.

## Servers (online)
**Host**: Servers page > 1V1, 1V2, 2V2, 3V3, 5V5 BOMB or DEATHMATCH, or "Open a party" in the lobby. Mode, map, team sizes and the score to win can be changed in the lobby. Your party code is copied: send it to your friends. The host picks mode and map in the lobby, can remove players (X), and starts the match. Whoever comes later drops into the running match. After a match everybody is back in the lobby.
**Join**: copy the code, the game offers it with a JOIN button. Or type it (or `ip`, or `ip:port`) in the lobby or on the Servers page, or click a server in the list, or press QUICK PLAY. The list shows the servers in your network and the ones you played on before.
Over the internet the host's game asks the router to open UDP port 27015 by UPnP. If the router has UPnP off, the lobby says so: forward UDP 27015 to the host's PC by hand. Without either, the code works only in your own network. Windows may ask to allow AimMaster through the firewall the first time: allow it. The port mapping goes away when the server closes, and after 1 hour by itself if the game crashes.
The host's game keeps score, clock and map, and passes on what each player sends. In 5v5 Bomb it also plays the bots, the bomb and the rounds, so the host needs the fastest computer of the group. The server runs in the host's game style (CS2 or Valorant); your own settings come back when you leave. The host also checks every hit and does the damage, and keeps everybody's health, money, guns and speed. Aim is still up to each player's own game and the host sees everything, so play with people you trust.
**Helper service (optional)**: `service/` is a small Cloudflare Worker that lets two games find each other: it keeps the public address of each open server in memory while it is open, answers a code with that address, and lists public servers. The two games then open a path through both routers themselves (UDP hole punching, STUN from `stun.cloudflare.com`), so nobody forwards a port. The game traffic does not run through it. To put it online: `cd service && npx wrangler deploy`, write the host name it prints into `HUB_HOST` in `src/hub.h`, and build. While `HUB_HOST` is empty (as it is now), codes are addresses, UPnP or a forwarded port is needed, and the list shows only your network.
Command line: `AimMaster.exe --host` or `AimMaster.exe --join <code or address>`.

## Play (Windows)
Download the zip from the [latest build](https://github.com/V3rkku1/AimMaster/releases/tag/latest), unzip it and run AimMaster.exe. Settings and scores are saved in `%APPDATA%\AimMaster` (`settings.txt`, `history.csv`). Alt-tab pauses a round.

## Share with a friend
`./build.sh` also writes `dist/AimMaster-vX.Y-windows.zip`: the exe plus `HOW-TO-PLAY.txt` (unzip, run, SmartScreen "More info > Run anyway", controls, how to host). Send that zip (Discord, Drive, USB). The repo is private, so the download link above only works for you.

- **Valorant sens**: same number + same mouse DPI = same feel (0.07 deg per mouse count x sens, raw mouse input).
- **Resolution**: e.g. `1920x1440`. Fullscreen switches the monitor mode, like Valorant.
- **FOV**: horizontal, Valorant uses 103.

Controls: left click shoot, R restart round (reload on the maps), ESC pause, SPACE play again on results, F11 windowed / borderless.
Display modes: WINDOWED, FULLSCREEN (exclusive, switches monitor resolution), BORDERLESS (windowed fullscreen; the game renders at your resolution and stretches it to the screen, e.g. 1920x1440 = 4:3 stretched).

## Build
Linux cross-compile (needs `mingw-w64` and the raylib 5.5 `win64_mingw-w64` release):
```
RAYLIB=path/to/raylib-5.5_win64_mingw-w64 ./build.sh
```
Windows: same `gcc` command from `build.sh` inside w64devkit.
GitHub: every push builds it (`.github/workflows/build.yml`) and puts the zip on the Releases page under "latest". Push a tag (`git tag v4.2 && git push origin v4.2`) to get a Release with the zip.
Check: `AimMaster.exe --selftest`. Only the movement and shooting numbers: `AimMaster.exe --feel`. How bodies hold a gun: `AimMaster.exe --bodies`.

Font: Rajdhani (SIL Open Font License, see `assets/OFL-Rajdhani.txt`).

## Movement and shooting (CS2 / Valorant)
The game style (home screen or Settings > Game) picks the numbers; Settings > Game > Movement in aim drills turns walking off outside the maps. WASD move, Shift walk, Space jump. The code is in `src/feel.h` and `move_player` in `src/main.c`.
Results show "Moving shots" (lower is better).

Where the numbers come from:
- CS2 weapons and console variables: [GameTracking-CS2](https://github.com/SteamTracking/GameTracking-CS2) (`weapons.vdata`, `convars.txt`, build of 17 December 2026). Jumping and landing: [zer0k-z's analysis](https://github.com/zer0k-z/cs2-movement-issue-bhop). Recoil steps: [AltimorTASDK's table generator](https://gist.github.com/AltimorTASDK/20f923e438e7ff1c11b7).
- Valorant weapon curves: valorant.gs ([Vandal](https://valorant.gs/weapons/vandal/), [Phantom](https://valorant.gs/weapons/phantom/), [Spectre](https://valorant.gs/weapons/spectre/), [Sheriff](https://valorant.gs/weapons/sheriff/), [Guardian](https://valorant.gs/weapons/guardian/), [Marshal](https://valorant.gs/weapons/marshal/), [Bucky](https://valorant.gs/weapons/bucky/)) and [valorant-api](https://valorant-api.com/v1/weapons), checked against UpForge's recorded shots ([Vandal](https://upforge.gg/valorant/spray-patterns/vandal), [Phantom](https://upforge.gg/valorant/spray-patterns/phantom)). Moving spread and recoil changes: Riot's patch notes [11.08](https://playvalorant.com/en-us/news/game-updates/valorant-patch-notes-11-08/), [9.10](https://playvalorant.com/en-us/news/game-updates/valorant-patch-notes-9-10/), [6.11](https://playvalorant.com/en-us/news/game-updates/valorant-patch-notes-6-11/), [3.0](https://playvalorant.com/en-us/news/game-updates/valorant-patch-notes-3-0/). Jump, crouch and walk: [measured from footage](https://raychil.jp/aim/valoaim/).
- Valorant hands while moving, speeding up, view dip on landing: measured in three 30 fps recordings on Ascent, with the knife, the Vandal and the Sheriff.
- Valorant view jolt, gun motion, HUD places and banner timing: measured in recordings on archive.org: [1](https://archive.org/details/KitzOfcValorant), [2](https://archive.org/details/valorant_202611), [3](https://archive.org/details/neo-frontier-2.0-vandal-asmr-kinda), [4](https://archive.org/details/20260401_20260401_1421).

## Site Clear
Original attack-site map: spawn in the south, two doors (main lane and mid) into a site with crates, a pillar and corner pockets. Four bots hold random angles each round. Pre-aim at head height: a headshot kills instantly, a body takes 3 hits. A bot that sees you for its reaction time (about 0.45-0.75 s, slower at long range) kills you and you respawn. Its visor turns red while it aims. Clear all four for +500 and a new setup. Each kill shows your pre-aim error (degrees between your crosshair and the head when the bot first saw you) in the kill feed; the results show the average. Bots strafe side to side across your line of sight (side-stepping legs), breathe, hold their rifle low and raise it as they aim, flinch on body hits and topple when killed. Your gun bobs with your steps, leans into strafes and dips with the camera when you land. Maps always use the movement of your game style.

### Custom map (e.g. your own CS2 install)
1. Install [Source 2 Viewer](https://valveresourceformat.github.io), open `Counter-Strike Global Offensive/game/csgo/maps/<map>.vpk` and export the map as glTF (`.glb`).
2. Rename it `map.glb` (or `map.gltf` / `map.obj` with UVs and normals) and put it next to `AimMaster.exe`.
3. Settings > GAME > CUSTOM MAP IN SITE CLEAR. CUSTOM MAP SCALE fixes a map that loads too big or small (applies on restart). The row shows the triangle and walkable-spot count once it loads.

Scale and up axis are detected (Source units, Z-up, or meters, Y-up). Walkable floor is found by casting down a 1.25 m grid and keeping the largest connected area, so roofs and the skybox are skipped. Each life puts you on a random spot and 4 bots 12-70 m away, out of sight of your spawn. Maps belong to their owners: keep them local, never share or commit them.

### From your games: Unreal Engine imports
**Downloads > From your games** takes a map, a player with their moves, a rifle, a sniper, a pistol, a knife and the shot, kill, reload and footstep sounds out of an Unreal Engine 4 or 5 game on your computer, and switches them on.

1. **Pick a game.** Your Steam and Epic games made with Unreal are listed. For another one, drop its folder on the window. The very first time this fetches `UnrealImport.exe` (55 MB, built from `tools/unreal`, it reads the files with [CUE4Parse](https://github.com/FabianFG/CUE4Parse)).
2. **Watch it fill.** Ten cards, each with a picture of what was found; a click on a sound plays it. Everything marked ON is in your game right away.
3. **Change** shows the likely other ones and a search. **ON / OFF** goes back to the built-in one. The map plays in Site Clear.
4. **Skins** shows your gun in the materials and colour textures that lie next to it or carry its name. A skin goes on the part its name fits best, else on the biggest one; the next one goes on top. **Change** and pick the same gun again to take them off. **Turn** flips a gun or knife that points the wrong way.
5. **My imports** keeps all of it for later, as files in the folder `imported` next to `AimMaster.exe`: 1 to 20 MB for each. The page shows the first 200 of a kind.

It only asks when it has to: for the engine version when the game does not say it, and for the **AES key** of an encrypted game. It has no keys and does not look for any. Most Unreal 5 games also need mappings: it makes them from the game itself, or takes a `.usmap` file you put next to `AimMaster.exe`.

- **Files**: `map.glb`, `player.glb`, `gun.glb`, `sniper.glb`, `pistol.glb`, `knife.glb`, `shoot.wav`, `kill.wav`, `reload.wav` and `step.wav` next to `AimMaster.exe`. Your own first ones are kept as `.bak`. The switches are also in Settings > Game (Custom map, Imported player), Settings > Weapons, Settings > Audio and Loadout.
- **Player**: any character with the usual human Unreal bones, bent into the skeleton of the bots. All bots and players wear it, a little tinted by their side. Walk, run, sprint, crouch, crouch walk, jump and death come from the game when a fitting clip is found, the built-in ones fill the gaps. Aiming, reloading and hits stay ours.
- **Pistol and knife** are scaled to the built-in one and take its hands and moves, the knife those of the dagger. The magazine you see while reloading is the built-in one. Other players and the pictures in the menus keep the built-in models.
- **Skins** keep their colours only: no glow, no moving patterns, no metal shine. A skin a game paints with a shader and no colour texture is refused or looks plain.
- **Not imported**: first person hands and reloads, faces, cloth, voices, music. Sounds in RAD Audio or FMOD banks are left out, Wwise is untested.
- **Maps**: sublevels, World Partition, instances, foliage, landscapes and spline meshes come along, baked into one mesh per material. Left out: glass, decals, lights, and everything further than 290 m from the middle. Materials keep their colour texture only. Landscapes made of several layers show one of them. Behind the gaps of leaves and fences you see the map, but no players.
- Tested with the Unreal 5.8 and 6.0 projects CUE4Parse ships for its tests, not with a released game. Names are guessed, so expect to swap a piece.
- Only import from games you own, and check their terms: some forbid reading their files, and games with an anti-cheat may mind. Close the game first. Keep what you import to yourself.
- Building it: `dotnet publish tools/unreal -c Release -r win-x64` (.NET 10 SDK). Test: `tools/unreal/test.sh <empty folder>`.

## Arenas
Settings > Video > Arena: Midnight, Studio, Synthwave, Sandstone, Arctic, Ember.

## Music player
Make a folder called `music` next to `AimMaster.exe` and put songs in it (mp3, ogg, wav, flac).
Now Playing card on the home screen and pause menu: play/pause, next, previous, click the bar to seek.
Keys: M play/pause, N next, B previous. Music volume and shuffle: Settings > Audio.

## Custom sounds
Put `shoot.wav` (or `.ogg` / `.mp3` / `.flac`) and/or `kill.wav` next to `AimMaster.exe`, `reload.wav` and `step.wav` too (Settings > Audio > Own reload sound, Own footsteps),
then Settings > AUDIO > GUN SOUND / KILL SOUND > CUSTOM. Short clips (under 1 s) feel best.

## Viewmodel
Guns and knives are drawn at their own 74° view-model FOV so they keep their shape at any game FOV. Finishes, one per weapon: Factory, Ivory, Fade, Crimson, Graphite. They wear off at the edges.

## Loadout
Collection (Valorant style) or Loadout and Inventory (CS2 style) in the top bar, or ESC > Loadout in a game.
Valorant style: click a weapon for its page. A click on a finish puts it on the weapon, Equip takes the weapon along. "On all weapons" gives every weapon that finish. Your player card is on the left.
CS2 style: the board shows what you can carry. Click a weapon to equip it, then a finish below. The inventory shows every weapon in every finish: one click equips both.
Choices save at once.

## Custom gun model
1. Put your model next to `AimMaster.exe`, named `gun.glb` (best), `gun.gltf`, `gun.obj`, `gun.iqm`, `gun.m3d` or `gun.vox`. For the sniper slot use the same names with `sniper` (`sniper.glb`, ...).
2. Loadout > Rifle > Custom Rifle (or Sniper > Custom Sniper).
3. The model is auto-centered and scaled to rifle size. Fine-tune with CUSTOM SCALE / POSITION / ROTATION (try ROTATION 180 if it faces backwards).

Textures in glTF/GLB are used, including KHR_texture_transform, any UV set and emissive (glowing) parts. OBJ must include UVs and normals. Animations are ignored. Custom models have no muzzle flash.
cgltf.h: MIT license (header only, used to read glTF details).
