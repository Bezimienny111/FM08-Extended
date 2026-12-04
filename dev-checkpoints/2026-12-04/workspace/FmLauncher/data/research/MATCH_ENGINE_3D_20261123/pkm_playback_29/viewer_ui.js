const viewerEnglish = {
  "FM08 \u00b7 Powt\u00f3rka 3D": "FM08 \u00b7 3D replay",
  "FM08 \u00b7 Mecz 3D na \u017cywo": "FM08 \u00b7 Live 3D match",
  "Odczyt meczu": "Match capture",
  "Obr\u00f3t kamery": "Camera orbit",
  "Nachylenie": "Tilt",
  "Przybli\u017cenie": "Zoom",
  "\u015aled\u017a pi\u0142k\u0119": "Follow ball",
  "Nazwiska": "Names",
  "Wy\u015brodkuj boisko": "Centre pitch",
  "Zdarzenia": "Events",
  "Zdarzenia meczowe": "Match events",
  "Strzelcy": "Scorers",
  "Statystyki zawodnik\u00f3w": "Player statistics",
  "Odtw\u00f3rz": "Play",
  "Pauza": "Pause",
  "Przewi\u0144 do zdarzenia": "Seek to event",
  "Wynik meczu": "Match score",
  "Gospodarze": "Home",
  "Go\u015bcie": "Away",
  "Karne ": "Penalties ",
  "Nr ": "No. ",
  "Brak danych o jednym golu": "Scorer unavailable",
  "Gole bez opisu: ": "Goals without details: ",
  "Faul": "Foul",
  "\u017b\u00f3\u0142ta kartka": "Yellow card",
  "Druga \u017c\u00f3\u0142ta kartka": "Second yellow card",
  "Czerwona kartka": "Red card",
  "Zmiana": "Substitution",
  "Podw\u00f3jna zmiana": "Double substitution",
  "Gol": "Goal",
  "GOL!": "GOAL!",
  "Gol nieuznany": "Goal disallowed",
  "Przerwa": "Half-time",
  "Przerwa dogrywki": "Extra-time interval",
  "Koniec regulaminowego czasu": "End of normal time",
  "Koniec meczu": "Full-time",
  "Uraz": "Injury",
  "Spalony": "Offside",
  "Rzut ro\u017cny": "Corner",
  "Aut": "Throw-in",
  "Rzut od bramki": "Goal kick",
  "Rzut wolny": "Free kick",
  "Rzut wolny po\u015bredni": "Indirect free kick",
  "Rzut karny": "Penalty",
  "Zdarzenie": "Event",
  "Podanie": "Pass",
  "Strza\u0142": "Shot",
  "Interwencja bramkarza": "Goalkeeper action",
  "Do\u015brodkowanie": "Cross",
  "Drybling": "Dribble",
  "Gra g\u0142ow\u0105": "Header",
  "na \u017cywo": "live",
  "na \u017cywo \u00b7 zatrzymane": "live \u00b7 paused",
  "bufor do 8 takt\u00f3w": "buffer up to 8 ticks",
  "klatka ": "frame ",
  "takt odczytu": "display tick",
  "takt meczu": "match tick",
  "gracze na obrazie": "players on screen",
  "Komentarz FM": "FM commentary",
  "Kontekst WebGL utracony. Od\u015bwie\u017c widok.": "WebGL context lost. Reload the view.",
  "Synchronizuj\u0119 klatk\u0119 z FM08\u2026": "Synchronising the FM08 frame\u2026",
  "Oczekuj\u0119 na uruchomienie FM08.": "Waiting for FM08.",
  "Nie mo\u017cna po\u0142\u0105czy\u0107 si\u0119 z t\u0105 instancj\u0105 FM08.": "Unable to connect to this FM08 instance.",
  "Otwartych jest kilka instancji FM08. Podgl\u0105d czeka na jedn\u0105 gr\u0119.": "Multiple FM08 processes. Waiting for one game.",
  "Oczekuj\u0119 na aktywny widok boiska w FM08.": "Waiting for an active FM08 pitch.",
  "Ponawiam po\u0142\u0105czenie z lokalnym podgl\u0105dem\u2026": "Reconnecting to the local viewer\u2026",
  "Otw\u00f3rz plik JSON z czytnika powt\u00f3rki.": "Open a JSON replay capture.",
  "Nie mo\u017cna uruchomi\u0107 widoku 3D. ": "Unable to start the 3D view. ",
  "Strzelec nieodczytany": "Scorer unavailable",
  " (sam.)": " (OG)",
  " (k.)": " (pen.)",
  "Zesp\u00f3\u0142": "Team",
  "Zawodnik": "Player",
  "Kondycja": "Condition",
  "Kon.": "Cond.",
  "Pozycja w powt\u00f3rce": "Replay position",
  "Ocena": "Rating",
  "Gole": "Goals",
  "Strza\u0142y": "Shots",
  "Celne": "On target",
  "Podania": "Passes",
  "Faule": "Fouls"
};
function viewerText(text) {
  const language = typeof document === "undefined" ? "pl" : document.documentElement.lang;
  return language === "pl" ? text : viewerEnglish[text] ?? text;
}
function localizeViewer() {
  document.title = viewerText(document.title);
  const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
  let node;
  while ((node = walker.nextNode())) {
    if (["SCRIPT", "STYLE"].includes(node.parentElement?.tagName)) continue;
    const text = node.textContent.trim();
    if (viewerEnglish[text]) node.textContent = node.textContent.replace(text, viewerText(text));
  }
  for (const node of document.querySelectorAll("[aria-label], [title]")) {
    for (const attribute of ["aria-label","title"]) {
      const text = node.getAttribute(attribute);
      if (text && viewerEnglish[text]) node.setAttribute(attribute, viewerText(text));
    }
  }
}

