# Changelog

## v1.3.0 (2026-12-31)

### Season 3
- Season 3 opens on January 1, 2027, 00:00 KST. Until then Season 2 goes on as it is: the server's clock decides, so updating early changes nothing, and a game that is open at that moment moves on to Season 3 by itself. A Season 2 match found before that is still played and settled in Season 2. Season 2's ratings stay as they ended and can still be seen with the season arrows on a profile.
- Both cups start fresh on Season 1's rating scale: everyone starts at 1500, a rating can't go below 0, and the tiers go from 0 to 3500+ (Standard Cup up to Mystic Insane, Demon Cup up to G.O.A.T). As in Season 2, the first 5 matches are placement games, and each tier keeps its maps and lives.
- No map bans in Season 3: up to 8 maps of the match's tier are drawn, and a roulette rolls through them and stops on the map you play. It runs on the server's clock, so both players see the same roulette, and the map downloads in the background while it rolls.
- REROLL is back: before the battle starts, both players can press it to draw another map. Maps that were already drawn in the match don't come up again.
- Reroll in a battle (pause menu): when both players press it within 20 seconds, the battle ends without a result (no rating change) and the next map starts right away with 40% fewer lives. It isn't possible any more once a result is decided.
- A new match intro: after MATCH FOUND! and drawing the sword, the two players charge straight at each other - you from the right in blue, your opponent from the left in red. The two halves of the screen slam together with Season 1's clash effect, and the two glare at each other over crossed swords until the screen goes dark.
- When Season 3 ends is not decided yet: the countdown shows END DATE TBD.
- The dodge stack carries over from Season 2.

### Anti-cheat
- Preview Mode, a mod with a replay feature, counts as a cheat while it is loaded, like xdBot, Silicate and Echo. Versus finds it by the mod's name, whoever made it.

### Fixes
- Stars & Orbs: after dying with a new best that gives orbs, the next attempt started only about 4 seconds later. GD leaves that restart to its reward display, which Versus holds back until the battle is over; Versus now starts the next attempt itself, as quickly as after any other death.

## v1.2.0 (2026-12-19)

