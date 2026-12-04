# WebGL viewer continuation, 29 November 2026

Active continuous goal covers colours, additional meaningful animations, hand-held ball presentation, flight interpolation, camera, commentary, performance and launcher delivery. Later user requests add fault isolation, dependency/installation guidance and analysis of a button visible inside FM. Viewer/button must be restricted to windowed or borderless play. Existing FM and database remain untouched. No filesystem deletions.

## Implemented and checked

- User confirmed a clear performance improvement after obsolete owned readers and headless test views were closed. Active reader caches a fully validated identical frame for at most 200 ms. Exact root/clock/slots/cursor key changes force a full read. Default capture and independent draw comparison retain the full path. Camera-only drawing reuses poses and one skeleton per actor serves all five mesh primitives. Render work is bounded to 30 FPS, pixel ratio 1.25, with no drawing/polling in hidden tabs and no preserved drawing buffer. Burst timings are not an FM match-speed benchmark.
- Zoom reaches 800 percent. Continuous orbit/tilt/pan/zoom easing and ball-follow preservation passed trusted Chromium mouse tests. Right or middle drag rotates, wheel zooms, left drag pans. CAMERA_SMOOTH_VERIFIED_1795983930679.json.
- Large deduplicated goal/card/injury/substitution/period banners and PL/EN UI passed controlled Chromium cases. Native commentary text remains untranslated. VIEWER_UI_HANDS_1795984581906.json or the newest VIEWER_UI_HANDS_* evidence is authoritative.
- User approved native main-team colours on shirts, with neutral shorts until a distinct proven source exists. MATCH_TEAM+5B8 ARGB maps to the two native 2D team-marker backgrounds. This is NOT proof of a selected real-world home/away/third strip or actual shorts/keeper colours. Runtime Juventus is F8F8F8, opponent 0050D0. Material partitions the existing kit mesh without adding draw calls.
- PLAYER+BB4 pose block exports lineup, +BBB native hand-use flag, +BDC planned action and +C04 current action. Only the actual on-pitch possessor may get the hand-ball presentation. Keeper with hand flag uses hold pose. Throw plans 75/76/77 with active step-back/step-up 1C2/1C3 or throw action use the throw hold. Ball presentation anchors are derived from skinned hand geometry and both elbow bones. Initial undeformed-space anchor failed a browser check and was corrected before delivery. Controlled tests passed keeper chest hold and throw above ground. In-game visual acceptance remains pending.
- Additional release animations are gated on explicit native throw/goal-kick/clearance events, actor identity and sampled ball departure. Full real-replay regression still passes six pass/header/shot/catch contacts. SKELETAL_FULL_MATCH_VERIFIED_1795984627102.json.
- Native high-ball example has a piecewise rise/fall apex at display tick811. Bounded four-adjacent-sample monotone interpolation smooths only between airborne free-ball samples. It preserves every native endpoint and XY, refuses ground/contact/possession/discontinuity smoothing and falls back to linear if neighbors are missing. verify_viewer_updates.cjs passes.
- Full original commentary was recovered through cmtx. STATIC path B03010 -> 6EDFA0 -> 6F00C0 -> 6EA160. RUNTIME native-cmtx caption was read from PID15312 in Polish. NATIVE_COMMENTARY_1795985059652702200.json. This caption is explicitly separate from exact contact-event timing.

## Native caption layout and provenance

Executable SHA-256 157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d. Screen property interface is screen+10. Its dictionary pointer at screen+3C addresses vtable166A12C, entries+4, count+8. Bounded pointer records carry variant value+0, descriptor interface+4 and key+8. cmtx key636D7478 contains a native wide-string value. String descriptor interface equals the singleton read from 1B24238 PLUS4; direct singleton equality was rejected by the runtime probe and corrected without relaxing type validation. Wide-string value vtables166A398/166A38C, buffer pointer+8, buffer length+4/capacity+6/chars+8. Max1200 characters and max512 property rows. Binding is cached, with owner, dictionary, entry and cursor revalidation. No formatter function is invoked and no RNG or FM memory write is used.

## Delivery and next work

Current source bridge PID15088, URL http://127.0.0.1:8747/25a3666424c84ae3800e051695cac433/. FM PID15312 remains responsive but outside the pitch at the latest check. User continues career, so do not request a match again now. Existing TransferGuard package has updated viewer resources and retained backups; VIEWER_CURRENT_PACKAGE_20261129.json records hashes. No launcher executable replacement occurred in that running package.

New requirement controls in MainForm and MatchViewerSession have built cleanly into viewer-safe-build. They check mandatory viewer assets, Edge/Chrome and Python3.10+ with standard-library imports, bounded subprocess timeout and localized installation instructions. This NEW executable is not yet delivered or tested. Pending tests include valid/missing resources and real dependency probe. Add actionable WebGL/context-loss guidance, bounded backend error recovery and windowed/borderless guard before packaging a sibling launcher. Do not substitute desired launch settings for proof of actual window mode without documenting the limitation. In-game-button request currently has analysis only: native skin event would require integration; a separate owned overlay window avoids injecting UI actions into FM.

Keep building this checkpoint, the engine map and identical documentation mirror. Distinguish source, static, controlled-browser and actual FM evidence. Do not mark the full continuous goal complete yet.


## Session close ? supersedes delivery status above

User ended the session. No further implementation or live testing. ViewerSafe sibling is now prepared and checks PASS, pending its first real FM launch. Production UEFA manifest validation, actual Python 3.13.1 probe, resource-present/resource-missing checks, hidden MainForm requirements controls and five window-style cases passed. Build has zero warnings/errors. Missing WebGL and isolated context-loss checks passed; backend failures have bounded retry. Added native-action celebration/slide and locomotion variants passed controlled browser cases; these do not prove full live visual acceptance.