function incidentLabel(kind) { return viewerText(({"foul": "Faul", "yellow": "\u017b\u00f3\u0142ta kartka", "secondYellow": "Druga \u017c\u00f3\u0142ta kartka", "red": "Czerwona kartka", "sub": "Zmiana", "subs": "Podw\u00f3jna zmiana", "goal": "GOL!", "disallowed": "Gol nieuznany", "halfTime": "Przerwa", "extraHalfTime": "Przerwa dogrywki", "after90": "Koniec regulaminowego czasu", "fullTime": "Koniec meczu", "injury": "Uraz", "offside": "Spalony", "corner": "Rzut ro\u017cny", "throwIn": "Aut", "goalKick": "Rzut od bramki", "freeKick": "Rzut wolny", "indirect": "Rzut wolny po\u015bredni", "penaltyKick": "Rzut karny"})[kind] || "Zdarzenie"); }

Object.assign(viewerEnglish,{"Wymagania i pomoc": "Requirements and help", "FM08 w oknie lub borderless; otwarte boisko 2D.": "FM08 in windowed or borderless mode with the 2D pitch open.", "Kompletna paczka MatchViewer i Python 3.10 lub nowszy.": "The complete MatchViewer package and Python 3.10 or newer.", "Microsoft Edge lub Google Chrome z obs\u0142ug\u0105 WebGL 2.": "Microsoft Edge or Google Chrome with WebGL 2 support.", "Przy b\u0142\u0119dzie grafiki zaktualizuj przegl\u0105dark\u0119 oraz sprawd\u017a akceleracj\u0119 sprz\u0119tow\u0105 i sterownik.": "For graphics errors, update the browser and check hardware acceleration and the graphics driver.", "Podgl\u0105d jest osobnym procesem tylko do odczytu; zamkni\u0119cie tego okna nie zamyka FM08.": "The viewer is a separate read-only process. Closing this window does not close FM08.", "B\u0142\u0105d podgl\u0105du 3D. Otw\u00f3rz pomoc i od\u015bwie\u017c okno.": "3D viewer error. Open help and reload this window.", "Wymagana jest przegl\u0105darka z WebGL 2. Sprawd\u017a pomoc poni\u017cej.": "A WebGL 2 capable browser is required. Check the help below.", "B\u0142\u0105d odczytu podgl\u0105du. Ponawiam po\u0142\u0105czenie; FM08 pozostaje niezale\u017cny.": "Viewer read error. Reconnecting. FM08 runs independently."});

Object.assign(viewerEnglish,{"Prze\u0142\u0105cz FM08 w tryb okienkowy lub borderless przez launcher.":"Switch FM08 to windowed or launcher-verified borderless mode."});