### Ranked
- Stars & Orbs (optional): a new box on the Cup Select screen (Ranked Match), between the two cups. With it on, your Ranked battles are played on the real map saved in GD instead of a copy, and GD saves the records and rewards itself like normal play: clearing the map gives you its stars and orbs, and your attempts and best % count. Before it turns on, a notice explains how it works and that it can change your star / orb totals on GD's leaderboards, and you have to press "I Understand". Turning it off needs no confirmation.
- With Stars & Orbs on, a result that comes while you are in an attempt waits until that attempt ends (you die, clear, restart or leave, or the map's play time plus 10 seconds has passed). You keep playing it like normal play, but nothing after the result counts for the match.
- Spectator mode doesn't count in GD: once your lives are used up or your result is decided, the map plays on as before, but nothing you do there gives stars or orbs or changes the map's record (attempts, jumps, best %, and on 2.2091 GD's Death Tracker, play time and death markers). A red "NO STARS & ORBS IN SPECTATOR MODE" banner shows it, and the notice says it too. Watching your opponent live doesn't change your map's record either.
- The map's record stays in GD even when the map is not in your saved levels. A map that wasn't in your saved levels before the battle is taken out of the Saved list again when the battle ends, the same way GD does it when you delete a level you have played: GD keeps the record of a map you made progress on (attempts, jumps, best %, and on 2.2091 the Death Tracker's statistics) and gives it back when you open that map again, and your best % shows on the map in search. As in GD, a map you got no % on leaves nothing behind (GD also drops the record of an unrated map you barely played), and the death markers of 2.2091 go with the level. A map that was already saved stays as it was.
- Keep map in Saved (optional, off by default): a box in the Stars & Orbs notice. With it on, the maps you play in these battles stay in your saved levels afterwards, with everything GD recorded.
- A battle that is canceled before it starts (for example when the other player doesn't finish loading) leaves nothing on the map: the attempt GD counts when a level opens is taken back.
- Maps with start positions are still played on a copy. A clear made with a hack on doesn't count, and once a hack is detected nothing more from that battle counts in GD.
- The stars and orbs you got are shown with GD's reward effect after the battle; on the Season 2 screen it comes after the rating animation, below the result panel.

### Rooms
- Stars & Orbs in Public Rooms: the host can turn on Stars & Orbs in Game Rules (1:1 rooms) or Group Rules (Group rooms). Battles in that room are then played on the real map and count in GD the same way as Ranked with Stars & Orbs, with the same notice before it turns on. It needs Practice and Hacks off and the speed at 1x; otherwise the box stays off. The room list and the room's rules show "STARS & ORBS" for such rooms.
- When the result comes while a player is still in an attempt, that player finishes it like in Ranked, and the others wait in spectator mode ("Waiting for (name)'s last attempt...") and can watch it live. The result shows when that attempt ends (or when that player's game stops answering for 10 seconds, or after the map's play time plus 10 seconds). The next round can't start before that, and leaving the room doesn't cut that player's attempt.

### Fixes
- 2.2091 (iOS): the game crashed when opening Public Room or Ranked Match, and some buttons (the notification bell, the Argon badge) showed a pink and black square. The 2.2091 build used a wrong iOS address for a few GD and cocos functions (an empty sprite, a level from GD's saved list, an action sequence); it now uses the bindings with the fixed addresses.
- 2.2081 and 2.2091 players in the same match: the game showed "Firebase database rules denied this request.", and a 2.2081 player could wait for the other player until the match was canceled. The two versions write whole-number decimals differently (0.0 and 0); the server now takes both.
- Opening a map's GD page from Versus (View Map in History, the map name of a LIVE match, a map in MAP RATINGS) could show GD's "Level update failed" alert the first time, and the map only loaded after pressing the refresh button. It happened with maps that aren't in your saved levels while GD's last level list was Saved or Favourites, which is also what it is right after the game starts: GD then asked its server to update a level it didn't have. Versus now opens the page the way GD's own search does, so GD downloads the map as the page opens, and a map that is in your saved levels opens from there.
- Sign-in: every failed sign-in showed "Firebase sign-in failed. Check the Web API key and enable Anonymous authentication.", a setup hint meant for someone running their own server. The message now says what failed: no connection to the sign-in server (with the error number), sign-in being busy, a disabled account, or the Server API Key in the mod's settings being refused.
- Sign-in: when the sign-in saved on a device was no longer accepted (for example the anonymous account behind it was removed), Versus failed to sign in on every start until its saved data was deleted. It now signs in again like a new device, and your Versus record comes back through your GD account.

### Season 2
- Map bans: the maps' version, likes and upload date show up within a few seconds instead of near the end of the ban timer. Versus now asks GD for all five maps' details at once when the maps are drawn, and downloads all five levels before their music.
- Plaza: other players' speech bubbles and emotes are drawn above the map's structures, so nothing in the plaza covers them.

## v1.1.1 (2026-11-26)

### Fixes
- 2.2081: the 1.1.0 package for 2.2081 couldn't be installed (the update stopped with "Downloaded file is not a valid Geode package", and Geode refused the file too), so Versus couldn't be entered on 2.2081. Its Eclipse dependency had a version range Geode 5 doesn't accept; it is back to the range of 1.0.8.
- 2.2091 (iOS): the game crashed when the Season 2 cup screen opened its lounge (Versus was built with a wrong iOS address for a GD level search function; the 2.2091 build now uses newer bindings with the fixed addresses for iOS and macOS).
- 2.2091 (Android 32-bit): the game crashed on the Season 2 cup screen. Versus now reads and writes its files without C++ file streams, which crashed there.
- 2.2091 (Windows): the game could crash on a key press after leaving the Season 2 cup screen (the lounge's level kept receiving keys after it was gone).

## v1.1.0 (2026-11-26)

### Geometry Dash 2.2091
- Versus now also runs on Geometry Dash 2.2091 with Geode 6 (Windows, macOS, Android and iOS), and still runs on 2.2081 with Geode 5. Each release has one file for each: `tipp7.versus.geode` for 2.2081 (Versus keeps updating itself to it) and `tipp7.versus-2.2091.geode` for 2.2091. After you update the game and Geode to 2.2091, install `tipp7.versus-2.2091.geode` once with Geode's install-from-file button (it replaces the old Versus; if you copy the file into Geode's `mods` folder yourself, delete `tipp7.versus.geode` there, or Geode may load neither); from then on Versus updates itself.
- On 2.2091, Versus needs the Argon mod (Argon 2) for GD account linking. Geode doesn't install it along with a file you install yourself: when Geode says Versus is missing a dependency, install Argon from there (or from Geode's mod list).
- On 2.2091, battles follow the new keybinds: jump, pause and the other game keys work with the keys you bound yourself, and holding any key bound to Pause works like holding Esc.
- The start position switching, Ignore Damage and game speed keys of 2.2091 can't be used in battles.
- Eclipse: Versus reads Eclipse's settings through Eclipse's own API, so it needs the Eclipse made for the same Geode as your game: 1.10.0 or newer on 2.2091 (Geode 6), and the same Eclipse as before on 2.2081 (Geode 5). Its cheat features stay banned in battles on both.

### Fixes
- macOS (Apple Silicon): with Versus installed the keyboard did nothing in levels (no jump, no pause; the mouse still worked), and with Eclipse the game could crash on a key press. Versus hooked GD's `UILayer::keyDown`, which on Apple Silicon is so short that the hook overwrote the entry point the keyboard actually calls. Versus now checks keys one step later (`UILayer::handleKeypress` on 2.2081, `UILayer::handleAction` on 2.2091).

## v1.0.8 (in progress)

### Rooms
- Time mode (Beta): Public Rooms (1:1 and Group) now have three modes - Attempts (1/3), Percent (2/3) and Time (3/3, marked BETA). A Time battle lasts a fixed time (0:10 to 99:59, 1:30 by default) or a share of the map's length (150% by default, at the room's speed; 1:30 when the length is unknown). The best % within the time wins and the same best is a draw; the first clear wins at once (Group: the first clear takes 1st place and the others play on - clears rank in the order they came, then the best %, and equal results share a place). Until the time is up you can practice, restart and pause as you like (no pause limit), but practice runs don't count. When the time is up, everyone still playing gets exactly one last attempt: a paused game resumes, practice turns off and the map starts over, and a player who just died gets the next run; during it you can't pause, restart or practice. A clock ticks once at 30 seconds left and every second from 5 seconds. Platformer maps can't use Time mode.
- Battle HUD: in Time battles the attempt count is replaced by a big practice or pause icon, your card shows the time left next to BEST, and the BEST line turns sky blue in practice, gray while paused and red with LAST ATTEMPT during the last attempt. In every battle a paused player (or one practicing in a room without the Practice rule) is now shown on their card by that color and a small icon, instead of the "Paused" / "Opponent paused" text in the middle of the screen.

### Ranked
- Season 2: the search widens to the next range 30% sooner - after 7, 14, 21 and 31.5 seconds (was 10, 20, 30 and 45), then by the widest range again every 84 seconds (was every 2 minutes).

### Fixes
- Group Rules window: it was taller than the screen, so its close button stuck out at the top. It is shorter now and groups its settings like the 1:1 Game Rules window: one panel for the mode and its settings (colored by mode), one for Max Players and Speed. In both windows the Mode button is always green.
- Map Pool list: the player who added a map now reads "added by <name>" (it said "by <name>", like a map's creator).
- Group battles in Percent mode or with Practice on: the standings shown during the battle no longer count a player as out after as many failed runs as the room's life setting (those rules have no lives).
- Ranked (and random-map rooms): matches no longer get stuck on SELECTING MAP... or on an opponent sitting at "0% Map...". A map download that GD's level server answered with an error was ignored, so the game neither tried again nor gave up until the match timed out; it now tries again after 2-6 seconds. The map search and the map download also no longer wait for another screen or mod to finish using GD's level browser (a level list or level page left open, or a mod checking levels in the background): their answers now come straight back to Versus. When GD's servers keep failing, the map search waits 1-6 seconds between tries and gives up on a difficulty after two failures instead of asking again every 0.4 seconds, which could get your connection rate-limited by GD's servers. In Season 2 the host's search finishes within 40 seconds with the maps it found, before the server's 60-second limit, and a map download that gets no answer in 45 seconds is sent again. When the ban phase ends, the songs still downloading for maps that were not picked stop, so the picked map downloads faster.
- Minesweeper (and the other mini game windows): the window scales down on screens shorter or narrower than it, so the close button is no longer cut off at the top.
- Anti-cheat: Echo (decks.echo), a replay bot with noclip and other cheats, counts as a cheat while it is loaded, like xdBot and Silicate.
- Skip Music is now its own blue button instead of taking over the Ready / GET READY button while the map downloads, so pressing Ready (or the main Ranked button) no longer skips the music by accident. It sits away from those buttons (1v1 rooms: next to Downloading in the middle row; Group rooms: next to the download progress; Ranked Season 2: right of LDM on the match card) and can be pressed one second after it appears.
- Result screens show each player's user coins (the battle result, its MATCH RESULT card and the match record). When both cleared (or reached the same %) with the same number of failed runs and the coins decided it, the winner's coins grow and glow and the reason says so ("More coins: 1 vs 0").
- Lobby music: when GD's song limit deleted the song chosen as the Versus lobby music, the default music played until it was downloaded again by hand. Now the Ranked screen downloads it again by itself (while no match is running) and switches to it once it is back.
- Battles that start without music (the song could not be downloaded, Skip Music was pressed, or Always Download Song is off) now say so: the loading screen shows a red NO MUSIC box with the reason, the same box shows for a few seconds when the level starts, and the Ranked match card and room download captions read NO MUSIC / Ready - no music in red instead of a plain 100%.
- Ranked (Season 2): the match card has three parts - your rating band on the left, the map in the middle (wider, centred: ID / version / upload line on top, name, creator, stars, likes and map ratings), and the map's song on the right: its name, artist, ID and size, and whether it is downloaded (READY / % / NO MUSIC / SKIPPED). With Jukebox installed the disc on the song card opens Jukebox's list for that song, so you can pick and download another version (NONG) yourself when the song can't be downloaded; once it is downloaded the match uses it.
- Rooms (1:1 and group): the map's song is shown in a strip under the map (Map Pool rooms: above the list, for the NEXT map) - its name, artist, ID and size and whether it is downloaded (READY / % / SKIPPED / FAILED). With Jukebox installed the disc opens Jukebox's list for that song, so a random or Map Pool map whose song can't be downloaded can still be played with a version (NONG) you pick; once it is downloaded the room is ready. When the song failed, the disc pulses.

## v1.0.7 (in progress)

### Interface
- Achievements: the window is split into Season 1, Season 2 and Versus tabs, each with its own unlocked / total count (Season 1: the Season 1 rating and rank titles, which only Season 1 could give; Season 2: the cup series; Versus: everything any season counts - Ranked Matches, Ranked Wins, Global Rank, all matches, Membership and the rest). The "Unlocked" checkbox shows only what you have. The window opens on the tab of your equipped title, then remembers the last tab.
- Ranked Matches and Ranked Wins achievements count the Ranked games of every season: Season 2 matches (both cups, placements included) now add to the Season 1 ones. Games already played count right away.
- G.O.A.T: the S2 G.O.A.T title (reach G.O.A.T in the Demon Cup) burns with the G.O.A.T fire wherever it is worn, and has its own fiery row at the top of the Season 2 tab. Once earned it stays, even after leaving G.O.A.T.
- Aura and Finisher share one cleaner layout: a wide preview stage, the name with an IN USE / MEMBERSHIP ONLY tag under it, the All / Standard / Membership tabs, then the cards with GD arrows that turn one page (4 cards) at a time and dim at either end. The card in use has a check mark, membership-only cards a lock, and the window opens on the page of the one you use.
- The Achievements, Aura, Finisher and Nickname Style windows scale down as a whole on screens narrower or shorter than the window (tablets, foldables, small windows), so nothing - the close button included - is cut off.

### Fixes
- Ranked (Season 2): going back from a draw card now declines the rematch. Before, the back button dropped you into the rematch that was being set up and asked you to leave it as a dodge, or - if you left before your opponent had seen the draw - the opponent waited 15 seconds for a rematch that never came and you were shown an "opponent left" card on your next visit. Now the game asks first, and leaving declines the rematch as one dodge: your opponent is told there is no rematch, and nobody gets a card for a match they never played.
- The game no longer crashes when entering a Ranked lobby with Comments in Pause Menu (mishpro.comments_in_pause_menu) enabled. That mod's hooks are paused while a Versus screen hosts a level (the lounge, replays, free play), as QuickProfile's already were.
- Anti-cheat notice: "You were disqualified for using ..." (it said "You was"), the detected cheat named in the sentence.
- Mini games: the Minesweeper header no longer says "searching in background", and the picker only mentions matchmaking while a search is actually running (the games can be opened without one).
- Player icons now follow the GD Glow setting everywhere in Versus (rooms, match panels, HUD, result screens, LIVE, leaderboards, the Season 2 plaza, spectating): a player with Glow on is drawn with their glow color, a player with it off without one. Before, battle icons always had a white outline and the others never had any. Players on 1.0.6 or older are drawn without a glow until they update.
- Ranked (Season 2, Windows): with Eclipse's Lock Cursor on, the mouse stayed stuck in the middle of the window on the cup screen (Eclipse holds it there while a level runs, and the lounge is one), even with GD's own Lock Cursor off. The cup screen now says so and how to turn it off (Eclipse menu, Global > Lock Cursor); its OK button sits where the mouse is held, so one click (or Esc) closes it.

## v1.0.6 (2026-11-08)

### Season 2

* Both cups: when both players clear in the same number of attempts, the one who picked up more user coins wins (as in the other rooms). Only the same number of coins is still a draw (its rematch).
* Standard Cup: the Music button can change the song too (Change Song). Your song plays instead of the cup's; choose "Versus (default)" to hear the cup's song again.

### Rooms

* Skip Music (contributed by Pvty): while a map's song or sound effects are still downloading, the Download button (GET READY in Ranked) becomes Skip Music. Press it to cancel the audio download and play the map without its song. 1:1 and group rooms, and Ranked.

### Fixes

* Main Versus screen (and Public Room / Ranked): the LIVE and notice (bell) buttons, and the Discord and patch notes buttons, could overlap on some phones. Those rows are now laid out from each button's real size, with gaps that follow the screen width.
* Patch Notes, Achievements, Nickname Style, Finisher, Membership and Map Mode windows: their close button sat slightly off the top of the screen. The windows are a little shorter now.
* Matches: when your game cannot reach the server for 15 seconds, a CONNECTION LOST warning now shows how long is left. After 30 seconds without a connection the server ends the match as a loss, and runs played in the meantime do not count. Before, only a small "Syncing with the server..." line appeared.
* Match result card: it now says why a match ended early (Connection lost, Opponent disconnected, forfeit, pause timeout, anti-cheat). The reason used to be hidden behind the card.
* The game now renews its sign-in in the background ahead of time. Before, a renewal that fell during a match paused the match connection until it finished.

### Releases

* Releases are built from this repository only (images and sounds included; no other repository or secret), come with a GitHub build attestation, and can be rebuilt and compared byte for byte. See "Verifying a release" in the README.



## v1.0.5 (2026-11-03)

### Updates

* Versus now downloads its updates from its GitHub releases (github.com/Rlaxogus123/Geode\_Versus\_Mode). Each release is built by GitHub from the published source code; the game checks the file's size and SHA-256 before installing it.
* Checking for an update no longer needs the Versus server or a sign-in.

### Season 2

* Plaza: the History button is now Profile (GD's profile icon) and opens your profile; your match history is in it.
* The match panel has a Profile button (labeled Profile) at its bottom left, with your LDM box right of it.
* Plaza: the notice (bell) button is hidden from when a match is found until the game starts.

### Fixes

* The result screen after a Ranked match could stop responding (CONFIRM / PLAY AGAIN stayed on SAVING... and Back did nothing) when the server's answer to saving the result was lost. The game now retries, sees when the server already saved it, and a second Back always leaves.

## v1.0.4 (2026-11-02)

### Season 2

* Plaza: the Hide button sits left of the emotes and keeps that row on screen (the emotes, the emote list and the chat); the whole row is centered at the bottom. The LIVE button is no longer in the plaza.
* Plaza: windows left open (chat, profiles, settings...) close by themselves when a match is found.
* The mini-games (Runner, Minesweeper) are always there: the Game button left of Info - not only while searching. Only a found match closes them.
* Find Match makes the panel taller only (no longer wider).
* The search board: its line shows one more tier each way (a wider range), and "+N searching" sits under the SEARCHING / PLAYING counts.
* Banned players no longer appear in a cup's Top or its player search, and no longer count in anyone's rank (as in Season 1).

### Fixes

* A battle sometimes started right from "Waiting for the other player" with no countdown (when the game heard of the start late, on a slow connection). There is now always a countdown of at least 2 seconds.
* The battle result sometimes showed nothing under one player instead of whether they had played the map before.
* The FINDING OPPONENT timer jumped back and forth by a second.
* With the QuickProfile mod installed, the game could close when choosing a Season 2 cup or coming back to it. Its features now rest while you are in a Season 2 cup (and in Versus replays), as they do for a few other mods.

## v1.0.3 (2026-11-01)

### Season 2

* Both players clearing with the same number of failed runs is now a draw - user coins no longer decide the winner.
* LIVE now lists Season 2 Ranked matches (with their cup tiers and ranks), and you can watch them there.
* The search board's line shows the other players searching in your cup.
* Plaza: the emote and chat row is centered at the bottom; the settings gear sits in the top-right corner with the notice bell next to it and LIVE under it; the Hide button at the bottom right hides the UI (it comes back when a match is found); the panel is a little smaller while it only shows FIND MATCH.
* Plaza: other players are drawn among the map's layers (behind its front decoration and your icon), and players near you fade within a shorter distance.

### Replays

* Replays record how many user coins the attempt collected, and the replay viewer shows it (Coins 1/3).

### Maps

* Maps Versus downloads for battles no longer stay in GD's Saved levels (maps you saved yourself stay).

### Fixes

* macOS: pressing other keys in the Season 2 plaza could close the game.

## v1.0.2 (2026-11-01)

### Season 2

* A draw shows its result without Play Again / Confirm; 3 seconds later both players are back in the arena for the rematch at once (no Match Found or swords again).
* Map bans: five maps are drawn and each player bans one; the map played is picked at random from the three left (they are rolled on the board). Each map shows how long it is (its play time once downloaded).
* The result panel is shorter (no RATING UPDATE line): more of the plaza shows behind it.
* The match panel is shorter: your LDM switch at its left, the lives and the map's time at its top middle, your opponent's card (and its i button) at its right. Both downloads are shown under the panel, either side of GET READY.
* Cup choice: your tier and rating sit above the cup's name, and under each card your rank in that cup (#rank / players | Top %). The cards are a little higher.
* Top 100, Top 10 and Number One achievements now also come from your rank in a Season 2 cup as soon as you reach it (in a cup with 100 or more ranked players).
* Ranked matches no longer need maps with a number of GD likes.
* Demon Cup: more varied maps - each tier's GDDL range reaches two tiers further each way, and from Extreme Demon up every extreme demon can come (only the lowest GDDL tier rises with your tier). Demons that GDDL has not rated yet can come too (by their GD difficulty). The GDDL tier box next to a map is gone.
* The Season 1 button under Ranked Match is gone (Season 1's Top 100 and records stay in profiles).

### Rooms

* Versus players' map ratings (likes / dislikes) are shown only in Ranked - no longer in public rooms or their match history.

### Fixes

* After a duel took you to the other cup, the Ranked music sometimes did not play and the camera could show past the plaza's edges.

## v1.0.1 (2026-11-01)

### Rooms

* Map Pool: Map Mode's Map Select is now Map Pool, in 1v1 and Group rooms. Apply it, then the players add maps to the room's pool (Add Map, under the pool's list), and the room plays them in order - or at random with the Random button under the list (green: on). A map that was played leaves the pool and the next one follows.
* In Map Mode the pool has its own settings: how many maps each player may add, and Filtering - the difficulties and stars, rated maps only, lengths, two-player maps and GD likes its maps must have (off: any classic map).
* The host chooses who may add maps besides themselves (the button on the challenger's card in a 1v1 room; the button at the end of each player's row in a Group room - the one at the top lets everyone). Random Map ends the pool.

### Season 2

* The Top window's player search is back (the magnifying glass at its top right): find a player of that cup by name and see their exact rank.

### Fixes

* The Season 2 cup screen no longer shows a RESULT TEST button.

## v1.0.0 (2026-10-31)

### Season 2

* Season 2 starts now and runs to the end of 2026-12-31 (KST). Ranked Match on the Versus screen opens it: choose a cup (each card shows your tier, your rating and how many players are online in it).
* Two cups, each with its own ladder: the Standard Cup (non-Demon maps, 2 to 9 stars) and the Demon Cup (Demons). Each cup has its own rating, 5 placement matches (your rating shows after them), tiers, Top 100, plaza, lounge music and online count. Everyone starts at R10000.
* Tiers come from your rating: 11 in the Standard Cup (Easy to Mystic Insane), 15 in the Demon Cup (Easy Demon to G.O.A.T). The Demon Cup's four highest tiers also need a high enough place on its ladder (G.O.A.T: one of the top 30). The Tier button shows every tier, its lives and its rating points.
* The plaza: a cup's screen is a real GD platformer map that you walk around with your own icon, with GD's controls. The players of that cup are there live, with their tier, rating and title over their heads. Emotes, emoji and quick chat show as speech bubbles; tap a player to see their profile.
* Find Match: three maps are drawn and each player bans one; the map left is played. Each tier has its own maps and lives (fewer lives on Long and XL maps). Every map has at least 5,000 GD likes and is shorter than 5 minutes.
* A draw is played again at once against the same opponent, on a new map of the next tier (its maps and lives; the top tier stays the top). Only the decisive match changes ratings.
* A found match plays out in the plaza: your opponent charges in, then you are both in the match room. After the battle you come back to the plaza.
* Duels: search a player by name and pick any tier of either cup - you play that tier's maps and lives, and no rating changes. Rematch lists your last 5 duel opponents. You can turn duel requests off and block players. Matchmaking comes before duels.
* Dodges: Season 2 has its own dodge stack, shared by both cups. Leaving a found match is +1, leaving after the map is chosen +2 (a disconnect counts as leaving). At 3 you lose two losses' worth of rating in that match's cup and can't search in either cup for 20 minutes. The stack is cleared after 5 Season 2 maps. A map that can't be downloaded is never a dodge: another map is drawn. The Dodge button shows your stack, and Log lists your recent dodges.
* Maps that players could not download, or whose song could not be downloaded, are left out of the next Season 2 searches.
* After a match, How was this map? lets you like or dislike the map.
* 22 Season 2 achievements, each with its own title.
* Your profile's season picker shows each cup's rating.

### Season 1

* Season 1 has ended. Its matchmaking and duels are closed; its Top 100 and everyone's records stay - open them with the Season 1 button under Ranked Match, or your profile's season picker.
* Everyone who played Season 1 gets a final title: "S1 R" and your last Season 1 rating, on the plate of your final Season 1 tier (its color, face and ornaments). Choose it in Titles.
* The Season 1 achievements you had reached by its end (rating, Top and tier) are all unlocked.

### Ranked

* New option in Ranked's music settings (the Music button): Always Download Song, on by default. If you turn it off, Ranked matches no longer download the map's song and sound effects automatically and you play the match without them (only what is already on your device plays). Turning it off asks you first.
* When the map's song (or some of its sounds) cannot be downloaded - the audio provider is down, a problem on your side, or the option above turned off - the match now starts anyway and is played without them, instead of waiting until the match is canceled or the map is changed.
* Ranked's music window: the song's row is on a dark plate, and Change Song / Mute are bigger.

### Rooms

* The Map Mode window is new: every difficulty in one row, each with its star buttons under it (number + star: bright when chosen, dark when not), on a darker panel. Random Map has new filters: the map's length (Tiny to XL), maps with stars only or any map, two-player maps (any, none or only), and a minimum of GD likes (type the number; empty means any). Apply is in the middle.
* A Random Map room shows a new card: a bigger title, every chosen difficulty in one row with its stars right under it, then the map lengths (a star when only maps with stars count) and the two-player and likes filters in small boxes. Group rooms show the same card.
* 1v1 rooms: the player cards are narrower and taller and the middle is wider. Your LDM box is in your own card, under your map download. In a narrow (4:3) window the emotes fit between Ready and Start.
* 1v1 rooms: the host can Ban the challenger (the button under Kick). A banned player can't join that room again while it stays open; Kick still lets them come back.
* Group rooms: the READY count is in a box at the bottom left, the emotes and chat under the player list, and the map area is bigger and wider. The Map button is now Map Mode. Each player's title is under their name (instead of Host / You / Member).
* Group rooms have an LDM box at the bottom left of the map column: your own choice for Group battles, as in 1v1 rooms.
* Group rooms: the host has a delete mark at the end of each player's row. Tapping it opens a window to choose Kick or Ban. Kick lets them join again; Ban keeps them out while the room stays open.
* Group rooms: the host has a badge next to their icon. The host can hand the room to another player: tap the small badge with an arrow on that player's icon and confirm. Everyone in the room is told who the new host is.
* Group rooms: your own row is light green.
* Random Map: Re-Roll no longer takes back Ready from the players who were ready.
* Random Map: the room no longer shows the rolled map before the roulette has stopped.
* Game Rules: the rules sit on a colored panel (gray for Attempts, light green for Percent) and the room speed on a dark one.
* Create Room: the hacks line sits on a translucent black panel.
* Room list: the panel on the right shows your icon, name and title, with Aura, Finisher, Nickname, Titles and History buttons under them (instead of My Stats). The screen is now called Public Room.
* Versus screen: the Public Room and Ranked Match cards are wider and their captions use the white font; MEMBERSHIP ACTIVE is right under VERSUS.

### Settings

* One gear at the top right of every Versus screen opens Sound and Battle Display in one window (two tabs). The rooms' UI gears and Ranked's Options gear are gone.
* Battle Display has a Layout panel: put your status, the opponent's status and the status text in any corner, or move each one with X / Y offsets and change its size. The display being laid out is marked with a yellow outline. The preview fills the whole box.

### Battles

* The mouse cursor follows GD's own "Show Cursor In-Game" option in Versus battles: with it on, the cursor stays visible all battle long, as in GD's normal play (it was always hidden). With it off, nothing changes.
* The cursor is always shown while something in a battle waits for a click - the pause menu or a question such as "Leave Versus?" (it sometimes stayed hidden), and hidden again for play afterwards.

### Replays

* A replay opens even when the map's song (or some of its sounds) cannot be downloaded: it plays without them.

### Fixes

* Ranked's penalty window (the stack next to FIND MATCH): the Korean line under the stack ran into the line above it.
* Map Mode: a filter that was off (such as the star of Rated maps only) could look on until something in the window was pressed.
* Rooms: pressing Ready in a private room sometimes failed with "Unknown room action", and sending an emote or a quick chat sometimes failed with "Ranked rooms are server controlled" (when the room changed at the same moment).

## Earlier versions

Versions before 1.0.0 were the public test releases of Versus: 1 vs 1 and Group rooms, Ranked Season 1, LIVE spectating, replays and cosmetics.