Package: Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/FM08-Extended-Launcher-X53-RC4-X54-ViewerSafe. FmLauncher.dll SHA256 2a992f9bd12671d65e2f402ad9f87ec3d99acb6e097e7efa0f7ade620be6e819. Running TransferGuard executable was not replaced. Bridge PID15052 on8747 supersedes15088. Last observed FM15312 and launcher23092 responsive, user continuing career outside pitch. These are last observations, not promises that processes survive shutdown.

User approved a separate in-game 3D overlay as first variant. It has NOT been implemented. Next task is owned nonactivating overlay, visibility tied to FM/window mode and common viewer action, without native skin action injection. Captioned windows pass actual HWND/PID/style verification. Popup borderless requires the launcher's verified Borderless mode; fully reliable in-process detection of every exclusive-mode transition is not established.

Whole launcher handoff: LAUNCHER_STATUS_20261129.md. Goal paused at user request, not complete. Original captures and previous checkpoints preserved. No files deleted, no new database changes and no release/push/merge performed in session close.


## 30 listopada ? korekta manifestu ViewerSafe

Pierwszy GRAJ odm?wi?: Deployment input changed: FmLauncher.dll. Przyczyna: nowa biblioteka 2a992f9b... zosta?a dostarczona ze starym Helper.Sha256 0d669157... wewn?trz uefa-deployment.json. Wcze?niejsza kontrola UefaLauncherPackage.ReadOptional bada?a tylko dwa zewn?trzne pliki, nie wszystkie zale?no?ci Start. Jej PASS nie dowodzi? pe?nej gotowo?ci pakowania; to ustalenie koryguje zakres wcze?niejszego potwierdzenia.

Utworzono osobn? FM08-Extended-Launcher-X53-RC4-X54-ViewerSafe-PinsFix w tym samym katalogu portable. Potwierdzono identyczno?? biblioteki z viewer-safe-build; zmieniono pin Helper, hash manifestu deployment w UefaLauncherPackage i bie??ce wpisy RC_MANIFEST. Dawne paczki/dowody zachowane. Nie zmieniano natywnego modu?u, danych startowych, baz ani zapis?w. Historyczny runtime-binding-proof pozostaje historyczny i nie jest nowym dowodem pr?b FM dla bie??cej biblioteki.

Nowy viewer-deployment-check u?ywa rzeczywistego prywatnego UefaPrivateProgram.Resolve przez refleksj?. Oryginalny ViewerSafe odrzucony dok?adnie na Helper; poprawiona paczka przyj?ta dla 16 aktywnych wej?? (Game/Module/Seed/SeedJson/Helper/Resources, trzy Cups, cztery Annual, trzy ModernMoney), z kontrol? zewn?trznego ReadOptional. Exit0. Nie uruchamia? FM. Dodatkowe historyczne pola JSON poza DTO startu nie s? nazywane aktywnymi wej?ciami.

Po potwierdzeniu u?ytkownika, ?e launcher zamkni?ty, uruchomiono PinsFix PID12748. Pr?ba GRAJ/FM pozostaje do potwierdzenia. Kod testu w MATCH_ENGINE_3D_20261123/pkm_playback_29/viewer-deployment-check. Dow?d paczki VIEWER_PIN_FIX.json. Nowy warsztat baz pozostaje aktywnym celem; prace nad indeksem przerwano tylko na napraw? startu.


## 30 listopada ? drugi b??d pakowania, przywr?cenie TransferGuard

ViewerSafe-PinsFix przeszed? 16 pin?w plik?w, ale odm?wi? przed uruchomieniem FM na pe?nym warunku zgodno?ci runtime-proof: ControllerSha256 nadal odnosi si? do sprawdzonego kontrolera TransferGuard, nie nowego ViewerSafe. Deklaracja gotowo?ci PinsFix po samych pinach by?a niepe?na. Statusy obu pr?b ViewerSafe zosta?y skorygowane na NOT_ADMITTED; nie podmieniono dowodu na nowy hash bez wykonania jego test?w.

Dalszy test kariery przywr?cono na istniej?cej paczce FM08-Extended-Launcher-X53-RC4-X54-TransferGuard. Potwierdzono manifest zewn?trzny, wszystkie 16 aktywnych wej?? oraz siedem warunk?w runtime-proof obejmuj?cych kontroler 0d669157287b93c880c400b5a39dca1458e4b480bd1703ee355ffbea9aebecf5, modu?, polityk? i statusy test?w. Uruchomiono launcher PID19144. Nie zmieniono tej biblioteki, modu?u, bazy ani zapis?w kariery.

Rozszerzony viewer-deployment-check: oryginalny ViewerSafe odrzucony na Helper, PinsFix odrzucony na runtime ControllerSha256, TransferGuard przyj?ty. PASS_DEPLOYMENT_PINS_AND_RUNTIME_PAIR_REGRESSION, exit0. Walidator sprawdza rzeczywiste pliki i pola wymagane przez Start; nie uruchamia gry ani nie zast?puje test?w generuj?cych nowy runtime-proof. Przed dopuszczeniem ViewerSafe trzeba odnale?? i wykona? komplet owned native-dispatch/managed-money-save-load dla tej kompilacji, a nast?pnie powt?rzy? kontrol? ca?ego startu. Obecny dzia?aj?cy wariant dla u?ytkownika to TransferGuard.
