# Tamriel Renown - translatable build

Tamriel Renown by P3LAY (https://www.nexusmods.com/skyrimspecialedition/mods/200971), GPL-3.0-or-later.

`upstream/` is the author's `Source` folder, unchanged. `tools/tr_patch.py` moves every on-screen text to
`SKSE\Plugins\TamrielRenown\Translations\<lang>.json` (the key is the English text itself) and writes the full `en.json`.
With `"language": "en"` (the default) the plugin uses the file of the game language (`sLanguage`) when it is installed.

Build: Actions > build > Run workflow. The DLL, `en.json` and the logs go to the `build` branch.
