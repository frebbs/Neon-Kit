# Making a new game

[`tools/new_game.py`](../../tools/new_game.py) makes a new game's repository from one of the starters: it copies the starter's game folder with the
new names, writes the files a game repository has round it, and starts a git repository. The new game then builds on the
engine found beside it (or at `--kit`), as the games in their own repositories do.

```mermaid
flowchart LR
    choose{"which kind? 2d, projected, depth"} --> script["tools/new_game.py DIR --kind K --name 'My Game'"]
    starter["starters/K/: starter.cfg, game.cmake, game/, data/, tests/, ABOUT.md"] --> script
    script --> repo["DIR: game.cmake, game/, data/, tests/ with the new id, exe, names and save folder"]
    script --> files["CMakeLists.txt, CMakePresets.json, .gitignore, CLAUDE.md, HANDOVER.md, README, CHANGELOG, DESIGN, TECH_DEBT, ENGINE_CANDIDATES"]
    script --> git["git init<br/>(skipped with<br/>--no-git)"]
    repo --> build["cmake -S . -B build<br/>cmake --build build<br/>ctest --test-dir build"]
    files --> build
    build --> next["the YOUR GAME: comments in the code, then the kind's cookbook"]
```

A starter's `starter.cfg` names its kind, id, executable, names and save folder; the script replaces each of those
words wherever it stands for that thing and renames paths holding the id. Steps by hand, and the build model, are in
[starting a game](../guide/01-start.md).
